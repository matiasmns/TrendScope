import { createHash, timingSafeEqual } from "node:crypto";

export function sha256Hex(s: string): string {
  return createHash("sha256").update(s, "utf8").digest("hex");
}

// DEVICE_TOKENS = "filomena-01:<sha256 del token>,otro-02:<sha256>"
// En el servidor solo viven los hashes; el token en claro está únicamente en el secrets.h del ESP32.
export function parseDeviceTokens(raw: string | undefined): Map<string, string> {
  const map = new Map<string, string>();
  for (const part of (raw ?? "").split(",")) {
    const [id, hash] = part.trim().split(":");
    if (id && hash && /^[0-9a-f]{64}$/.test(hash)) map.set(id, hash);
  }
  return map;
}

export function checkDeviceToken(deviceId: string, authHeader: string | null, tokens: Map<string, string>): boolean {
  const expected = tokens.get(deviceId);
  if (!expected || !authHeader?.startsWith("Bearer ")) return false;
  const got = sha256Hex(authHeader.slice(7).trim());
  const a = Buffer.from(got, "hex");
  const b = Buffer.from(expected, "hex");
  return a.length === b.length && timingSafeEqual(a, b);
}
