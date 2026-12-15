import "server-only";
import { createClient, type SupabaseClient } from "@supabase/supabase-js";
import { mkdirSync, readFileSync, writeFileSync, existsSync } from "node:fs";
import { join } from "node:path";
import type { EventRow } from "./schema";

export interface EventStore {
  readonly kind: "supabase" | "file";
  insert(rows: EventRow[]): Promise<{ inserted: number; duplicates: number }>;
  list(deviceId: string, sinceIso: string): Promise<EventRow[]>;
}

// ---------- Supabase (producción) ----------
class SupabaseStore implements EventStore {
  readonly kind = "supabase" as const;
  constructor(private db: SupabaseClient) {}

  async insert(rows: EventRow[]) {
    // Idempotente: (device_id, uid) es único. Un lote reenviado no duplica nada.
    const { data, error } = await this.db
      .from("events")
      .upsert(rows, { onConflict: "device_id,uid", ignoreDuplicates: true })
      .select("uid");
    if (error) throw new Error(`supabase insert: ${error.message}`);
    const inserted = data?.length ?? 0;
    return { inserted, duplicates: rows.length - inserted };
  }

  async list(deviceId: string, sinceIso: string) {
    const { data, error } = await this.db
      .from("events")
      .select("device_id,uid,type,kind,ad,approach_ad,duration_ms,min_cm,offered,offer_code,vote,occurred_at,received_at")
      .eq("device_id", deviceId)
      .gte("occurred_at", sinceIso)
      .order("occurred_at", { ascending: true })
      .limit(20000);
    if (error) throw new Error(`supabase list: ${error.message}`);
    return (data ?? []) as EventRow[];
  }
}

// ---------- Archivo local (desarrollo / prueba en la MSI) ----------
class FileStore implements EventStore {
  readonly kind = "file" as const;
  private path = join(process.cwd(), ".data", "events.json");

  private read(): EventRow[] {
    if (!existsSync(this.path)) return [];
    try { return JSON.parse(readFileSync(this.path, "utf8")) as EventRow[]; } catch { return []; }
  }

  async insert(rows: EventRow[]) {
    const all = this.read();
    const seen = new Set(all.map((r) => `${r.device_id}|${r.uid}`));
    let inserted = 0;
    for (const r of rows) {
      const k = `${r.device_id}|${r.uid}`;
      if (seen.has(k)) continue;
      seen.add(k); all.push(r); inserted++;
    }
    mkdirSync(join(process.cwd(), ".data"), { recursive: true });
    writeFileSync(this.path, JSON.stringify(all));
    return { inserted, duplicates: rows.length - inserted };
  }

  async list(deviceId: string, sinceIso: string) {
    return this.read().filter((r) => r.device_id === deviceId && r.occurred_at >= sinceIso);
  }
}

let cached: EventStore | null = null;
export function getStore(): EventStore {
  if (cached) return cached;
  const url = process.env.SUPABASE_URL;
  const key = process.env.SUPABASE_SERVICE_ROLE_KEY;
  if (url && key) {
    cached = new SupabaseStore(createClient(url, key, { auth: { persistSession: false } }));
  } else if (process.env.VERCEL) {
    // En Vercel el disco es de solo lectura: sin Supabase no hay dónde guardar.
    throw new Error("Falta configurar SUPABASE_URL y SUPABASE_SERVICE_ROLE_KEY en Vercel");
  } else {
    cached = new FileStore();
  }
  return cached;
}
