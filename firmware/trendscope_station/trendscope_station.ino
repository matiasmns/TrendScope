// ============================================================
// TrendScope Station · MVP local (12 dic 2026)
// ESP32 + HC-SR04 + 2 botones. El ESP32 arma su propia red Wi-Fi y sirve:
//   http://192.168.4.1/pantalla  → la pantalla para el público (la MSI, F11)
//   http://192.168.4.1/          → el panel del dueño (métricas por variante + CSV)
// Basado en el firmware "Vidriera" con sus 4 arreglos críticos:
//   pines 5/18 (no 2/3), calibración que no se traba, buffer acotado y putULong64.
// Placa: "ESP32 Dev Module" (core "esp32 by Espressif Systems" 3.x).
// ============================================================
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <LittleFS.h>  // flyers de la pantalla (se suben desde el panel)
#include <qrcode.h>   // esp_qrcode, viene con el core de ESP32 (no instalar nada)
#include <algorithm>
#include <cmath>
#include <time.h>

// ============================================================
// CONFIGURACIÓN (modificar acá)
// ============================================================

// Red Wi-Fi. Con WIFI_SSID vacío el ESP32 crea su propia red (modo AP),
// que es el modo previsto para hoy: la MSI se conecta a "TrendScope-Station".
const char* WIFI_SSID     = "";
const char* WIFI_PASSWORD = "";
const char* AP_SSID       = "TrendScope-Station";

// Clave de la red propia (mínimo 8 caracteres) y PIN del panel.
// Los valores reales van en secrets.h (no se sube al repo público). Ver secrets.example.h.
#if __has_include("secrets.h")
#include "secrets.h"
#else
#define TS_AP_PASSWORD "cambiame-1234"
#define TS_ADMIN_PIN   "0000"
#endif
const char* AP_PASSWORD = TS_AP_PASSWORD;
const char* ADMIN_PIN   = TS_ADMIN_PIN;

// Envío a la nube (usa TS_CLOUD_URL / TS_DEVICE_ID / TS_DEVICE_TOKEN de secrets.h).
#include "cloud.h"

// Restaurante. WhatsApp en formato internacional, solo dígitos, sin "+":
// Argentina celular = 549 + código de área sin 0 + número sin 15. Ej: "5491123456789".
// Si queda vacío, el QR muestra solo el código del cupón (sin WhatsApp).
// La Filomena · Bodegón · Marisquería · España 2235 (casi Av. Colón), Mar del Plata.
// Lun a Dom 11 a 16 y 19 a 23 · IG @lafilomenaresto · Fuente: lafilomenaresto.com (12 dic 2026).
// OJO: este es el WhatsApp REAL del restaurante. Para probar en casa, poné el tuyo
// y volvé a este número recién en el local, con el encargado avisado.
const char* RESTAURANT_NAME     = "La Filomena";
const char* RESTAURANT_WHATSAPP = "5492235584421";

// Las 5 publicidades (A-E): textos, colores, promo, gancho y condiciones.
// Cambiá los textos por la promo real del restaurante.
struct Variant {
  const char* key;         // "A", "B", "C"
  const char* style;       // nombre corto para el panel
  const char* headline;    // título grande
  const char* sub;         // bajada
  const char* bg;          // color de fondo
  const char* fg;          // color de texto
  const char* offerTitle;  // título de la oferta (caso 2)
  const char* offerText;   // detalle de la oferta
  const char* offerShort;  // cómo lo pide el cliente por WhatsApp
  const char* teaser;      // gancho corto que se ve en el aviso ("Fainá de regalo")
  const char* terms;       // condiciones visibles en la promo (Ley 24.240)
};

// Cada variante es una publicidad distinta (plato + estética) con SU PROPIA promo.
// Platos y precios de la carta en lafilomenaresto.com (12 dic 2026).
// LAS PROMOS SON PROPUESTAS: confirmalas con el encargado antes de prender la pantalla.
// Lo que se ofrece en el local obliga al comercio (Ley 24.240).
Variant VARIANTS[5] = {
  { "A", "Bodegón clásico",
    "Langostinos al Fernet", "La especialidad de la casa · Cocina casera desde 2007",
    "#7c2d12", "#fff7ed",
    "Postre de la casa, de regalo", "Pedí tus Langostinos al Fernet y el postre de la casa va por nosotros.",
    "postre de regalo con los Langostinos al Fernet",
    "Postre de regalo", "Válido hoy · 1 por mesa · con Langostinos al Fernet" },
  { "B", "Urbana",
    "Rabas. Langostinos. Birra.", "Combo Dúo Marino para 2 · España y Colón",
    "#111827", "#facc15",
    "Una pinta Heller de regalo", "Mostrá este código con tu Combo Dúo Marino y la tercera pinta corre por la casa.",
    "pinta de regalo con el Combo Duo Marino",
    "Pinta Heller de regalo", "Válido hoy · 1 por mesa · con el Combo Dúo Marino" },
  { "C", "Cinematográfica",
    "Sabores que narran el mar", "Picada Josefa para compartir · pesca fresca del puerto",
    "#0c2a43", "#e0f2fe",
    "10% off en tu picada", "Con este código, 10% de descuento en la Picada Josefa para tu mesa.",
    "10% off en la Picada Josefa",
    "10% off en la picada", "Válido hoy · 1 por mesa · sobre la Picada Josefa" },
  { "D", "Fresca de playa",
    "Rabas a la Provenzal", "Crocantes, con ajo y perejil · para picar frente al mar",
    "#0e7490", "#ecfeff",
    "Una limonada de regalo", "Pedí tus Rabas a la Provenzal y la limonada de la casa va por nosotros.",
    "limonada de regalo con las Rabas a la Provenzal",
    "Limonada de regalo", "Válido hoy · 1 por mesa · con Rabas a la Provenzal" },
  { "E", "Pop",
    "Pizza negra", "Masa artesanal con tinta de calamar · probá algo distinto",
    "#831843", "#fdf2f8",
    "¡Fainá de regalo!", "Con tu pizza con tinta de calamar, la porción de fainá corre por la casa.",
    "faina de regalo con la pizza con tinta de calamar",
    "Fainá de regalo", "Válido hoy · 1 por mesa · con la pizza negra" },
};
const uint8_t VARIANT_COUNT = 5;

// Pines. HC-SR04 a 5 V (pin 5V/VIN) y ECHO con divisor 1k/2k (el ESP32 no tolera 5 V).
#if CONFIG_IDF_TARGET_ESP32C6
// ESP32-C6 (la placa del usuario). Evita 8/9/15 (arranque), 12/13 (USB) y 16/17 (UART0).
const uint8_t SENSOR_TRIG_PIN = 2;
const uint8_t SENSOR_ECHO_PIN = 3;
const uint8_t BTN_LIKE_PIN    = 10;  // 👍 Me interesa → a GND (pull-up interno)
const uint8_t BTN_DISLIKE_PIN = 11;  // 👎 No estoy interesado → a GND (pull-up interno)
#else
// ESP32 clásico. Evita 2 (arranque) y 3 (RX del puerto serie).
const uint8_t SENSOR_TRIG_PIN = 5;
const uint8_t SENSOR_ECHO_PIN = 18;
const uint8_t BTN_LIKE_PIN    = 32;
const uint8_t BTN_DISLIKE_PIN = 33;
#endif

