import { z } from "zod";

// Contrato del lote que manda el ESP32 a POST /api/ingest.
// Las horas las pone el servidor: el ESP32 solo dice hace cuánto pasó (age_ms).
export const AD_KEY = z.string().regex(/^[A-E]$/);
const adOrNone = AD_KEY.nullable();
const uid = z.string().min(1).max(40).regex(/^[A-Za-z0-9_-]+$/);
const ageMs = z.number().int().min(0).max(6 * 60 * 60 * 1000); // hasta 6 h en la cola del ESP32

export const SessionEvent = z.object({
  uid,
  type: z.literal("session"),
  kind: z.enum(["pass", "stop", "approach", "staff"]),
  ad: adOrNone, // publicidad al aire cuando empezó la sesión
  approach_ad: adOrNone, // publicidad al aire cuando se acercó (la de la promo)
  duration_ms: z.number().int().min(0).max(60 * 60 * 1000),
  min_cm: z.number().min(0).max(1000),
  age_ms: ageMs,
  offered: z.boolean(),
  offer_code: z.string().regex(/^[A-Z0-9]{4,8}$/).nullable(),
});

export const VoteEvent = z.object({
  uid,
  type: z.literal("vote"),
  ad: adOrNone,
  value: z.union([z.literal(1), z.literal(-1)]),
  age_ms: ageMs,
});

export const IngestEvent = z.discriminatedUnion("type", [SessionEvent, VoteEvent]);
export type IngestEvent = z.infer<typeof IngestEvent>;

export const IngestBatch = z.object({
  device_id: z.string().min(1).max(40).regex(/^[a-z0-9-]+$/),
  events: z.array(IngestEvent).min(1).max(100),
});
export type IngestBatch = z.infer<typeof IngestBatch>;

// Fila guardada (igual en el archivo local y en Supabase).
export type EventRow = {
  device_id: string;
  uid: string;
  type: "session" | "vote";
  kind: "pass" | "stop" | "approach" | "staff" | null;
  ad: string | null;
  approach_ad: string | null;
  duration_ms: number | null;
  min_cm: number | null;
  offered: boolean | null;
  offer_code: string | null;
  vote: number | null;
  occurred_at: string; // ISO, calculada por el servidor
  received_at: string; // ISO
};

export function toRow(deviceId: string, e: IngestEvent, receivedAt: Date): EventRow {
  const occurred = new Date(receivedAt.getTime() - e.age_ms).toISOString();
  const base = { device_id: deviceId, uid: e.uid, occurred_at: occurred, received_at: receivedAt.toISOString() };
  if (e.type === "session") {
    return {
      ...base, type: "session", kind: e.kind, ad: e.ad, approach_ad: e.approach_ad,
      duration_ms: e.duration_ms, min_cm: e.min_cm, offered: e.offered, offer_code: e.offer_code, vote: null,
    };
  }
  return {
    ...base, type: "vote", kind: null, ad: e.ad, approach_ad: null,
    duration_ms: null, min_cm: null, offered: null, offer_code: null, vote: e.value,
  };
}
