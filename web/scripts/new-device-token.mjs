// Genera un token para un dispositivo.
// Uso: npm run token -- filomena-01
// - El TOKEN va en el secrets.h del ESP32 (TS_DEVICE_TOKEN). No se sube a ningún lado.
// - La línea DEVICE_TOKENS va en .env.local y en las variables de Vercel (solo el hash).
import { randomBytes, createHash } from "node:crypto";

const id = process.argv[2] ?? "filomena-01";
if (!/^[a-z0-9-]{1,40}$/.test(id)) {
  console.error("id inválido: usá minúsculas, números y guiones");
  process.exit(1);
}
const token = randomBytes(24).toString("base64url");
const hash = createHash("sha256").update(token, "utf8").digest("hex");
console.log(`TOKEN (para secrets.h):   ${token}`);
console.log(`DEVICE_TOKENS (servidor): ${id}:${hash}`);