// Zonas y tiempos (calibrar en sitio con 3 personas a 3, 2 y 1 m).
const float    MIN_VALID_CM        = 2.0f;
const float    MAX_VALID_CM        = 400.0f;
const float    FAR_CM              = 300.0f;  // más lejos que esto no cuenta
const float    NEAR_CM             = 120.0f;  // zona "cerca" (caso 2)
const float    PRESENCE_DELTA_CM   = 30.0f;   // con calibración: base - 30 cm
const uint32_t STOP_MS             = 3000;    // se frenó (caso 1)
const uint32_t APPROACH_MS         = 1000;    // cerca sostenido → oferta
const uint32_t NEAR_GAP_MS         = 400;     // tolerancia de corte en "cerca"
const uint32_t SESSION_GAP_MS      = 1500;    // tolerancia de corte de la sesión
const uint32_t MIN_SESSION_MS      = 300;     // menos que esto es ruido
const uint32_t STAFF_MS            = 5UL * 60UL * 1000UL;  // >5 min = personal
const uint32_t OFFER_COOLDOWN_MS   = 15000;   // espera entre ofertas (la misma persona recibe una sola por sesión)
const uint32_t OFFER_SHOW_MS       = 20000;   // la oferta queda 20 s en pantalla
const uint32_t VOTE_LOCK_MS        = 3000;    // un voto cada 3 s como máximo
const uint32_t SCREEN_TIMEOUT_MS   = 5000;    // pantalla sin consultar = apagada
const uint32_t SAMPLE_INTERVAL_MS  = 100;     // 10 Hz
const uint32_t ROTATION_MS         = 15000;   // cada variante 20 s en pantalla (y no cambia si hay alguien enfrente)
const uint16_t MAX_SESSIONS        = 200;     // buffer circular (no crece sin límite)
const uint8_t  MEDIAN_N            = 7;       // mediana de 7 lecturas (descarta hasta 3 picos)
const float    NO_ECHO_CM          = 999.0f;  // "sin eco" entra al filtro como lejísimos
const uint32_t NO_ECHO_FAULT_MS    = 60000;   // sin NINGÚN eco por 60 s → aviso de sensor sin lectura
const uint32_t CAL_MS              = 5000;    // calibración: 5 s de pasillo vacío

// Ajustes que se cambian desde el panel (se guardan en la flash, sin recompilar).
struct Tuning {
  float    farCm;       // más lejos que esto no cuenta como persona
  float    nearCm;      // zona "cerca" (caso 2)
  float    deltaCm;     // margen mínimo bajo la referencia calibrada
  uint16_t enterMs;     // presencia sostenida para abrir una sesión (anti-ruido)
  uint16_t stopMs;      // se frenó
  uint16_t approachMs;  // cerca sostenido → oferta
  uint16_t gapMs;       // corte tolerado antes de cerrar la sesión
};
const Tuning TUNING_DEFAULT = { FAR_CM, NEAR_CM, PRESENCE_DELTA_CM, 400, (uint16_t)STOP_MS, (uint16_t)APPROACH_MS, (uint16_t)SESSION_GAP_MS };
Tuning tune = TUNING_DEFAULT;

// ============================================================
// ESTADO
// ============================================================
enum SessionKind : uint8_t { KIND_PASS = 0, KIND_STOP = 1, KIND_APPROACH = 2, KIND_STAFF = 3 };
const char* KIND_NAMES[] = { "pasó", "se frenó", "se acercó", "personal" };

struct SessionRec {
  uint32_t startMs;
  uint32_t durationMs;
  uint32_t startEpoch;      // 0 si no hay hora todavía
  float    minCm;
  float    avgCm;
  uint8_t  kind;
  int8_t   variant;         // variante al aire al empezar (-1 = pantalla apagada)
  int8_t   approachVariant; // variante al aire al acercarse
  bool     offered;
  char     code[6];
  int8_t   vote;            // -1, 0, +1
};

// Índice VARIANT_COUNT = "sin pantalla" (pantalla apagada o sin datos).
struct VStats {
  uint32_t passes;
  uint32_t stops;
  uint32_t approaches;
  uint32_t offers;
  uint32_t likes;
  uint32_t dislikes;
  uint64_t stopDwellMs;
  uint64_t airtimeMs;
};
VStats vstats[VARIANT_COUNT + 1];

SessionRec sessions[MAX_SESSIONS];
uint16_t sessionsHead = 0;   // próxima posición a escribir
uint16_t sessionsCount = 0;

WebServer server(80);
Preferences prefs;
String currentIp = "0.0.0.0";

// Hora: la pantalla manda la hora de la MSI (epoch) porque en modo AP no hay NTP.
uint32_t epochAtSync = 0;
uint32_t millisAtSync = 0;
int16_t  tzOffsetMin = -180;  // Argentina por defecto

// Sensor
float referenceCm = NAN;
float noiseCm = NAN;        // ruido medido en la calibración (desvío absoluto mediano)
float filteredCm = NAN;
float lastRawCm = NAN;
uint32_t lastValidSampleMs = 0;
float medianBuf[MEDIAN_N];
uint8_t medianCount = 0, medianIndex = 0;
uint32_t enterStartMs = 0;  // candidato a sesión (anti-ruido)
uint32_t rejectedSpikes = 0;

// Historial corto para el gráfico del panel (últimos 6 s a 10 Hz).
const uint8_t LIVE_N = 60;
int16_t liveRaw[LIVE_N];
int16_t liveFilt[LIVE_N];
uint8_t liveHead = 0, liveCount = 0;

// Calibración
bool calibrating = false;
uint32_t calSkipUntilMs = 0, calEndMs = 0;
const uint8_t CAL_MAX = 60;
float calBuf[CAL_MAX];
uint8_t calCount = 0;
uint32_t calLastResultMs = 0;
bool calLastOk = true;
float calBlockedCm = NAN;               // última calibración rechazada: algo a esta distancia
const float MIN_REFERENCE_CM = 60.0f;   // una referencia más cerca que esto = sensor tapado

// Wi-Fi con internet (hotspot del celular). Se carga desde el panel.
String staSsid, staPass;
bool staConnected = false;
String staIp = "";
String apIp = "192.168.4.1";
bool restartPending = false;
uint32_t restartAtMs = 0;

// Sesión en curso
bool sActive = false;
uint32_t sStartMs = 0, sLastPresentMs = 0, sStartEpoch = 0;
float sMinCm = 0, sSumCm = 0; uint32_t sSamples = 0;
int8_t sVariant = -1;
uint32_t nearStartMs = 0, lastNearMs = 0;
bool sApproachFired = false, sOffered = false;
int8_t sApproachVariant = -1;
char sCode[6] = "";
int8_t sVote = 0;

// Pantalla y oferta
int8_t currentVariant = -1;
uint32_t lastScreenPollMs = 0;
bool screenEverSeen = false;
uint32_t offerSeq = 0;
uint32_t offerUntilMs = 0;
uint32_t lastOfferMs = 0;
bool everOffered = false;
int8_t offerVariant = -1;
char offerCode[6] = "";
String offerPayload;

// QR (versión máxima 10 = 57x57 módulos)
const int QR_MAX = 57;
uint8_t qrBits[QR_MAX * QR_MAX];
int qrSize = 0;

// Votos
uint32_t voteSeq = 0;
int8_t lastVoteValue = 0;
uint32_t lastVoteMs = 0;
bool everVoted = false;

struct Button {
  uint8_t pin;
  int8_t value;
  bool stable;       // true = suelto (pull-up)
  bool lastRead;
  uint32_t changedMs;
};
Button buttons[2] = {
  { BTN_LIKE_PIN, +1, true, true, 0 },
  { BTN_DISLIKE_PIN, -1, true, true, 0 },
};

uint32_t lastSaveMs = 0;
bool statsDirty = false;

// ============================================================
// UTILIDADES
// ============================================================
uint8_t statIndex(int8_t variant) {
  return (variant >= 0 && variant < VARIANT_COUNT) ? (uint8_t)variant : VARIANT_COUNT;
}

