# CLAUDE.md · TrendScope Station (Merry Shipmas 2026)

> Contexto para retomar rápido desde cualquier cuenta o sesión de Claude.
> Responder **en español rioplatense** ("vos", "probá"). La UI y los textos de usuario, también.
> Última actualización: 2026-12-12, a mitad de `/plan-eng-review`.

## 1. Qué es
**TrendScope Station**: una pantalla que reacciona. Es un **envío separado** en la hackathon Merry Shipmas 2026 (NERDCONF, online) y es independiente de "CMO de bolsillo", que vive en la carpeta padre `D:\merry_shipmas` y **NO se toca**: ni su código, ni su CLAUDE.md, ni su sesión.

Un ESP32 con un sensor ultrasónico HC-SR04 y 2 botones va al pie de una pantalla (TV, tablet o tótem) que rota 3 variantes de una campaña (experimento A/B/C):
- **Caso 1 (engagement):** la persona pasa a media distancia y se frena. Se registran distancia y permanencia para la variante al aire.
- **Caso 2 (interés → lead):** la persona se acerca a menos de 120 cm. La pantalla cambia en menos de 1 s a una **oferta extra** del mismo anuncio, con un QR que da un **cupón único** (y un WhatsApp opcional con consentimiento). El canje en caja es la conversión.
- **Botones 👍/👎:** respuesta explícita. La permanencia es solo un indicador indirecto de interés.
- **Embudo:** pasó → se frenó → valoró → se acercó → escaneó → canjeó. Siempre como **tasas**, por franja horaria.
- **Sin cámara, sin IPs.** Nunca decir "atención" ni "miró": decir "se frenó 8 s a 1,6 m".
- **Origen del nombre:** la conversación de Mati con ChatGPT sobre TrendScope ("Understand culture. Anticipate the market."; Physical Lab: "AI-powered real-world market research").

## 2. Documentos (leer primero)
- **Design doc APROBADO:** `docs/design.md` (copia de `~/.gstack/projects/merry_shipmas/zaphe-master-design-20261212-132649.md`). Es la fuente de verdad: zonas, modelo de datos, `claim_offer`, cupones, latencia, acceso y privacidad. Al final tiene los "Reviewer Concerns" (15 menores pendientes).
- Si este archivo y el design doc se contradicen, **mandan las decisiones de la sección 5** de este archivo, porque son posteriores.

## 3. Equipo y plazos
- **Usuario:** hardware (ESP32 + HC-SR04 + botones), firmware y app web.
- **Matías:** stand en **Blender** + **landing de marketing** (conexiones y dashboards públicos).
- **Hoy, 12 dic:** MVP (enfoque A) probado **en un restaurante real**. El restaurante define y honra la oferta.
- **13-18 dic:** enfoque B (agente).
- **Envío:** sáb 19 dic 23:59 PT. El link público tiene que seguir vivo del 21 al 23 dic. El 40% del puntaje es progreso entre versiones con changelog.
- **Sponsors posibles:** Fetch.ai (agente en ASI:One), Nebius (LLM abiertos), Luxor (sandbox). Falta confirmar el Main Challenge de este envío con el brief.

