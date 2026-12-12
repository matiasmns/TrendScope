# TrendScope Station · Parte B: arquitectura de agentes

> Borrador del 12 dic 2026 para arrancar el 13. Parte de lo que **ya funciona** (MVP A: ESP32 local, panel, 5 publicidades con promo) y lo conecta a la nube y a los agentes **sin romper el modo local**.
> Sponsors: **Fetch.ai** (agentes + ASI:One, Main), **Nebius** (modelos abiertos), **Luxor** (sandbox para el análisis).

## 1. La idea en una frase
La estación **mide** lo que pasa en el local, los agentes **interpretan y proponen**, el dueño **aprueba** y la estación **prueba lo nuevo**. Es un ciclo completo de "probar la campaña en la calle", con un jurado de IA que **predice antes** y la calle que **confirma después**.

```
   MEDIR                 ENTENDER                PROPONER              DECIDIR            PROBAR
ESP32 + sensor  ──▶  Agente Analista   ──▶  Agente Creativo  ──▶  Dueño (aprueba) ──▶  ESP32 baja la
(pasó/frenó/        (tasas por aviso,      (promos y textos      en panel o en       nueva playlist
 acercó/votó)        franja, ganador)       nuevos, Nebius)       ASI:One             y la pone al aire
        ▲                                                                                   │
        └───────────────────────────── nuevos datos ◀───────────────────────────────────────┘
                    Agente Jurado: predice el ranking ANTES de medir y se compara con la calle
```

## 2. Vista general (capas)
```
┌──────────────────────── LOCAL (restaurante) ────────────────────────┐
│ ESP32-C6 + HC-SR04 + botones                                         │
│  • sigue funcionando sin internet (pantalla, promos, panel local)    │
│  • NUEVO: cola de eventos → POST /api/ingest cada 30 s (si hay red)  │
│  • NUEVO: GET /api/devices/{id}/playlist cada 5 min (anuncios y      │
│           promos aprobadas, URLs de fotos)                           │
│ MSI (pantalla) ← http://ESP32/pantalla                               │
└───────────────┬─────────────────────────────────────────▲───────────┘
                │ HTTPS (token del dispositivo)            │ playlist aprobada
┌───────────────▼─────────────── NUBE ────────────────────┴───────────┐
│ API Next.js (Vercel)          Postgres (Supabase)                    │
│  /api/ingest   /api/devices/{id}/playlist   /api/insights            │
│  /api/offers (draft→approved)  /demo (público, solo lectura)         │
│                                                                      │
│ Agentes Fetch.ai (uAgents, Python) ── hablan entre sí y con la API   │
│  ① Concierge ChatAgent (ASI:One)  ← dueño y jueces                   │
│  ② Analista  ── corre análisis en Luxor Sandbox                      │
│  ③ Creativo  ── genera con Nebius (modelos abiertos)                 │
│  ④ Jurado    ── predice el ranking con Nebius (varios modelos)       │
│  ⑤ Tendencias (opcional) ── Google Trends AR / YouTube AR            │
└──────────────────────────────────────────────────────────────────────┘
```

**Principio clave (del design doc):** ningún LLM está en el camino rápido. La reacción a la persona (cartel "¡Acercate!", promo, QR) sigue en el ESP32, en menos de 1 s. Los agentes trabajan **antes** (proponen promos, predicen) y **después** (analizan).

## 3. Capa local: qué cambia en el ESP32
| Hoy (A) | Parte B |
|---|---|
| Sesiones en RAM (200), totales en NVS, CSV manual | Además, **cola de eventos** que se manda a la nube por lotes cada 30 s, con reintento. Si no hay red, se acumulan; nada se pierde mientras quepa |
| 5 publicidades compiladas en el firmware | **Playlist remota**: el ESP32 baja las publicidades y promos **aprobadas** y las guarda en NVS. Si no hay red, usa la última que guardó; si nunca bajó ninguna, usa las de fábrica |
| Hora que manda la MSI | Igual, más la hora del servidor en cada respuesta de `/api/ingest` |

**Evento que manda el ESP32** (un lote = lista de estos):
```json
{ "device_id": "filomena-01", "session_uid": "a3f9-0042", "type": "session",
  "kind": "stop", "started_age_ms": 8400, "duration_ms": 5200, "min_cm": 96,
  "ad": "C", "offer_code": null, "vote": 1 }
```
`type` puede ser `session`, `approach`, `offer`, `vote` o `airtime`. El servidor calcula la hora con `received_at - started_age_ms`, como ya define el design doc.

**Playlist que baja el ESP32:**
```json
{ "version": 7, "ads": [
  { "key": "A", "headline": "Langostinos al Fernet", "sub": "...", "image": "https://.../a.jpg",
    "offer": { "title": "Postre de la casa, de regalo", "text": "...", "short": "postre de regalo..." } }
] }
```

## 4. Capa nube: API y datos
- **Stack:** Next.js en Vercel (región `gru1`) + Supabase (`sa-east-1`). Es el mismo stack del design doc.
- **Tablas nuevas o confirmadas:** `devices`, `ads` (con `version` de la playlist), `offers` (`draft | approved | retired`, `source owner|agent`), `events` (crudo), `sessions`, `votes`, `predictions` (del Jurado), `insights` (del Analista), `agent_runs` (auditoría: qué agente, qué input, qué salió, costo).
- **Endpoints:**
  - `POST /api/ingest`: token Bearer del dispositivo, validación con zod e idempotencia por `(device_id, session_uid, type)`.
  - `GET /api/devices/{id}/playlist`: solo lo **aprobado**.
  - `GET /api/insights?device=...`: lo que lee el Concierge.
  - `POST /api/offers` (los agentes crean `draft`) y `POST /api/offers/{id}/approve` (solo el dueño).
  - `/demo`: dashboard público de solo lectura para los jueces, con datos reales.

