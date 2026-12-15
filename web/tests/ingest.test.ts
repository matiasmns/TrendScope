import { describe, expect, it } from "vitest";
import { IngestBatch, toRow } from "@/lib/schema";
import { checkDeviceToken, parseDeviceTokens, sha256Hex } from "@/lib/auth";

const session = {
  uid: "a3f9-42", type: "session", kind: "approach", ad: "C", approach_ad: "D",
  duration_ms: 5200, min_cm: 96, age_ms: 8000, offered: true, offer_code: "K7P2",
};
const vote = { uid: "v-a3f9-1", type: "vote", ad: "B", value: 1, age_ms: 1000 };

describe("IngestBatch", () => {
  it("acepta un lote válido con sesión y voto", () => {
    expect(IngestBatch.safeParse({ device_id: "filomena-01", events: [session, vote] }).success).toBe(true);
  });

  it.each([
    ["publicidad fuera de A-E", { ...session, ad: "Z" }],
    ["kind desconocido", { ...session, kind: "mirando" }],
    ["voto que no es 1 o -1", { ...vote, value: 2 }],
    ["age_ms negativo", { ...session, age_ms: -1 }],
    ["uid con caracteres raros", { ...session, uid: "a b;drop" }],
  ])("rechaza %s", (_n, ev) => {
    expect(IngestBatch.safeParse({ device_id: "filomena-01", events: [ev] }).success).toBe(false);
  });

  it("rechaza lotes vacíos y de más de 100 eventos", () => {
    expect(IngestBatch.safeParse({ device_id: "filomena-01", events: [] }).success).toBe(false);
    const many = Array.from({ length: 101 }, (_, i) => ({ ...vote, uid: `v${i}` }));
    expect(IngestBatch.safeParse({ device_id: "filomena-01", events: many }).success).toBe(false);
  });
});

describe("toRow", () => {
  it("la hora del evento la calcula el servidor: recibido - age_ms", () => {
    const received = new Date("2026-12-12T20:00:10.000Z");
    const row = toRow("filomena-01", IngestBatch.parse({ device_id: "filomena-01", events: [session] }).events[0], received);
    expect(row.occurred_at).toBe("2026-12-12T20:00:02.000Z");
    expect(row.approach_ad).toBe("D");
  });
});

describe("token del dispositivo", () => {
  const tokens = parseDeviceTokens(`filomena-01:${sha256Hex("secreto-1")},mal:xyz`);
  it("acepta el token correcto", () => {
    expect(checkDeviceToken("filomena-01", "Bearer secreto-1", tokens)).toBe(true);
  });
  it.each([
    ["token incorrecto", "filomena-01", "Bearer otro"],
    ["sin Bearer", "filomena-01", "secreto-1"],
    ["sin header", "filomena-01", null],
    ["dispositivo desconocido", "otro-02", "Bearer secreto-1"],
  ])("rechaza %s", (_n, id, header) => {
    expect(checkDeviceToken(id, header, tokens)).toBe(false);
  });
  it("ignora entradas con hash mal formado", () => {
    expect(tokens.has("mal")).toBe(false);
  });
});