## 4. Arquitectura (MVP A)
```
ESP32 (HC-SR04 + 2 botones)
  ├─ POST inmediato {session_uid, type:"approach"|"vote"} ─▶ /api/ingest (token Bearer)
  │      approach: claim_offer() atómico en Postgres ─▶ broadcast Realtime ─▶ pantalla
  └─ POST por lote cada 30 s {session_uid, age_ms, duration_ms, min_cm, kind} ─▶ /api/ingest ─▶ sessions
Pantalla /pantalla#{screen_token}: rota variantes 10 s c/u (orden aleatorio por ciclo),
  POST /api/airtime en cada cambio + heartbeat cada 15 s, escucha su canal Realtime,
  en approach muestra la oferta + QR /c/{code} por 20 s
Celular: /c/{code} → reclama el cupón (1 uso, el QR vence en 2 min)
Dueño: /panel#{owner_token} (embudo), /canje · Jueces: /demo público de solo lectura
```
- **Stack:** Next.js (App Router, TypeScript) en Vercel Hobby con `"regions": ["gru1"]` + Supabase en `sa-east-1` (Postgres + Realtime). Firmware con Arduino framework y PlatformIO, en C++.
- **Una sola fuente de tiempo:** el servidor (`started_at = received_at - age_ms`). El ESP32 no usa NTP.
- **Cooldown** de 60 s, solo en el servidor (`devices.last_offer_at`).
- **`claim_offer`** devuelve un motivo: `auth_failed` (401, no escribe nada), `paused`, `no_offer`, `cooldown` u `ok`.
- **Hardware:**
  - El HC-SR04 se **alimenta con 5 V (pin VIN/5V del ESP32)**.
  - El **pin Echo va con divisor de tensión** (1 kΩ en serie + 2 kΩ a GND) para bajar a 3,3 V.
  - Botones con `INPUT_PULLUP` y antirrebote de 50 ms.
  - Cargador USB de 2 A. Hotspot del celular de respaldo.
- **Zonas iniciales:** media 120-300 cm, cerca menos de 120 cm (≥1,5 s → `approach`), frenada ≥3 s. Una persona se detecta si la lectura es menor que la base menos 30 cm (calibración de fondo). Sesión de más de 5 min = `staff`.

## 5. Decisiones tomadas (no re-litigar)
1. Envío separado de CMO de bolsillo. CMO queda pausado e intacto.
2. Nombre: TrendScope Station.
3. Prueba real hoy en un restaurante.
4. HC-SR04 hoy; se mejora después (LD2410 o ToF).
5. Lead = **cupón siempre + WhatsApp opcional** (en v1 solo se guarda; no se envían mensajes).
6. Enfoque **A hoy** (reglas + pantalla + cupón) y **B del 13 al 18 dic** (el agente genera ofertas en `draft`, el dueño las aprueba, análisis nocturno, ChatAgent en ASI:One).
7. **(Eng review D1, 12 dic) Canal privado de Realtime POSTERGADO al 13 dic.** Hoy, canal **público** con topic secreto de 128 bits que viaja en el fragmento de la URL de la pantalla (`/pantalla#{screen_token}`). No hay `/api/screen/session` ni RLS en `realtime.messages` hoy. Los cupones siguen validados por el servidor.

## 5b. CAMBIO DE PLAN (12 dic, tarde): MVP LOCAL PRIMERO (decisión del usuario)
- Hoy **no hay nube**. El ESP32 arma su propia red Wi-Fi **"TrendScope-Station"** (clave en `firmware/trendscope_station/secrets.h`, que no se sube) y sirve:
  - `http://192.168.4.1/pantalla`: la pantalla, que es la **MSI del usuario** en F11 conectada a esa red;
  - `http://192.168.4.1/`: el panel (PIN en `secrets.h`), con tabla A/B/C, sesiones, CSV y la subida de flyers.
