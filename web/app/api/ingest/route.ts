import { NextResponse } from "next/server";
import { IngestBatch, toRow } from "@/lib/schema";
import { checkDeviceToken, parseDeviceTokens } from "@/lib/auth";
import { getStore } from "@/lib/store";

export const dynamic = "force-dynamic";
const MAX_BODY = 64 * 1024;

// POST /api/ingest  (Authorization: Bearer <token del dispositivo>)
// Recibe lotes de eventos del ESP32. Idempotente por (device_id, uid).
export async function POST(req: Request) {
  const text = await req.text();
  if (text.length > MAX_BODY) return NextResponse.json({ ok: false, error: "lote demasiado grande" }, { status: 413 });

  let json: unknown;
  try { json = JSON.parse(text); } catch { return NextResponse.json({ ok: false, error: "JSON inválido" }, { status: 400 }); }

  const parsed = IngestBatch.safeParse(json);
  if (!parsed.success) {
    return NextResponse.json({ ok: false, error: "formato inválido", issues: parsed.error.issues.slice(0, 5) }, { status: 400 });
  }
  const { device_id, events } = parsed.data;

  if (!checkDeviceToken(device_id, req.headers.get("authorization"), parseDeviceTokens(process.env.DEVICE_TOKENS))) {
    return NextResponse.json({ ok: false, error: "no autorizado" }, { status: 401 });
  }

  const now = new Date();
  try {
    const store = getStore();
    const result = await store.insert(events.map((e) => toRow(device_id, e, now)));
    return NextResponse.json({ ok: true, ...result, server_time: now.toISOString() });
  } catch (err) {
    console.error("[ingest]", err);
    return NextResponse.json({ ok: false, error: "no se pudo guardar" }, { status: 503 });
  }
}
