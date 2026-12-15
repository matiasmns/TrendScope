#pragma once
// ============================================================
// Envío a la nube (parte B, día 13)
// Cola de eventos en RAM → POST /api/ingest por lotes, en una tarea aparte
// (una conexión lenta no traba el sensor ni la pantalla). Idempotente: si un
// lote se reenvía, el servidor descarta los repetidos por (device_id, uid).
// Se activa solo si secrets.h define TS_CLOUD_URL, TS_DEVICE_ID y TS_DEVICE_TOKEN.
// ============================================================
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>

#ifndef TS_CLOUD_URL
#define TS_CLOUD_URL ""
#endif
#ifndef TS_DEVICE_ID
#define TS_DEVICE_ID "filomena-01"
#endif
#ifndef TS_DEVICE_TOKEN
#define TS_DEVICE_TOKEN ""
#endif

struct CloudEvent {
  char uid[16];
  uint8_t type;        // 0 = session, 1 = vote
  uint8_t kind;        // SessionKind (0 pass, 1 stop, 2 approach, 3 staff)
  int8_t ad;           // -1 = sin pantalla
  int8_t approachAd;
  uint32_t durationMs;
  float minCm;
  bool offered;
  char code[6];
  int8_t value;        // voto +1 / -1
  uint32_t atMs;       // millis() del momento del evento (el servidor calcula la hora)
};

const uint16_t CLOUD_QUEUE_N = 150;
const uint8_t CLOUD_BATCH = 40;
const uint32_t CLOUD_PERIOD_MS = 30000;

static CloudEvent cloudQueue[CLOUD_QUEUE_N];
static uint16_t cloudHead = 0, cloudCount = 0;   // head = el más viejo
static SemaphoreHandle_t cloudMutex = nullptr;
static char cloudBootId[6] = "";
static uint32_t cloudSeq = 0;

// Estado para el panel
volatile int cloudLastCode = 0;          // último HTTP (0 = nunca, <0 = error de red)
volatile uint32_t cloudLastOkMs = 0;
volatile uint32_t cloudSentTotal = 0;
volatile uint32_t cloudDropped = 0;

bool cloudEnabled() {
  return strlen(TS_CLOUD_URL) > 0 && strlen(TS_DEVICE_TOKEN) > 0;
}

uint16_t cloudPending() { return cloudCount; }

static void cloudPush(const CloudEvent& e) {
  if (!cloudEnabled() || !cloudMutex) return;
  xSemaphoreTake(cloudMutex, portMAX_DELAY);
  if (cloudCount == CLOUD_QUEUE_N) {        // llena: se descarta el más viejo
    cloudHead = (cloudHead + 1) % CLOUD_QUEUE_N;
    cloudCount--;
    cloudDropped++;
  }
  cloudQueue[(cloudHead + cloudCount) % CLOUD_QUEUE_N] = e;
  cloudCount++;
  xSemaphoreGive(cloudMutex);
}

void cloudQueueSession(uint8_t kind, int8_t ad, int8_t approachAd, uint32_t startMs, uint32_t durationMs,
                       float minCm, bool offered, const char* code) {
  CloudEvent e = {};
  snprintf(e.uid, sizeof(e.uid), "%s-%lu", cloudBootId, (unsigned long)(++cloudSeq));
  e.type = 0; e.kind = kind; e.ad = ad; e.approachAd = approachAd;
  e.durationMs = durationMs; e.minCm = minCm; e.offered = offered;
  strncpy(e.code, code ? code : "", sizeof(e.code) - 1);
  e.atMs = startMs;
  cloudPush(e);
}

void cloudQueueVote(int8_t ad, int8_t value, uint32_t atMs) {
  CloudEvent e = {};
  snprintf(e.uid, sizeof(e.uid), "%sv%lu", cloudBootId, (unsigned long)(++cloudSeq));
  e.type = 1; e.ad = ad; e.value = value; e.atMs = atMs;
  cloudPush(e);
}

static const char* cloudKind(uint8_t k) {
  switch (k) { case 1: return "stop"; case 2: return "approach"; case 3: return "staff"; default: return "pass"; }
}

static void cloudAd(String& j, int8_t ad) {
  if (ad < 0 || ad > 4) { j += "null"; return; }
  j += '"'; j += (char)('A' + ad); j += '"';
}