- **Firmware:** `firmware/trendscope_station/trendscope_station.ino` + `pages.h` (los HTML van en `pages.h` porque el preprocesador de Arduino rompía los raw strings dentro del `.ino`). Basado en el firmware "Vidriera" de la otra sesión, con sus 4 arreglos críticos.
- **Placa real del usuario: ESP32-C6** (QFN40, 4 MB, USB-Serial/JTAG en COM3). FQBN `esp32:esp32:esp32c6:CDCOnBoot=cdc`.
- **Pines C6:** TRIG 2, ECHO 3 (con divisor), 👍 GPIO 10, 👎 GPIO 11 (a GND, pull-up interno). Con un ESP32 clásico: 5/18/32/33 (lo elige `#if CONFIG_IDF_TARGET_ESP32C6`). El HC-SR04 va a 5 V.
- **QR:** lo genera el ESP32 con `esp_qrcode`, que viene en el core 3.3.11, así que no se instalan librerías. Abre WhatsApp al restaurante con "Quiero mi … Código: XXXX".
- **5 publicidades A-E, cada una con su promo** (A postre / B pinta / C 10% off picada / D limonada con rabas / E fainá con pizza negra). Cada una dura 20 s y no rota mientras hay alguien enfrente (tope de 60 s). Con alguien entre 1,2 y 3 m aparece el cartel "¡Acercate!". Hay 15 s de espera entre ofertas. El ESP32 reintenta el hotspot cada 20 s.
- **Modal de la promo (12 dic):** la pantalla consulta de a una (antes se amontonaban las consultas y la promo llegaba tarde y duraba milisegundos). Abre al instante con el código que viene en `/api/screen`, el QR llega después y dura 20 s desde que se ve. La regla de cerca es 1 s.
- **Fotos por fuera del ESP32:** cada publicidad tiene una URL de foto en el panel (`/api/image-url`, se guarda en NVS) y tiene prioridad sobre el archivo en LittleFS.
- **Flyers:** JPG 16:9 de hasta 270 KB por variante (entran 5), que se suben desde el panel a LittleFS. Sin flyer, se muestra la diapositiva de texto.
- **Hora:** la pantalla le manda la hora de la MSI al ESP32 (en modo AP no hay NTP).
- **Restaurante de prueba: La Filomena** (bodegón y marisquería, España 2235, Mar del Plata, WhatsApp 5492235584421, IG @lafilomenaresto). Cada variante tiene su plato y su promo (12 dic, pedido del usuario): A Langostinos al Fernet → postre de regalo; B Combo Dúo Marino → pinta Heller de regalo; C Picada Josefa → 10% off. **Las 3 promos son propuestas que hay que confirmar con el encargado.**
- **Sensor (12 dic, tarde):** si la calibración da una referencia de menos de 60 cm, se rechaza (algo tapa el sensor) y el panel avisa. Además, "sin eco" entra al filtro como lejos: sin esto, los ecos sueltos de las paredes contaban personas fantasma. La pantalla tiene que estar en una ventana visible, porque Chrome congela las pestañas de fondo y el ESP32 la da por apagada.
- **Compilación:** `arduino-cli` del Arduino IDE (`%LOCALAPPDATA%\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe`), FQBN `esp32:esp32:esp32`. Ya compiló una vez (~1 MB).
- **Guía paso a paso:** `docs/prueba-hoy.md`.
- **Anti-ruido (12 dic, tarde):**
  - mediana de 7 lecturas;
  - la presencia tiene que sostenerse `enterMs` (400 ms) antes de abrir una sesión;
  - la calibración dura 5 s, con lecturas crudas: la referencia es la mediana y el ruido es el desvío absoluto mediano;
  - umbral = referencia − máx(`deltaCm`, 3·ruido + 10).
  
  Los umbrales se ajustan desde el panel ("Ajustes finos", se guardan en NVS) y el panel muestra un gráfico en vivo (`/api/live`).
- **Internet en la MSI:** el panel guarda un hotspot del celular (2,4 GHz). El ESP32 queda en AP+STA: la red propia sigue activa y además se conecta al hotspot; la IP sale en el panel y por serie cada 15 s (también `http://trendscope.local/`). La MSI se conecta al hotspot y conserva internet.
- **La nube** (Vercel + Supabase, `/demo` público, canal privado, cupón validado por el servidor) pasa al 13 dic. Lo medido hoy se exporta en CSV y se carga como datos reales.