uint32_t nowEpoch(uint32_t ms) {
  if (epochAtSync == 0) return 0;
  return epochAtSync + (ms - millisAtSync) / 1000;
}

String jsonFloat(float v) {
  if (std::isnan(v)) return "null";
  return String(v, 1);
}

String jsonEscape(const char* s) {
  String out;
  for (const char* p = s; *p; p++) {
    char c = *p;
    if (c == '"' || c == '\\') { out += '\\'; out += c; }
    else if (c == '\n') out += "\\n";
    else if ((uint8_t)c < 0x20) out += ' ';
    else out += c;
  }
  return out;
}

String urlEncode(const String& s) {
  const char* hex = "0123456789ABCDEF";
  String out;
  for (size_t i = 0; i < s.length(); i++) {
    uint8_t c = (uint8_t)s[i];
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') out += (char)c;
    else { out += '%'; out += hex[c >> 4]; out += hex[c & 15]; }
  }
  return out;
}

String localClock(uint32_t epoch) {
  if (epoch == 0) return "";
  int32_t t = (int32_t)(epoch + tzOffsetMin * 60L);
  int32_t secOfDay = ((t % 86400) + 86400) % 86400;
  char buf[9];
  snprintf(buf, sizeof(buf), "%02ld:%02ld:%02ld",
           (long)(secOfDay / 3600), (long)((secOfDay % 3600) / 60), (long)(secOfDay % 60));
  return String(buf);
}

bool screenAlive(uint32_t now) {
  return screenEverSeen && (now - lastScreenPollMs <= SCREEN_TIMEOUT_MS);
}

int8_t screenVariant(uint32_t now) {
  return screenAlive(now) ? currentVariant : -1;
}

bool checkPin() {
  return server.hasArg("pin") && server.arg("pin") == ADMIN_PIN;
}

// Flyers: un JPG por variante en LittleFS (/img/a.jpg, /img/b.jpg, /img/c.jpg).
const size_t MAX_IMAGE_BYTES = 270UL * 1024UL;  // 5 x 270 KB entran en la partición por defecto (~1,4 MB)
bool fsReady = false;
uint32_t imageVersion = 1;  // cambia la URL para que el navegador no use la imagen vieja

String imagePath(uint8_t i) {
  String k = VARIANTS[i].key; k.toLowerCase();
  return "/img/" + k + ".jpg";
}

String imageTmpPath(uint8_t i) { return imagePath(i) + ".tmp"; }

// Fotos por fuera del ESP32: una URL por publicidad (internet o un servidor local de la MSI).
// Si está cargada, tiene prioridad sobre la imagen guardada en el ESP32. Se guarda en NVS.
String imageUrl[VARIANT_COUNT];
String imageUrlKey(uint8_t i) { return String("url") + i; }

// Fotos de fábrica (carpeta media/ del repo). Se usan si no se cargó otra URL desde el panel.
#define TS_MEDIA "https://raw.githubusercontent.com/matiasmns/TrendScope/main/media/"
const char* DEFAULT_IMAGE_URLS[VARIANT_COUNT] = {
  "",                                // A · Langostinos al Fernet (falta foto)
  TS_MEDIA "rabas-volcan.jpg",       // B · por ahora el póster de rabas
  TS_MEDIA "c.jpg",                  // C · Gran Picada
  TS_MEDIA "d.jpg",                  // D · Rabas a la Provenzal
  TS_MEDIA "e.jpg",                  // E · Pizza negra
};

bool imageExists(uint8_t i) { return fsReady && LittleFS.exists(imagePath(i)); }

int slotFromArg() {
  if (!server.hasArg("slot")) return -1;
  String s = server.arg("slot"); s.toUpperCase();
  for (uint8_t i = 0; i < VARIANT_COUNT; i++) if (s == VARIANTS[i].key) return i;
  return -1;
}

// ============================================================
// PERSISTENCIA
// ============================================================
void saveStats() {
  prefs.putBytes("vstats", vstats, sizeof(vstats));
  if (!std::isnan(referenceCm)) prefs.putFloat("refCm", referenceCm);
  else prefs.remove("refCm");
  if (!std::isnan(noiseCm)) prefs.putFloat("noiseCm", noiseCm);
  else prefs.remove("noiseCm");
  statsDirty = false;
  lastSaveMs = millis();
}

void saveTuning() { prefs.putBytes("tune", &tune, sizeof(tune)); }

void loadStats() {
  prefs.begin("trendscope", false);
  referenceCm = prefs.getFloat("refCm", NAN);
  noiseCm = prefs.getFloat("noiseCm", NAN);
  memset(vstats, 0, sizeof(vstats));
  if (prefs.getBytesLength("vstats") == sizeof(vstats)) {
    prefs.getBytes("vstats", vstats, sizeof(vstats));
  }
  if (prefs.getBytesLength("tune") == sizeof(tune)) prefs.getBytes("tune", &tune, sizeof(tune));
  staSsid = prefs.getString("wssid", "");
  staPass = prefs.getString("wpass", "");
  for (uint8_t i = 0; i < VARIANT_COUNT; i++) imageUrl[i] = prefs.getString(imageUrlKey(i).c_str(), DEFAULT_IMAGE_URLS[i]);
}