// Arma el JSON con los primeros n eventos de la cola (copiados bajo el mutex).
static String cloudBuildBatch(const CloudEvent* ev, uint8_t n, uint32_t now) {
  String j;
  j.reserve(n * 210 + 80);
  j = "{\"device_id\":\"" TS_DEVICE_ID "\",\"events\":[";
  for (uint8_t i = 0; i < n; i++) {
    const CloudEvent& e = ev[i];
    uint32_t age = now - e.atMs;
    if (i) j += ',';
    j += "{\"uid\":\""; j += e.uid; j += "\",";
    if (e.type == 0) {
      j += "\"type\":\"session\",\"kind\":\""; j += cloudKind(e.kind); j += "\",\"ad\":"; cloudAd(j, e.ad);
      j += ",\"approach_ad\":"; cloudAd(j, e.kind == 2 ? e.approachAd : -1);
      j += ",\"duration_ms\":"; j += String(e.durationMs);
      j += ",\"min_cm\":"; j += String(e.minCm, 1);
      j += ",\"offered\":"; j += e.offered ? "true" : "false";
      j += ",\"offer_code\":";
      if (e.code[0]) { j += '"'; j += e.code; j += '"'; } else j += "null";
    } else {
      j += "\"type\":\"vote\",\"ad\":"; cloudAd(j, e.ad);
      j += ",\"value\":"; j += String((int)e.value);
    }
    j += ",\"age_ms\":"; j += String(age); j += '}';
  }
  j += "]}";
  return j;
}

static void cloudTask(void*) {
  static CloudEvent batch[CLOUD_BATCH];
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(CLOUD_PERIOD_MS));
    if (WiFi.status() != WL_CONNECTED) continue;

    uint8_t n = 0;
    xSemaphoreTake(cloudMutex, portMAX_DELAY);
    n = cloudCount < CLOUD_BATCH ? cloudCount : CLOUD_BATCH;
    for (uint8_t i = 0; i < n; i++) batch[i] = cloudQueue[(cloudHead + i) % CLOUD_QUEUE_N];
    xSemaphoreGive(cloudMutex);
    if (n == 0) continue;

    String body = cloudBuildBatch(batch, n, millis());
    String url = String(TS_CLOUD_URL) + "/api/ingest";
    HTTPClient http;
    NetworkClientSecure tls;
    NetworkClient plain;
    bool ok;
    if (url.startsWith("https://")) {
      // LÍMITE CONOCIDO (hackathon): cifrado sin verificar el certificado del servidor.
      // Pendiente: cargar la CA raíz (ISRG Root X1 / GTS) con tls.setCACert().
      tls.setInsecure();
      ok = http.begin(tls, url);
    } else {
      ok = http.begin(plain, url);   // http:// para probar contra la MSI en la red local
    }
    if (!ok) { cloudLastCode = -1; continue; }
    http.setTimeout(8000);
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Authorization", "Bearer " TS_DEVICE_TOKEN);
    int code = http.POST(body);
    http.end();
    cloudLastCode = code;

    if (code == 200 || code == 400) {
      // 200 = guardado. 400 = el servidor rechaza el lote: se descarta para no trabar la cola.
      xSemaphoreTake(cloudMutex, portMAX_DELAY);
      uint8_t drop = n <= cloudCount ? n : cloudCount;  // la cola solo crece por atrás: los primeros n son estos
      cloudHead = (cloudHead + drop) % CLOUD_QUEUE_N;
      cloudCount -= drop;
      xSemaphoreGive(cloudMutex);
      if (code == 200) { cloudSentTotal += n; cloudLastOkMs = millis(); }
      Serial.printf("[NUBE] lote de %u eventos -> HTTP %d (pendientes %u)\n", n, code, cloudCount);
    } else {
      Serial.printf("[NUBE] fallo HTTP %d, reintento en %lus (pendientes %u)\n", code, (unsigned long)(CLOUD_PERIOD_MS / 1000), cloudCount);
    }
  }
}

void cloudBegin() {
  snprintf(cloudBootId, sizeof(cloudBootId), "%04x", (unsigned)(esp_random() & 0xFFFF));
  if (!cloudEnabled()) {
    Serial.println("[NUBE] desactivada (falta TS_CLOUD_URL / TS_DEVICE_TOKEN en secrets.h)");
    return;
  }
  cloudMutex = xSemaphoreCreateMutex();
  xTaskCreate(cloudTask, "cloud", 12288, nullptr, 1, nullptr);
  Serial.printf("[NUBE] activa: %s (dispositivo %s)\n", TS_CLOUD_URL, TS_DEVICE_ID);
}