## 6. ESTADO ACTUAL (retomar acá)
- **No hay código todavía.** Esta carpeta (`D:\merry_shipmas\trendscope-station`) es la raíz del proyecto nuevo; si se crea un repo git propio, que sea acá o movida fuera de merry_shipmas.
- **`/office-hours`:** COMPLETADO. Design doc aprobado.
- **`/plan-eng-review`:** **EN CURSO, pausado** por cambio de cuenta.
  - **Hecho:** Scope Challenge parte A (15 archivos estimados → se activó la compuerta de complejidad) y D1 respondida (ver decisión 7).
  - **Falta:**
    1. **D2, pregunta de estructura** (Original vs Smaller arrangement). Smaller = 1 ruta `/api/ingest` que despacha por `type`; 1 ruta `/api/screen` para airtime + heartbeat; firmware en `main.cpp` + `zones.h`.
    2. **Sección C de findings** y **secciones 1-4** (arquitectura, calidad, tests, performance).
    3. **Outside Voice:** Codex no está instalado, así que usar un subagente de Claude.
    4. TODOs, test plan, Implementation Tasks y el reporte final `## GSTACK REVIEW REPORT` al final del design doc en `~/.gstack`.
  - **Findings ya detectados, para proponer como decisiones al retomar:**
    - **[P1] Coupon race:** mover la creación del evento y del cupón **dentro de `claim_offer`** (misma transacción, el código se genera con `gen_random_bytes`) en lugar de `after()`. Así `/c/{code}` nunca ve un cupón inexistente y la latencia no sube (sigue siendo 1 RPC).
    - **[P1] TLS del ESP32:** usar el bundle de CAs (`setCACertBundle`) en lugar de `setInsecure()`, y reusar la conexión (keep-alive) para la latencia.
    - **[P1] Alimentación del HC-SR04 a 5 V** (VIN), no a 3,3 V; el divisor va solo en el Echo. Es una corrección sin decisión.
    - **[P2] Regiones:** Vercel `gru1` + Supabase `sa-east-1` para Argentina (Hobby permite 1 región). Verificarlo en el primer deploy.
    - **[P2] Simulador de ESP32** (`scripts/fake-esp32.ts`) para desarrollar y hacer la demo sin hardware, y para un E2E: approach → oferta → cupón.
    - **[P2] Tests:**
      - máquina de zonas en C++ puro con test `native` de PlatformIO (Unity);
      - zod y handlers con vitest;
      - `claim_offer` con un test SQL (los 5 motivos);
      - reclamo atómico del cupón (`UPDATE … WHERE claimed_at IS NULL AND qr_expires_at > now() RETURNING`).
    - **Broadcast REST:** usar `/realtime/v1/api/broadcast` (o `channel.httpSend()` en supabase-js ≥2.76), no `/rest/v1/rpc/broadcast`.
  - **Para retomar:** correr `/plan-eng-review` sobre `~/.gstack/projects/merry_shipmas/zaphe-master-design-20261212-132649.md` (o `docs/design.md`), indicar que D1 ya está respondida y seguir desde D2.

## 7. Recorte mínimo de hoy (orden de trabajo)
1. Hardware: 5 V al sensor, divisor en el Echo, lectura cruda por serial, calibración de fondo y prueba con 3 personas a 3, 2 y 1 m (anotar las lecturas: son los umbrales reales).
2. Firmware: zonas + botones + `session_uid = {boot_id}-{seq}` + POST inmediato de `approach`/`vote` + lotes con `age_ms` y buffer de 30 min.
3. Repo web: Next.js + Supabase. Tablas del design doc + `claim_offer` + `/api/ingest` + `/api/airtime`.
4. `/pantalla#{token}`: rotación + canal (público con topic secreto, decisión 7) + oferta con QR. Spike de latencia: 20 acercamientos, medir p50/p90.
5. `/c/{code}`: reclamo del cupón. Deploy + `/demo` (ofertas del demo sembradas como `approved`) + video corto.
6. Si sobra tiempo: `/panel` con el embudo.
- **13 dic:** `/canje`, WhatsApp con borrado y retención de 90 días, pausa y horario, **canal privado de Realtime**.

## 8. Convenciones
- Windows + Git Bash. Al hacer `cd` aparece un warning de `fnm` en stderr: ignorarlo y usar rutas absolutas. `jq` no está instalado: usar `python -I` para parsear JSON.
- El usuario usa gstack (`/office-hours`, `/plan-eng-review`, etc.). Las preguntas van por AskUserQuestion, con recomendación.
- No guardar datos personales de los clientes. WhatsApp solo con consentimiento explícito y borrable (Ley 25.326). Las ofertas las aprueba el dueño (Ley 24.240).
- Cada versión publicada lleva un changelog vinculado al feedback recibido.
- Las páginas compartidas de ChatGPT se cargan con JS: leerlas con el navegador integrado, no con WebFetch.