// ============================================================
// SENSOR
// ============================================================
bool readDistanceCm(float& cm) {
  digitalWrite(SENSOR_TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(SENSOR_TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(SENSOR_TRIG_PIN, LOW);
  // 25 ms alcanza para ~4 m ida y vuelta.
  unsigned long us = pulseIn(SENSOR_ECHO_PIN, HIGH, 25000UL);
  if (us == 0) return false;
  float d = (us * 0.0343f) / 2.0f;
  if (d < MIN_VALID_CM || d > MAX_VALID_CM) return false;
  cm = d;
  return true;
}

float addMedianSample(float cm) {
  medianBuf[medianIndex] = cm;
  medianIndex = (medianIndex + 1) % MEDIAN_N;
  if (medianCount < MEDIAN_N) medianCount++;
  if (medianCount < 3) return cm;
  float copy[MEDIAN_N];
  for (uint8_t i = 0; i < medianCount; i++) copy[i] = medianBuf[i];
  std::sort(copy, copy + medianCount);
  return copy[medianCount / 2];
}

void pushLive(float raw, float filt) {
  liveRaw[liveHead] = std::isnan(raw) ? -1 : (int16_t)lroundf(raw);
  liveFilt[liveHead] = std::isnan(filt) ? -1 : (int16_t)lroundf(filt);
  liveHead = (liveHead + 1) % LIVE_N;
  if (liveCount < LIVE_N) liveCount++;
}

// Umbral de presencia: debajo de esto hay alguien.
// Con calibración: referencia menos el margen mayor entre deltaCm y 3 veces el ruido medido + 10 cm.
float detectThresholdCm() {
  // Una referencia guardada de antes que quedó demasiado cerca también se ignora.
  if (!std::isnan(referenceCm) && referenceCm >= MIN_REFERENCE_CM) {
    float margin = tune.deltaCm;
    if (!std::isnan(noiseCm)) margin = std::max(margin, 3.0f * noiseCm + 10.0f);
    return std::min(referenceCm - margin, tune.farCm);
  }
  return tune.farCm;
}

const char* zoneName(float cm, uint32_t now) {
  if (std::isnan(cm) || now - lastValidSampleMs > NO_ECHO_FAULT_MS) return "sin_lectura";
  if (cm >= detectThresholdCm()) return "lejos";
  if (cm < tune.nearCm) return "cerca";
  return "media";
}

// ============================================================
// QR Y OFERTA
// ============================================================
void qrCapture(esp_qrcode_handle_t q) {
  int size = esp_qrcode_get_size(q);
  if (size > QR_MAX) { qrSize = 0; return; }
  qrSize = size;
  for (int y = 0; y < size; y++)
    for (int x = 0; x < size; x++)
      qrBits[y * size + x] = esp_qrcode_get_module(q, x, y) ? 1 : 0;
}

void makeCode(char* out) {
  const char* alphabet = "ABCDEFGHJKMNPQRSTUVWXYZ23456789";  // sin 0/O/1/I/L
  size_t n = strlen(alphabet);
  for (int i = 0; i < 4; i++) out[i] = alphabet[esp_random() % n];
  out[4] = '\0';
}

void createOffer(int8_t variant, uint32_t now) {
  makeCode(offerCode);
  offerVariant = variant;
  const Variant& v = VARIANTS[variant];

  if (strlen(RESTAURANT_WHATSAPP) > 0) {
    String msg = String("Hola! Vengo de la pantalla de ") + RESTAURANT_NAME +
                 ". Quiero mi " + v.offerShort + ". Codigo: " + offerCode;
    offerPayload = String("https://wa.me/") + RESTAURANT_WHATSAPP + "?text=" + urlEncode(msg);
  } else {
    offerPayload = String("CUPON TRENDSCOPE ") + offerCode + " - " + v.offerShort;
  }

  esp_qrcode_config_t cfg;
  cfg.display_func = qrCapture;
  cfg.max_qrcode_version = 10;
  cfg.qrcode_ecc_level = ESP_QRCODE_ECC_MED;
  qrSize = 0;
  if (esp_qrcode_generate(&cfg, offerPayload.c_str()) != ESP_OK || qrSize == 0) {
    Serial.println("No se pudo generar el QR (texto demasiado largo?)");
  }

  offerSeq++;
  offerUntilMs = now + OFFER_SHOW_MS;
  lastOfferMs = now;
  everOffered = true;
  vstats[statIndex(variant)].offers++;
  statsDirty = true;
  Serial.printf("[OFERTA] variante %s codigo %s\n", v.key, offerCode);
}

// ============================================================
// SESIONES (pasó / se frenó / se acercó)
// ============================================================
void startSession(float cm, uint32_t now) {
  sActive = true;
  sStartMs = now;
  sLastPresentMs = now;
  sStartEpoch = nowEpoch(now);
  sMinCm = cm; sSumCm = 0; sSamples = 0;
  sVariant = screenVariant(now);
  nearStartMs = 0; lastNearMs = 0;
  sApproachFired = false; sOffered = false;
  sApproachVariant = -1;
  sCode[0] = '\0';
  sVote = 0;
}

void fireApproach(uint32_t now) {
  sApproachFired = true;
  sApproachVariant = screenVariant(now);
  bool cooldownOk = !everOffered || (now - lastOfferMs >= OFFER_COOLDOWN_MS);
  if (sApproachVariant >= 0 && cooldownOk) {
    createOffer(sApproachVariant, now);
    sOffered = true;
    strncpy(sCode, offerCode, sizeof(sCode));
  } else {
    Serial.printf("[ACERCAMIENTO] sin oferta (%s)\n",
                  sApproachVariant < 0 ? "pantalla apagada" : "cooldown");
  }
}

void endSession() {
  sActive = false;
  uint32_t duration = sLastPresentMs - sStartMs;
  if (duration < MIN_SESSION_MS && !sApproachFired) return;  // ruido

  uint8_t kind;
  if (duration > STAFF_MS) kind = KIND_STAFF;
  else if (sApproachFired) kind = KIND_APPROACH;
  else if (duration >= tune.stopMs) kind = KIND_STOP;
  else kind = KIND_PASS;

  if (kind != KIND_STAFF) {
    VStats& vs = vstats[statIndex(sVariant)];
    vs.passes++;
    if (kind == KIND_STOP || kind == KIND_APPROACH) {
      vs.stops++;
      vs.stopDwellMs += duration;
    }
    if (kind == KIND_APPROACH) vstats[statIndex(sApproachVariant)].approaches++;
    statsDirty = true;
  }

  SessionRec& r = sessions[sessionsHead];
  r.startMs = sStartMs;
  r.durationMs = duration;
  r.startEpoch = sStartEpoch;
  r.minCm = sMinCm;
  r.avgCm = sSamples ? sSumCm / sSamples : sMinCm;
  r.kind = kind;
  r.variant = sVariant;
  r.approachVariant = sApproachVariant;
  r.offered = sOffered;
  strncpy(r.code, sCode, sizeof(r.code));
  r.vote = sVote;
  sessionsHead = (sessionsHead + 1) % MAX_SESSIONS;
  if (sessionsCount < MAX_SESSIONS) sessionsCount++;

  Serial.printf("[SESION] %s %.1fs min %.0fcm\n", KIND_NAMES[kind], duration / 1000.0f, sMinCm);
  cloudQueueSession(kind, sVariant, sApproachVariant, sStartMs, duration, sMinCm, sOffered, sCode);
}

void startCalibration(uint32_t now) {
  if (sActive) endSession();
  enterStartMs = 0;
  calibrating = true;
  calSkipUntilMs = now + 500;
  calEndMs = now + CAL_MS;
  calCount = 0;
}

// La calibración usa lecturas CRUDAS: mediana = referencia, desvío absoluto mediano = ruido.
// Termina aunque no haya ningún eco válido (arreglo crítico del firmware original).
void checkCalibrationEnd(uint32_t now) {
  if (!calibrating || now < calEndMs) return;
  calibrating = false;
  calLastResultMs = now;
  if (calCount >= 15) {
    std::sort(calBuf, calBuf + calCount);
    float med = calBuf[calCount / 2];
    float dev[CAL_MAX];
    for (uint8_t i = 0; i < calCount; i++) dev[i] = fabsf(calBuf[i] - med);
    std::sort(dev, dev + calCount);
    if (med < MIN_REFERENCE_CM) {
      // Algo tapa el sensor (mesa, cable, caja): calibrar con eso dejaría el umbral
      // negativo y el sensor ciego. Se rechaza y se avisa en el panel.
      calBlockedCm = med;
      calLastOk = false;
      Serial.printf("Calibracion RECHAZADA: algo tapa el sensor a %.0f cm. Despeja el frente y recalibra.\n", med);
      return;
    }
    calBlockedCm = NAN;
    referenceCm = med;
    noiseCm = dev[calCount / 2];
    calLastOk = true;
    Serial.printf("Referencia (pasillo vacio): %.1f cm, ruido %.1f cm, umbral %.1f cm\n",
                  referenceCm, noiseCm, detectThresholdCm());
  } else {
    // Sin eco (o casi): nada en 4 m. Se usa el umbral fijo farCm.
    referenceCm = NAN;
    noiseCm = NAN;
    calLastOk = false;
    Serial.println("Calibracion sin eco suficiente: se usa el umbral fijo.");
  }
  saveStats();
}

void processSample(float cm, uint32_t now) {
  if (calibrating) {
    checkCalibrationEnd(now);
    return;
  }

  bool present = cm < detectThresholdCm();
  if (present) {
    if (!sActive) {
      // Anti-ruido: la presencia tiene que sostenerse enterMs antes de abrir sesión.
      if (enterStartMs == 0) enterStartMs = now;
      if (now - enterStartMs < tune.enterMs) return;
      startSession(cm, now);
      sStartMs = enterStartMs;  // la sesión empezó cuando apareció
    }
    sLastPresentMs = now;
    sSumCm += cm; sSamples++;
    if (cm < sMinCm) sMinCm = cm;

    if (cm < tune.nearCm) {
      if (nearStartMs == 0 || now - lastNearMs > NEAR_GAP_MS) nearStartMs = now;
      lastNearMs = now;
      if (!sApproachFired && now - nearStartMs >= tune.approachMs) fireApproach(now);
    }
  } else {
    enterStartMs = 0;
    if (sActive && now - sLastPresentMs >= tune.gapMs) endSession();
  }
}

void processInvalidSample(uint32_t now) {
  checkCalibrationEnd(now);
  enterStartMs = 0;
  if (sActive && now - sLastPresentMs >= tune.gapMs) endSession();
  if (now - lastValidSampleMs > 1000) {
    medianCount = 0; medianIndex = 0;
    filteredCm = NAN;
  }
}

// ============================================================
// BOTONES 👍 / 👎
// ============================================================
void registerVote(int8_t value, uint32_t now) {
  if (everVoted && now - lastVoteMs < VOTE_LOCK_MS) return;
  if (sActive && sVote != 0) return;  // un voto por sesión
  int8_t v = screenVariant(now);
  VStats& vs = vstats[statIndex(v)];
  if (value > 0) vs.likes++; else vs.dislikes++;
  if (sActive) sVote = value;
  lastVoteMs = now;
  everVoted = true;
  lastVoteValue = value;
  voteSeq++;
  statsDirty = true;
  Serial.printf("[VOTO] %s variante %d\n", value > 0 ? "+1" : "-1", v);
  cloudQueueVote(v, value, now);
}

void pollButtons(uint32_t now) {
  for (auto& b : buttons) {
    bool r = digitalRead(b.pin) == HIGH;
    if (r != b.lastRead) { b.lastRead = r; b.changedMs = now; }
    if (now - b.changedMs >= 50 && r != b.stable) {
      b.stable = r;
      if (!r) registerVote(b.value, now);  // flanco de bajada = apretado
    }
  }
}

#include "pages.h"

// ============================================================
// API
// ============================================================
void handleConfig() {
  String j = "{\"rotationMs\":" + String(ROTATION_MS) + ",\"offerMs\":" + String(OFFER_SHOW_MS) +
             ",\"brand\":\"" + jsonEscape(RESTAURANT_NAME) + "\",\"whatsapp\":" + (strlen(RESTAURANT_WHATSAPP) ? "true" : "false") +
             ",\"variants\":[";
  for (uint8_t i = 0; i < VARIANT_COUNT; i++) {
    const Variant& v = VARIANTS[i];
    if (i) j += ",";
    j += "{\"key\":\"" + jsonEscape(v.key) + "\",\"style\":\"" + jsonEscape(v.style) +
         "\",\"headline\":\"" + jsonEscape(v.headline) + "\",\"sub\":\"" + jsonEscape(v.sub) +
         "\",\"bg\":\"" + jsonEscape(v.bg) + "\",\"fg\":\"" + jsonEscape(v.fg) +
         "\",\"offerTitle\":\"" + jsonEscape(v.offerTitle) + "\",\"offerText\":\"" + jsonEscape(v.offerText) +
         "\",\"teaser\":\"" + jsonEscape(v.teaser) + "\",\"terms\":\"" + jsonEscape(v.terms) +
         "\",\"image\":\"" + (imageUrl[i].length() ? jsonEscape(imageUrl[i].c_str())
                              : (imageExists(i) ? imagePath(i) + "?v=" + String(imageVersion) : String(""))) + "\"}";
  }
  j += "]}";
  server.send(200, "application/json", j);
}

uint32_t totalLikes() {
  uint32_t n = 0;
  for (uint8_t i = 0; i <= VARIANT_COUNT; i++) n += vstats[i].likes;
  return n;
}

// La pantalla consulta esto cada 300 ms: es su latido, informa la variante al aire
// (para atribuir) y la primera vez manda la hora de la MSI.
void handleScreen() {
  uint32_t now = millis();
  if (server.hasArg("t") && epochAtSync == 0) {
    long t = server.arg("t").toInt();
    if (t > 1700000000L) {
      epochAtSync = (uint32_t)t;
      millisAtSync = now;
      if (server.hasArg("tz")) tzOffsetMin = (int16_t)server.arg("tz").toInt();
    }
  }
  if (screenAlive(now) && currentVariant >= 0) {
    vstats[statIndex(currentVariant)].airtimeMs += now - lastScreenPollMs;
  }
  int v = server.hasArg("v") ? server.arg("v").toInt() : -1;
  currentVariant = (v >= 0 && v < VARIANT_COUNT) ? (int8_t)v : -1;
  lastScreenPollMs = now;
  screenEverSeen = true;

  bool offerActive = everOffered && (int32_t)(offerUntilMs - now) > 0;
  String j = "{\"offerSeq\":" + String(offerSeq) + ",\"offerActive\":" + (offerActive ? "true" : "false") +
             ",\"voteSeq\":" + String(voteSeq) + ",\"lastVote\":" + String(lastVoteValue) +
             ",\"present\":" + ((sActive || enterStartMs != 0) ? "true" : "false") +
             ",\"offerVariant\":" + String(offerVariant) + ",\"offerCode\":\"" + String(offerCode) + "\"" +
             // Para el medidor de cercanía de la pantalla ("Estás a 2,4 m · acercate").
             ",\"distanceCm\":" + jsonFloat(filteredCm <= MAX_VALID_CM ? filteredCm : NAN) +
             ",\"farCm\":" + jsonFloat(detectThresholdCm()) + ",\"nearCm\":" + String(tune.nearCm, 0) +
             // Prueba social REAL: total de "Me interesa" registrados (nunca un número inventado).
             ",\"likes\":" + String(totalLikes()) +
             ",\"zone\":\"" + zoneName(filteredCm, now) + "\"}";
  server.send(200, "application/json", j);
}

void handleOffer() {
  uint32_t now = millis();
  int32_t remaining = everOffered ? (int32_t)(offerUntilMs - now) : 0;
  if (remaining < 0) remaining = 0;
  String j;
  j.reserve(qrSize * (qrSize + 3) + 200);
  j = "{\"seq\":" + String(offerSeq) + ",\"code\":\"" + String(offerCode) + "\",\"variant\":" + String(offerVariant) +
      ",\"remainingMs\":" + String(remaining) + ",\"size\":" + String(qrSize) + ",\"rows\":[";
  for (int y = 0; y < qrSize; y++) {
    if (y) j += ",";
    j += '"';
    for (int x = 0; x < qrSize; x++) j += qrBits[y * qrSize + x] ? '1' : '0';
    j += '"';
  }
  j += "]}";
  server.send(200, "application/json", j);
}

void handleStatus() {
  uint32_t now = millis();
  int8_t sv = screenVariant(now);
  String j = "{";
  // Filtrada >= alcance máximo = "nada enfrente": se informa null (el panel muestra "--").
  j += "\"distanceCm\":" + jsonFloat(filteredCm <= MAX_VALID_CM ? filteredCm : NAN) + ",";
  j += "\"referenceCm\":" + jsonFloat(referenceCm) + ",";
  j += "\"thresholdCm\":" + jsonFloat(detectThresholdCm()) + ",";
  j += "\"zone\":\"" + String(zoneName(filteredCm, now)) + "\",";
  j += "\"calibrating\":" + String(calibrating ? "true" : "false") + ",";
  j += "\"calOk\":" + String(calLastOk ? "true" : "false") + ",";
  j += "\"sessionActive\":" + String(sActive ? "true" : "false") + ",";
  j += "\"sessionMs\":" + String(sActive ? now - sStartMs : 0) + ",";
  j += "\"sessionApproach\":" + String(sApproachFired ? "true" : "false") + ",";
  j += "\"screenAlive\":" + String(screenAlive(now) ? "true" : "false") + ",";
  j += "\"variantKey\":\"" + String(sv >= 0 ? VARIANTS[sv].key : "-") + "\",";
  j += "\"clock\":\"" + localClock(nowEpoch(now)) + "\",";
  j += "\"uptimeMs\":" + String(now) + ",";
  j += "\"ip\":\"" + currentIp + "\",";
  j += "\"rawCm\":" + jsonFloat(lastRawCm) + ",";
  j += "\"noiseCm\":" + jsonFloat(noiseCm) + ",";
  j += "\"calBlockedCm\":" + jsonFloat(calBlockedCm) + ",";
  j += "\"tune\":{\"farCm\":" + String(tune.farCm, 0) + ",\"nearCm\":" + String(tune.nearCm, 0) +
       ",\"deltaCm\":" + String(tune.deltaCm, 0) + ",\"enterMs\":" + String(tune.enterMs) +
       ",\"stopMs\":" + String(tune.stopMs) + ",\"approachMs\":" + String(tune.approachMs) +
       ",\"gapMs\":" + String(tune.gapMs) + "},";
  j += "\"cloud\":{\"enabled\":" + String(cloudEnabled() ? "true" : "false") + ",\"pending\":" + String(cloudPending()) +
       ",\"sent\":" + String((uint32_t)cloudSentTotal) + ",\"lastCode\":" + String((int)cloudLastCode) +
       ",\"lastOkAgoMs\":" + String(cloudLastOkMs ? now - cloudLastOkMs : 0) + "},";
  j += "\"wifi\":{\"ssid\":\"" + jsonEscape(staSsid.c_str()) + "\",\"connected\":" + String(staConnected ? "true" : "false") +
       ",\"staIp\":\"" + staIp + "\",\"apIp\":\"" + apIp + "\",\"apSsid\":\"" + AP_SSID + "\"},";
  j += "\"variants\":[";
  for (uint8_t i = 0; i <= VARIANT_COUNT; i++) {
    const VStats& s = vstats[i];
    if (i) j += ",";
    j += "{\"key\":\"" + String(i < VARIANT_COUNT ? VARIANTS[i].key : "—") + "\",";
    j += "\"style\":\"" + jsonEscape(i < VARIANT_COUNT ? VARIANTS[i].style : "sin pantalla") + "\",";
    j += "\"passes\":" + String(s.passes) + ",\"stops\":" + String(s.stops) +
         ",\"approaches\":" + String(s.approaches) + ",\"offers\":" + String(s.offers) +
         ",\"likes\":" + String(s.likes) + ",\"dislikes\":" + String(s.dislikes) +
         ",\"stopDwellMs\":" + String((uint32_t)std::min<uint64_t>(s.stopDwellMs, 0xFFFFFFFFULL)) +
         ",\"airtimeMs\":" + String((uint32_t)std::min<uint64_t>(s.airtimeMs, 0xFFFFFFFFULL)) + "}";
  }
  j += "]}";
  server.send(200, "application/json", j);
}

String variantLabel(int8_t v) {
  return (v >= 0 && v < VARIANT_COUNT) ? String(VARIANTS[v].key) : String("-");
}

// Recorre el buffer circular de la más nueva a la más vieja.
template <typename F>
void forEachSessionNewestFirst(uint16_t limit, F fn) {
  for (uint16_t k = 0; k < sessionsCount && k < limit; k++) {
    uint16_t idx = (sessionsHead + MAX_SESSIONS - 1 - k) % MAX_SESSIONS;
    fn(sessions[idx], k);
  }
}

void handleSessions() {
  String j = "[";
  forEachSessionNewestFirst(30, [&](const SessionRec& r, uint16_t k) {
    if (k) j += ",";
    int8_t v = r.kind == KIND_APPROACH ? r.approachVariant : r.variant;
    j += "{\"startMs\":" + String(r.startMs) + ",\"clock\":\"" + localClock(r.startEpoch) +
         "\",\"durationMs\":" + String(r.durationMs) + ",\"minCm\":" + String(r.minCm, 1) +
         ",\"kind\":\"" + KIND_NAMES[r.kind] + "\",\"variant\":\"" + variantLabel(v) +
         "\",\"code\":\"" + String(r.code) + "\",\"vote\":" + String(r.vote) + "}";
  });
  j += "]";
  server.send(200, "application/json", j);
}

void handleCsv() {
  String csv = "hora,epoch,tipo,duracion_s,dist_min_cm,dist_prom_cm,variante_inicio,variante_acercamiento,oferta,cupon,voto\n";
  // CSV en orden cronológico (de la más vieja a la más nueva).
  for (uint16_t k = 0; k < sessionsCount; k++) {
    uint16_t idx = (sessionsHead + MAX_SESSIONS - sessionsCount + k) % MAX_SESSIONS;
    const SessionRec& r = sessions[idx];
    csv += localClock(r.startEpoch) + "," + String(r.startEpoch) + "," + KIND_NAMES[r.kind] + "," +
           String(r.durationMs / 1000.0, 1) + "," + String(r.minCm, 1) + "," + String(r.avgCm, 1) + "," +
           variantLabel(r.variant) + "," + variantLabel(r.approachVariant) + "," +
           (r.offered ? "si" : "no") + "," + String(r.code) + "," + String(r.vote) + "\n";
  }
  csv += "\n# totales por variante\nvariante,estilo,al_aire_s,pasadas,frenadas,acercamientos,ofertas,likes,dislikes,permanencia_prom_s\n";
  for (uint8_t i = 0; i <= VARIANT_COUNT; i++) {
    const VStats& s = vstats[i];
    csv += String(i < VARIANT_COUNT ? VARIANTS[i].key : "-") + "," + String(i < VARIANT_COUNT ? VARIANTS[i].style : "sin pantalla") + "," +
           String((double)s.airtimeMs / 1000.0, 0) + "," + String(s.passes) + "," + String(s.stops) + "," +
           String(s.approaches) + "," + String(s.offers) + "," + String(s.likes) + "," + String(s.dislikes) + "," +
           String(s.stops ? (double)s.stopDwellMs / s.stops / 1000.0 : 0.0, 1) + "\n";
  }
  server.sendHeader("Content-Disposition", "attachment; filename=\"trendscope-station.csv\"");
  server.send(200, "text/csv; charset=utf-8", csv);
}

void handleCalibrate() {
  if (!checkPin()) { server.send(403, "application/json", "{\"ok\":false}"); return; }
  startCalibration(millis());
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleTestOffer() {
  if (!checkPin()) { server.send(403, "application/json", "{\"ok\":false}"); return; }
  uint32_t now = millis();
  int8_t v = screenVariant(now);
  createOffer(v >= 0 ? v : 0, now);
  // La prueba no cuenta en las métricas.
  vstats[statIndex(v >= 0 ? v : 0)].offers--;
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleReset() {
  if (!checkPin()) { server.send(403, "application/json", "{\"ok\":false}"); return; }
  sActive = false;
  sessionsHead = 0; sessionsCount = 0;
  memset(vstats, 0, sizeof(vstats));
  saveStats();
  server.send(200, "application/json", "{\"ok\":true}");
}

// ---------- Flyers (imágenes de cada variante en LittleFS) ----------
bool uploadRejected = false;
bool uploadTooBig = false;
size_t uploadBytes = 0;
File uploadFile;

void handleImages() {
  String j = "{\"fsOk\":" + String(fsReady ? "true" : "false");
  if (fsReady) {
    j += ",\"totalBytes\":" + String((uint32_t)LittleFS.totalBytes()) + ",\"usedBytes\":" + String((uint32_t)LittleFS.usedBytes());
  }
  j += ",\"maxBytes\":" + String(MAX_IMAGE_BYTES) + ",\"images\":[";
  for (uint8_t i = 0; i < VARIANT_COUNT; i++) {
    if (i) j += ",";
    bool ok = imageExists(i);
    uint32_t size = 0;
    if (ok) { File f = LittleFS.open(imagePath(i), "r"); size = f ? f.size() : 0; if (f) f.close(); }
    j += "{\"key\":\"" + String(VARIANTS[i].key) + "\",\"url\":\"" + (ok ? imagePath(i) + "?v=" + String(imageVersion) : String("")) +
         "\",\"bytes\":" + String(size) + ",\"extUrl\":\"" + jsonEscape(imageUrl[i].c_str()) + "\"}";
  }
  j += "]}";
  server.send(200, "application/json", j);
}

void handleUploadChunk() {
  HTTPUpload& up = server.upload();
  int slot = slotFromArg();
  if (up.status == UPLOAD_FILE_START) {
    uploadRejected = !checkPin() || slot < 0 || !fsReady;
    uploadTooBig = false;
    uploadBytes = 0;
    if (!uploadRejected) {
      LittleFS.mkdir("/img");
      uploadFile = LittleFS.open(imageTmpPath(slot), "w");
      if (!uploadFile) uploadRejected = true;
    }
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (uploadRejected || uploadTooBig) return;
    uploadBytes += up.currentSize;
    if (uploadBytes > MAX_IMAGE_BYTES) {
      uploadTooBig = true;
      uploadFile.close();
      LittleFS.remove(imageTmpPath(slot));
      return;
    }
    uploadFile.write(up.buf, up.currentSize);
  } else if (up.status == UPLOAD_FILE_END || up.status == UPLOAD_FILE_ABORTED) {
    if (uploadRejected || uploadTooBig) return;
    uploadFile.close();
    if (up.status == UPLOAD_FILE_ABORTED || uploadBytes == 0) {
      LittleFS.remove(imageTmpPath(slot));
      uploadRejected = true;
      return;
    }
    // Recién al terminar bien se reemplaza la imagen anterior.
    LittleFS.remove(imagePath(slot));
    LittleFS.rename(imageTmpPath(slot), imagePath(slot));
    imageVersion++;
  }
}

void handleUploadDone() {
  if (uploadRejected && !checkPin()) { server.send(403, "application/json", "{\"ok\":false,\"error\":\"PIN incorrecto\"}"); return; }
  if (uploadTooBig) {
    server.send(413, "application/json", "{\"ok\":false,\"error\":\"La imagen supera " + String(MAX_IMAGE_BYTES / 1024) + " KB\"}");
    return;
  }
  if (uploadRejected) { server.send(400, "application/json", "{\"ok\":false,\"error\":\"No se pudo guardar (¿falta espacio?)\"}"); return; }
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleImageDelete() {
  if (!checkPin()) { server.send(403, "application/json", "{\"ok\":false}"); return; }
  int slot = slotFromArg();
  if (slot < 0 || !fsReady) { server.send(400, "application/json", "{\"ok\":false}"); return; }
  LittleFS.remove(imagePath(slot));
  imageVersion++;
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleImageUrl() {
  if (!checkPin()) { server.send(403, "application/json", "{\"ok\":false}"); return; }
  int slot = slotFromArg();
  if (slot < 0) { server.send(400, "application/json", "{\"ok\":false,\"error\":\"Publicidad inválida\"}"); return; }
  String u = server.arg("url"); u.trim();
  if (u.length() && !(u.startsWith("http://") || u.startsWith("https://"))) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"La URL tiene que empezar con http:// o https://\"}"); return;
  }
  if (u.length() > 400) { server.send(400, "application/json", "{\"ok\":false,\"error\":\"URL demasiado larga\"}"); return; }
  imageUrl[slot] = u;
  if (u.length()) prefs.putString(imageUrlKey(slot).c_str(), u);
  else prefs.remove(imageUrlKey(slot).c_str());
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleImageFile() {
  String path = server.uri();
  if (!fsReady || !LittleFS.exists(path)) { server.send(404, "text/plain", "Sin imagen"); return; }
  File f = LittleFS.open(path, "r");
  server.sendHeader("Cache-Control", "max-age=86400");  // la URL lleva ?v=N: se renueva al subir otra
  server.streamFile(f, "image/jpeg");
  f.close();
}

void setupWebServer() {
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html; charset=utf-8", PANEL_HTML); });
  server.on("/pantalla", HTTP_GET, []() { server.send_P(200, "text/html; charset=utf-8", SCREEN_HTML); });
  server.on("/api/config", HTTP_GET, handleConfig);
  server.on("/api/screen", HTTP_GET, handleScreen);
  server.on("/api/offer", HTTP_GET, handleOffer);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/sessions", HTTP_GET, handleSessions);
  server.on("/api/sessions.csv", HTTP_GET, handleCsv);
  server.on("/api/calibrate", HTTP_POST, handleCalibrate);
  server.on("/api/test-offer", HTTP_POST, handleTestOffer);
  server.on("/api/reset", HTTP_POST, handleReset);
  server.on("/api/images", HTTP_GET, handleImages);
  server.on("/api/upload", HTTP_POST, handleUploadDone, handleUploadChunk);
  server.on("/api/image-delete", HTTP_POST, handleImageDelete);
  server.on("/api/image-url", HTTP_POST, handleImageUrl);
  server.on("/api/tune", HTTP_POST, handleTune);
  server.on("/api/live", HTTP_GET, handleLive);
  server.on("/api/wifi-scan", HTTP_GET, handleWifiScan);
  server.on("/api/wifi", HTTP_POST, handleWifiSave);
  for (uint8_t i = 0; i < VARIANT_COUNT; i++) server.on(imagePath(i).c_str(), HTTP_GET, handleImageFile);
  server.onNotFound([]() { server.send(404, "text/plain", "No encontrado"); });
  server.begin();
}

// ============================================================
// RED
// ============================================================
// Red: el ESP32 SIEMPRE arma su red "TrendScope-Station" (192.168.4.1) para configurarlo.
// Si en el panel se cargó un Wi-Fi con internet (hotspot del celular), además se conecta a él:
// la MSI se conecta al hotspot (y tiene internet) y abre el ESP32 por la IP que da el hotspot.
void setupNetwork() {
  String ssid = staSsid.length() ? staSsid : String(WIFI_SSID);
  String pass = staSsid.length() ? staPass : String(WIFI_PASSWORD);

  if (ssid.length()) {
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(AP_SSID, AP_PASSWORD);
    WiFi.begin(ssid.c_str(), pass.c_str());
    uint32_t start = millis();
    while (millis() - start < 15000 && WiFi.status() != WL_CONNECTED) delay(250);
    staConnected = WiFi.status() == WL_CONNECTED;
    if (staConnected) {
      staIp = WiFi.localIP().toString();
      currentIp = staIp;
      MDNS.begin("trendscope");
      MDNS.addService("http", "tcp", 80);
      Serial.printf("[RED] Hotspot '%s' OK. Pantalla: http://%s/pantalla  Panel: http://%s/  (o http://trendscope.local/)\n",
                    ssid.c_str(), staIp.c_str(), staIp.c_str());
    } else {
      // Se queda en AP+STA: el loop reintenta cada 20 s (el hotspot del celular a veces tarda).
      Serial.printf("[RED] Todavia no conecta a '%s' (¿clave? ¿banda 2,4 GHz?). Reintento cada 20 s; mientras, red propia.\n", ssid.c_str());
    }
  } else {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASSWORD);
  }
  apIp = WiFi.softAPIP().toString();
  if (!staConnected) currentIp = apIp;
  Serial.printf("Red propia: %s  Clave: %s  Pantalla: http://%s/pantalla   Panel: http://%s/\n",
                AP_SSID, AP_PASSWORD, apIp.c_str(), apIp.c_str());
}

// ---------- Ajustes, Wi-Fi y gráfico en vivo ----------
float argFloat(const char* name, float def, float lo, float hi) {
  if (!server.hasArg(name)) return def;
  float v = server.arg(name).toFloat();
  return std::min(hi, std::max(lo, v));
}

void handleTune() {
  if (!checkPin()) { server.send(403, "application/json", "{\"ok\":false}"); return; }
  if (server.hasArg("reset")) {
    tune = TUNING_DEFAULT;
  } else {
    tune.farCm      = argFloat("farCm", tune.farCm, 80, 400);
    tune.nearCm     = argFloat("nearCm", tune.nearCm, 30, 250);
    tune.deltaCm    = argFloat("deltaCm", tune.deltaCm, 5, 150);
    tune.enterMs    = (uint16_t)argFloat("enterMs", tune.enterMs, 0, 3000);
    tune.stopMs     = (uint16_t)argFloat("stopMs", tune.stopMs, 1000, 15000);
    tune.approachMs = (uint16_t)argFloat("approachMs", tune.approachMs, 500, 6000);
    tune.gapMs      = (uint16_t)argFloat("gapMs", tune.gapMs, 300, 5000);
    if (tune.nearCm >= tune.farCm) tune.nearCm = tune.farCm - 20;
  }
  saveTuning();
  Serial.printf("[AJUSTES] lejos<%.0f cerca<%.0f margen %.0f entrada %ums frenada %ums acercamiento %ums corte %ums\n",
                tune.farCm, tune.nearCm, tune.deltaCm, tune.enterMs, tune.stopMs, tune.approachMs, tune.gapMs);
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleLive() {
  String j = "{\"raw\":[";
  String f = "],\"filt\":[";
  for (uint8_t k = 0; k < liveCount; k++) {
    uint8_t idx = (liveHead + LIVE_N - liveCount + k) % LIVE_N;
    if (k) { j += ","; f += ","; }
    j += String(liveRaw[idx]);
    f += String(liveFilt[idx]);
  }
  j += f + "],\"threshold\":" + jsonFloat(detectThresholdCm()) + ",\"near\":" + String(tune.nearCm, 0) +
       ",\"reference\":" + jsonFloat(referenceCm) + "}";
  server.send(200, "application/json", j);
}

void handleWifiScan() {
  int n = WiFi.scanNetworks();
  String j = "[";
  int shown = 0;
  for (int i = 0; i < n && shown < 15; i++) {
    String s = WiFi.SSID(i);
    if (!s.length() || s == AP_SSID) continue;
    if (shown++) j += ",";
    j += "{\"ssid\":\"" + jsonEscape(s.c_str()) + "\",\"rssi\":" + String(WiFi.RSSI(i)) + "}";
  }
  j += "]";
  WiFi.scanDelete();
  server.send(200, "application/json", j);
}

void handleWifiSave() {
  if (!checkPin()) { server.send(403, "application/json", "{\"ok\":false}"); return; }
  if (server.hasArg("forget")) {
    prefs.remove("wssid"); prefs.remove("wpass");
  } else {
    String s = server.arg("ssid"); s.trim();
    if (!s.length()) { server.send(400, "application/json", "{\"ok\":false,\"error\":\"Falta el nombre de la red\"}"); return; }
    prefs.putString("wssid", s);
    prefs.putString("wpass", server.arg("pass"));
  }
  saveStats();
  server.send(200, "application/json", "{\"ok\":true}");
  restartPending = true;
  restartAtMs = millis() + 1500;
}

// ============================================================
// SETUP / LOOP
// ============================================================
void setup() {
  Serial.begin(115200);
  delay(300);
  pinMode(SENSOR_TRIG_PIN, OUTPUT);
  pinMode(SENSOR_ECHO_PIN, INPUT);
  digitalWrite(SENSOR_TRIG_PIN, LOW);
  pinMode(BTN_LIKE_PIN, INPUT_PULLUP);
  pinMode(BTN_DISLIKE_PIN, INPUT_PULLUP);

  loadStats();
  // true = formatea la partición la primera vez (no borra nada más que los flyers).
  fsReady = LittleFS.begin(true);
  if (!fsReady) Serial.println("LittleFS no disponible: la pantalla usa diapositivas de texto.");
  setupNetwork();
  setupWebServer();
  cloudBegin();
  Serial.println("TrendScope Station lista. Calibrá desde el panel con el pasillo vacío.");
}

void loop() {
  server.handleClient();
  uint32_t now = millis();
  pollButtons(now);

  static uint32_t lastSampleMs = 0;
  if (now - lastSampleMs >= SAMPLE_INTERVAL_MS) {
    lastSampleMs = now;
    float raw;
    if (readDistanceCm(raw)) {
      lastValidSampleMs = now;
      lastRawCm = raw;
      if (calibrating && now >= calSkipUntilMs && now < calEndMs && calCount < CAL_MAX) calBuf[calCount++] = raw;
      filteredCm = addMedianSample(raw);
      processSample(filteredCm, now);
      pushLive(raw, filteredCm);
    } else {
      // Sin eco = no hay nada en el alcance del sensor. Se cuenta como "lejos" dentro del
      // filtro: si no, la mediana se arma solo con ecos sueltos (paredes, rebotes) y
      // detecta personas que no existen.
      lastRawCm = NAN;
      checkCalibrationEnd(now);
      if (now - lastValidSampleMs <= NO_ECHO_FAULT_MS) {
        filteredCm = addMedianSample(NO_ECHO_CM);
        processSample(filteredCm, now);
      } else {
        processInvalidSample(now);  // demasiado tiempo sin ningún eco: posible falla de cableado
      }
      pushLive(NAN, std::isnan(filteredCm) ? NAN : std::min(filteredCm, MAX_VALID_CM));
    }
  }

  // Reinicio diferido (después de guardar el Wi-Fi, para que la respuesta llegue al navegador).
  if (restartPending && (int32_t)(now - restartAtMs) >= 0) ESP.restart();

  // Reconexión al hotspot: si hay uno guardado y se cayó (o nunca conectó), reintentar cada 20 s.
  static uint32_t lastWifiTryMs = 0;
  if (staSsid.length()) {
    bool up = WiFi.status() == WL_CONNECTED;
    if (up && !staConnected) {
      staConnected = true;
      staIp = WiFi.localIP().toString();
      currentIp = staIp;
      MDNS.end();
      MDNS.begin("trendscope");
      MDNS.addService("http", "tcp", 80);
      Serial.printf("[RED] Conectado a '%s'. Pantalla: http://%s/pantalla  Panel: http://%s/\n",
                    staSsid.c_str(), staIp.c_str(), staIp.c_str());
    } else if (!up) {
      if (staConnected) {
        staConnected = false;
        currentIp = apIp;
        Serial.println("[RED] Se cortó el hotspot: reintento cada 20 s (la red propia sigue activa).");
      }
      if (now - lastWifiTryMs >= 20000) {
        lastWifiTryMs = now;
        WiFi.disconnect(false, false);
        WiFi.begin(staSsid.c_str(), staPass.c_str());
      }
    }
  }

  // Recordatorio por el puerto serie de cómo entrar (útil en modo hotspot).
  static uint32_t lastIpLogMs = 0;
  if (now - lastIpLogMs >= 15000) {
    lastIpLogMs = now;
    if (staConnected) Serial.printf("[RED] Hotspot '%s' OK. Pantalla: http://%s/pantalla  Panel: http://%s/\n",
                                    staSsid.c_str(), WiFi.localIP().toString().c_str(), WiFi.localIP().toString().c_str());
  }

  // Guardar totales cada 60 s (no en cada visita: cuida la flash).
  if (statsDirty && now - lastSaveMs >= 60000) saveStats();
  delay(2);
}