## 5. Los agentes (Fetch.ai uAgents)
Cada agente es un uAgent con una sola responsabilidad. Se hablan con mensajes tipados (modelos de uAgents) y **solo el Concierge** habla con personas.

| # | Agente | Disparador | Entrada | Hace | Salida | Sponsor |
|---|---|---|---|---|---|---|
| ① | **Concierge** (ChatAgent, Chat Protocol, `publish_manifest=True`) | Mensaje del dueño o de un juez en **ASI:One** | Pregunta en lenguaje natural | Entiende la intención y deriva al agente que corresponde. Responde en criollo con números y fuente ("según 52 pasadas") | Respuesta + links a `/demo` | Fetch.ai |
| ② | **Analista** | Cada noche, o a pedido del Concierge | Eventos del día (SQL) | Calcula tasas por aviso y franja, intervalos de confianza, el ganador y la fatiga. **Corre en Luxor Sandbox** un script versionado (`sandbox/analisis.py`) que devuelve JSON + gráfico | `insights` (ranking, por qué, con cuántos datos) | Luxor |
| ③ | **Creativo** | Después del Analista, si un aviso rinde poco | Insight + carta del restaurante + promos vigentes | Propone 2-3 promos/textos nuevos para el aviso más flojo, con su prompt de imagen | `offers` en **draft**. Nunca salen al aire sin aprobación | Nebius |
| ④ | **Jurado** | Cuando se carga o cambia un aviso | Las 5 publicidades + contexto (lugar, horario, tendencias) | Varios modelos abiertos (Defensor, Crítico, Personas) predicen el ranking antes de medir | `predictions`. Después: **"el jurado predijo vs. la calle dijo"** | Nebius |
| ⑤ | **Tendencias** *(opcional)* | Cada mañana | Google Trends "Trending now" AR, YouTube AR | Filtra lo relevante para el rubro | Contexto para ③ y ④ | — |

**Conversaciones de ejemplo en ASI:One:**
- *"¿Qué publicidad funcionó mejor hoy en La Filomena?"* → Concierge → Analista → "La C (Gran Picada) hizo acercar al 27% de los que pasaron (14 de 52), 13 puntos arriba del resto. El jurado había apostado por la A."
- *"Proponeme algo para la pizza negra, que no anda"* → Concierge → Creativo → "Tengo 3 ideas: … Aprobalas en el panel." (con link).
- *"Vincular mi local"* → código de un solo uso, generado en el panel. Así el Concierge sabe de qué local es cada dueño, como define el design doc.

**Dónde corren:** los agentes Python corren con **mailbox de Agentverse**, así ASI:One los encuentra aunque no tengan IP pública. Para los días de juicio (21-23 dic) tienen que estar prendidos 24 h: un VPS chico o Render/Fly, **no la MSI**. *(Decisión pendiente, ver §8.)*

## 6. Reglas que no se negocian
1. **LLM fuera del camino rápido:** la pantalla reacciona por reglas en el ESP32.
2. **Ninguna promo sale al aire sin aprobación del dueño** (Ley 24.240). Los agentes solo crean `draft`.
3. **Sin datos personales:** solo distancia, tiempo, votos y códigos de cupón. El WhatsApp lo inicia el cliente y no se guarda en la nube.
4. **Toda salida de LLM se valida con un esquema** (pydantic/zod), con 1 reintento y un error visible. Los números que cita el Concierge salen de SQL, no del LLM.
5. **Honestidad:** "se frenó" o "se acercó", nunca "miró". Con menos de 10 pasadas por aviso, el agente dice "todavía no se puede comparar".
6. **Auditoría:** cada corrida de un agente queda en `agent_runs` con su input, su output y su costo.

## 7. Plan por días (13-18 dic)
| Día | Entregable | Muestra para los jueces |
|---|---|---|
| **13** | API `/api/ingest` + Supabase + el ESP32 manda los lotes. `/demo` con datos reales | Link público vivo (v2) |
| **14** | Analista + script en Luxor Sandbox (ranking, intervalos, gráfico) | Reporte real del día en La Filomena |
| **15** | Concierge en ASI:One (Chat Protocol) que responde con los insights | Chatear con la estación desde ASI:One (v3) |
| **16** | Jurado (Nebius, 3 modelos) + "predijo vs. la calle dijo" | El momento memorable del video |
| **17** | Creativo (Nebius) + aprobación + playlist remota en el ESP32 | El ciclo completo: propone → aprueba → pantalla (v4) |
| **18** | Pulido, video, changelog | — |

Cada día que se publica, sale una versión con changelog (es el 40% del puntaje).

## 8. Decisiones pendientes
1. **Main Challenge de este envío:** ¿Fetch.ai? (CMO de bolsillo también lo eligió.) Hay que confirmarlo con el brief.
2. **Dónde viven los agentes los días de juicio:** VPS / Render / Fly, o agentes alojados en Agentverse.
3. **Cuántos agentes en Fetch:** el multi-agente (①-④ como uAgents separados) luce más en ASI:One pero suma trabajo. La alternativa es un solo agente con herramientas.
4. **Supabase o seguir sin nube** hasta el 14: lo mínimo para `/demo` es la API + la base.
5. **Quién hace qué:** usuario (ESP32, API, agentes) y Matías (landing, `/demo`, video, stand).
