# CLAUDE.md · TrendScope Station (Merry Shipmas 2026)

> Contexto para retomar desde **cualquier cuenta o sesión de Claude**. Leé esto entero antes de tocar nada.
> Responder **en español rioplatense** ("vos", "probá"). La UI y los textos de usuario, también.
> **Última actualización:** 2026-12-14.

---

## 0. TL;DR (si leés una sola sección, que sea esta)
- **Qué es:** una pantalla que mide cuánto le interesa a la gente cada publicidad, **sin cámara**, y reacciona. Un ESP32 con sensor de distancia y 2 botones va al pie de una pantalla que rota avisos. Si alguien **se frena**, se mide; si **se acerca**, aparece una **promo con QR a WhatsApp** y un código único.
- **Mercado (cambió el 13 dic):** **shoppings y centros comerciales**, por el tráfico masivo. El shopping vende el espacio y cada local tiene sus avisos y promos. La Filomena (restaurante de Mar del Plata) queda como **primera prueba de campo**.
- **Hackathon:** Merry Shipmas 2026 (NERDCONF). **Envío: sáb 19 dic 23:59 PT.** El link tiene que estar vivo del 21 al 23 dic. Es un **envío separado** de "CMO de bolsillo", que **NO se toca** (carpeta padre `D:\merry_shipmas`).
- **Estado:** el MVP local anda (ESP32 + pantalla + panel). La **pantalla v2** (rediseño comercial) está hecha pero **sin subir a la placa ni al repo**. La app web (`web/`) está hecha pero **sin deploy**. Ver §6.
- **Decidido el 14 dic:** arquitectura **"el ESP32 solo nutre"** (aprobada), web en **Vercel + Supabase** (free) y Main Challenge **Fetch.ai** (falta cambiarlo en el formulario). Ver §5 y `docs/estructura-videos.md`.

---

## 1. Producto
- **Embudo** (siempre como **tasas**, por aviso y franja horaria): pasó → se frenó → valoró (👍/👎) → se acercó → escaneó → canjeó.
- **Zonas del sensor:**
  - lejos: más de ~3 m (no cuenta);
  - media: 1,2-3 m (pasada o frenada, ≥3 s quieto);
  - cerca: menos de 1,2 m durante ≥1 s, que dispara la promo.
- **Honestidad:** decir "se frenó 8 s a 1,6 m", **nunca "miró" ni "atención"**. Sin cámara, sin IPs, sin datos personales. Prueba social **solo con números reales**.
- **Promo:** QR → `wa.me` al comercio con el texto "Quiero mi … Código: XXXX". El cliente escribe primero; nosotros no guardamos su número. Cada promo tiene **condiciones visibles** (`terms`), porque lo pide la Ley 24.240.
- **Nombre:** TrendScope Station. Es el módulo físico de TrendScope ("Understand culture. Anticipate the market."), una idea de Matías.

## 2. Documentos (en `docs/`, leer según lo que vayas a hacer)
| Doc | Para qué |
|---|---|
| `estructura-videos.md` | **La estructura para muchos videos** (el ESP32 solo nutre, reproductor PWA con caché, modelo campaña → piezas, especificación de videos, hosting con sponsors). **Es lo próximo** |
| `auditoria-comercial.md` | Auditoría de MVP a producto comercial: problemas de la pantalla con fuentes, rediseño en 5 estados, lo que espera el comprador, hardware v2 (radar **LD2450**), legal en Argentina, precios. 3 investigaciones web |
| `arquitectura-agentes.md` | Parte B: agentes Fetch.ai (Concierge en ASI:One, Analista con Luxor, Creativo y Jurado con Nebius), contratos de datos, plan por días |
| `nube-setup.md` | Cómo crear Supabase + Vercel y apuntar el ESP32 a la nube |
| `design.md` | Design doc original aprobado (12 dic). **Parte está superada** por los docs de arriba |
| `prueba-hoy.md` | Paso a paso: cableado, subir el firmware, conectar la MSI, pruebas |
| `medidas-hardware.md` | Medidas del HC-SR04 y del pulsador para la carcasa (Blender de Matías) |
| `la-filomena-kit.md`, `imprimibles.html` | Kit de la prueba en La Filomena: mensaje al encargado, prompts de flyers, guion del video, carteles |

## 3. Equipo, hackathon y créditos
- **Usuario** (Fernando, GitHub `santullidev`): hardware, firmware, app web y agentes. **Matías:** stand en Blender, landing, video. El repo es de Matías.
- **Repo:** https://github.com/matiasmns/TrendScope (público, rama `main`). Esta carpeta es su clon local.
- **Formulario de la hackathon (ya creado):**
  - Who is it for: "Shopping malls and the stores inside them."
  - Problem (≤ 80 caracteres): "Malls can't tell which corridor-screen ad makes shoppers stop or buy."
- **Main Challenge: OJO.** En el formulario quedó **Open build**. La parte B estaba pensada para **Fetch.ai** (agentes + ASI:One). Si quieren competir por Fetch, hay que cambiarlo con "Change". **Decidido el 14 dic: Fetch.ai.** El usuario lo cambia en el formulario ("Change").
- **Sponsors y modelos (15 dic, el usuario no tiene presupuesto):**
  - **Nebius: afuera** (Token Factory es prepago y no hay créditos). Se pierde ese Power-Up.
  - **Modelos:** **Shelled** (USD 100 gratis) como principal + **Gemini API gratis** (Google AI Studio) como respaldo. Un solo cliente compatible con OpenAI.
  - **Luxor: se intenta** como único Power-Up. El usuario carga la tarjeta (tiene ~USD 1 de saldo, puede rechazar un cargo de verificación). Usos: `sandbox/analisis.py` del Analista y `ffmpeg` de videos. Si la tarjeta no pasa, el análisis va en TS en Vercel y los videos se convierten con ffmpeg local.
- **Puntaje:**
  - 40% progreso entre versiones (con changelog);
  - 20% que funcione;
  - 20% usuarios reales externos (el negocio de Matías no cuenta);
  - 20% memorable.
  
  **Puerta 2/2/1:** dar 2 notas de feedback, recibir 2, publicar 1 versión que cambie algo según el feedback.
- **Créditos reales** (revisados en los canales de Alook el 13 dic; también en la memoria `hackathon-credits`):
  - **Nebius:** **nada para participantes** (los créditos son premios). Object Storage y Token Factory se pagan con cuenta propia y tarjeta.
  - **Luxor:** USD 100 **solo cargando una tarjeta**.
  - **Fetch.ai:** 1 mes gratis de ASI:One Pro y de Agentverse Premium, con códigos publicados en #help-fetch. **Cancelar antes de que se renueve.**
  - **Shelled:** USD 100 con un link de canje (sirve para modelos de OpenAI, Gemini, Llama y Claude).
  - **OpenAI:** solo en el check-in presencial de San Francisco.
- **Conexión Merry Shipmas (MCP):** configurada en `D:\merry_shipmas\.mcp.json` (`https://app.merryshipmas.com/api/mcp`). **Falta autorizarla:** el usuario tiene que abrir `/mcp` e iniciar sesión. Con eso se pueden leer los briefs oficiales. Hay una skill `merry-shipmas` para el flujo de la hackathon.

## 4. Lo que existe hoy (código)
### Firmware (`firmware/trendscope_station/`)
> **Regla (15 dic, pedido del usuario): no se toca el firmware que anda.**
> - `firmware/trendscope_station/` = **v1 congelada**, idéntica al tag `esp32-v1-funciona` (commit `344b212`). No editar.
> - `firmware/trendscope_station_v2/` = pantalla v2 + `cloud.h` (lo que se describe abajo). Sketch `trendscope_station_v2.ino`.
> - El firmware "solo nutre" (videos) va en **otra carpeta nueva**: `firmware/trendscope_nutre/`.
> - El simulador usa la v2 por defecto (`FW=v1` para la v1).

- `trendscope_station.ino` (lógica) + `pages.h` (HTML del panel y de la pantalla; van aparte porque el preprocesador de Arduino rompe los raw strings) + `cloud.h` (envío a la nube) + `secrets.h` (**no se sube**; plantilla en `secrets.example.h`).
- **Placa del usuario: ESP32-C6** (QFN40, 4 MB, USB-Serial/JTAG, suele aparecer en COM3).
  - **FQBN:** `esp32:esp32:esp32c6:CDCOnBoot=cdc,PartitionScheme=no_ota`.
  - **Partition Scheme "No OTA (2MB APP/2MB SPIFFS)" es obligatorio**: con el cliente HTTPS, el programa mide ~1,33 MB y no entra en el esquema por defecto.
- **Compilar y subir:** `arduino-cli` del Arduino IDE (`%LOCALAPPDATA%\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe`) con `compile --fqbn … --build-path <scratch>` y después `upload -p COM3 --fqbn … --input-dir <scratch>`. Leer la salida serie con PowerShell `System.IO.Ports.SerialPort` (115200, DtrEnable).
- **Pines del C6:** HC-SR04 TRIG **2**, ECHO **3** (con **divisor 1 kΩ/2 kΩ**, el Echo da 5 V); VCC a **5 V**. Botones 👍 **GPIO 10** y 👎 **GPIO 11**, a GND con pull-up interno.
- **Qué hace hoy el ESP32** (todavía es el "cerebro"):
  - arma su red `TrendScope-Station` (192.168.4.1) y se conecta además al **hotspot** guardado desde el panel (AP+STA, reintenta cada 20 s);
  - **sirve la pantalla** (`/pantalla`) y el **panel** (`/`);
  - decide la promo y genera el QR (`esp_qrcode`, viene en el core).
- **Sensor:**
  - mediana de 7;
  - "sin eco" cuenta como lejos;
  - presencia mínima de 400 ms;
  - calibración de 5 s con referencia y ruido (si da menos de 60 cm, la rechaza porque algo tapa el sensor);
  - umbrales ajustables desde el panel (NVS).
- **Contenido:** 5 publicidades **A-E** de La Filomena en el array `VARIANTS`, cada una con:
  - `headline`, `sub` y colores;
  - la promo: `offerTitle`, `offerText` y `offerShort` (el texto de WhatsApp);
  - **`teaser`** (el gancho) y **`terms`** (las condiciones).
  
  Fotos por URL: `DEFAULT_IMAGE_URLS` apunta a `media/` del repo en raw.githubusercontent (B rabas-volcan, C, D, E; A sin foto). **Todas las promos son propuestas a confirmar con el comercio.**
- **Pantalla v2** (en `pages.h`, según la auditoría; probada en el simulador, **sin subir a la placa**):
  - gancho amarillo "🎁 Acercate y llevate …";
  - medidor de cercanía ("Estás a 2,4 m · la promo aparece a 1,2 m");
  - promo con la foto desenfocada, 3 pasos, código, condiciones y QR de ~18 cm (`/pantalla?pulgadas=43`);
  - franja con ✓/✕ donde están los botones físicos;
  - fundidos y zoom lento;
  - arranque sin clic;
  - la promo se mantiene mientras haya alguien (tope de 60 s) y queda 5 s más cuando se va;
  - avisos de 15 s.
- **Panel** rediseñado por una auditoría UX/UI: estado arriba, "Va ganando", una tarjeta por aviso y configuración plegable.

### Nube (`web/`, Next.js 16 + Supabase; **DESPLEGADA el 15 dic**)
> - **Link vivo:** https://trendscope-seven-gamma.vercel.app (`/demo` para los jueces). Supabase del usuario en Oregon (`rybcdtorsqmkppfayngi`), Vercel en `pdx1`.
> - **Vercel despliega desde `santullidev/trendscope`** (copia privada del usuario), no desde el repo de Matías. `origin` empuja a los dos repos: un `git push origin main` actualiza GitHub de Matías y redespliega.
> - Probado en producción: token malo → 401, evento válido → guardado, reenvío → duplicado descartado.

- `POST /api/ingest`: lotes del ESP32 con token Bearer (en el servidor solo vive el hash), validación con zod, idempotente por `(device_id, uid)`.
- `GET /api/insights`: embudo y ganador (con 10 pasadas o más).
- `GET /api/devices/{id}/playlist`: hoy devuelve la playlist de fábrica.
- `/demo`: público, para los jueces.
- Sin Supabase guarda en `web/.data/events.json`.
- **20 tests** (vitest), typecheck y build OK. Probado en local: válido → guarda; token malo → 401; reenvío → descarta duplicados; mal formado → 400.
- Esquema en `web/supabase/schema.sql`. Token: `npm run token -- filomena-01` (el token va en `secrets.h`; el hash va en `DEVICE_TOKENS`).
- **Límite conocido:** el ESP32 usa HTTPS con `setInsecure()` (cifra pero no verifica el certificado). Pendiente: cargar la CA raíz.

### Herramientas
- `tools/mock_esp32.py`: simulador que sirve las páginas reales de `pages.h` con una API falsa.
  - Uso: `PORT=8037 python -I tools/mock_esp32.py`, después `http://localhost:8037/pantalla`.
  - `/mock/near?cm=200` simula a alguien; `/mock/approach`, la promo; `/mock/vote?v=1`, un voto.

## 5. Decisiones vigentes (no re-litigar sin motivo nuevo)
1. Envío separado de CMO de bolsillo, que queda pausado e intacto.
2. **Mercado: shoppings** (13 dic). La Filomena es la prueba de campo.
3. Lead = **cupón + WhatsApp iniciado por el cliente**. No guardamos números.
4. **Sin cámara.** Sensor actual: HC-SR04. Recomendado para v2: **radar HLK-LD2450** (sigue hasta 3 personas con posición y velocidad; ~USD 9).
5. **Ninguna promo sale al aire sin aprobación del comercio.** Los agentes solo proponen borradores.
6. **Ningún LLM en el camino rápido:** la reacción a la persona es por reglas.
7. **Videos (13 dic, pedido del usuario):** el contenido van a ser **muchos videos animados**. Eso obliga a pasar a **"el ESP32 solo nutre"**: el ESP32 mide y manda eventos; la nube decide; la pantalla es una **PWA en https** que guarda los videos en caché (necesita https para Service Worker); la reacción viaja ESP32 → nube → Realtime → pantalla (~0,5-1 s).
   - **Estado: APROBADO por el usuario el 14 dic. Implementar.**
   - **Especificación de videos:** MP4 H.264, sin audio, 1920×1080, 8-15 s en loop, 6-8 Mbps, zonas libres para las capas, sin precios ni promos dentro del video.
8. **Hosting con sponsors** (`estructura-videos.md` §7b):
   - **videos:** Nebius Object Storage, **pero Nebius no da créditos** → usar **Supabase Storage** (gratis) salvo que acepten pagar centavos con tarjeta;
   - **procesar videos** (ffmpeg): Luxor Sandbox (USD 100 con tarjeta);
   - **agentes:** Fetch.ai;
   - **modelos:** Nebius Token Factory (pago propio) o los créditos de Shelled;
   - **web 24/7 + tiempo real:** Vercel + Supabase (recomendado).
   
   **Decidido el 14 dic: la web 24/7 va en Vercel + Supabase (planes gratis).** Nebius no da créditos a participantes, así que la VM se descarta.

## 6. ESTADO ACTUAL (retomar acá)
**Subido a GitHub (último commit `344b212`):** firmware hasta las fotos de fábrica, panel rediseñado, `media/` (c, d, e, rabas-volcan) y `docs/arquitectura-agentes.md`.

**Hecho en local, SIN commitear** (`git status` en esta carpeta):
- pantalla v2 (`pages.h`) + `teaser`/`terms` y la distancia en vivo en el `.ino`;
- `cloud.h` (envío a la nube) + Partition Scheme no_ota;
- toda la app `web/`;
- docs nuevos: `auditoria-comercial.md`, `estructura-videos.md`, `nube-setup.md`, `medidas-hardware.md`;
- simulador actualizado.

**Pendiente, en orden sugerido:**
1. ~~Decisiones del usuario~~ (resueltas el 14 dic: "solo nutre" sí, Vercel + Supabase, Fetch.ai). Falta que el usuario cambie el Main Challenge a Fetch.ai en el formulario.
2. **Commit + push** de todo lo local (revisar antes que no vaya `secrets.h`, `.env.local` ni `.data/`).
3. **Subir el firmware a la placa** cuando esté enchufada (no aparecía en ningún COM; FQBN con no_ota). Hoy `secrets.h` apunta `TS_CLOUD_URL` a la MSI (`http://192.168.108.53:3000`) para probar local.
4. **Prueba de punta a punta:** ESP32 → `/api/ingest` (local) → `/demo`.
5. **El usuario crea las cuentas** de Supabase y Vercel (`docs/nube-setup.md`). Claude no crea cuentas.
6. Implementar la estructura de videos (`estructura-videos.md` §8):
   1. la pantalla pasa a `web/app/pantalla/` con caché de videos;
   2. el ESP32 manda eventos en vivo;
   3. ofertas y códigos en el servidor;
   4. panel de contenido.
7. Parte B: agentes (ver `arquitectura-agentes.md`, ajustado a shoppings: `ads`/`offers` con `store_id` y aprobación por local).
8. Hackathon: leer los briefs (MCP), puerta 2/2/1, versiones con changelog, usuarios reales (permiso de un shopping de Mar del Plata, o La Filomena como prueba de campo), video.

**Hardware pendiente:**
- Los agujeros del sensor en la carcasa tienen que ser de **Ø 17-18 mm, con los cilindros al ras** (si quedan hundidos dan ecos falsos a ~20 cm).
- El pulsador de 11 mm es chico: usar una tecla grande o botones arcade de 30 mm.
- Detalle en `docs/medidas-hardware.md`.

## 7. Datos útiles del entorno
- **Hotspot de prueba:** el del celular del usuario (2,4 GHz; el nombre está en el panel, no se sube al repo). La clave es del usuario: **no escribirla ni pedirla**; el usuario la carga en el panel. El ESP32 tomó `192.168.108.225` y la MSI `192.168.108.53` (pueden cambiar). Si la MSI se va sola a "Nodo UCIP" (5 GHz) no ve al ESP32: pasarla al hotspot.
- **PIN del panel y clave de la red del ESP32:** en `secrets.h` (local). **Claude no ingresa el PIN en el panel** (es una credencial): las acciones con PIN las hace el usuario, o se resuelven en el firmware (por ejemplo, las URLs de fotos de fábrica).
- **Chrome congela las pestañas de fondo:** la pantalla tiene que estar en una ventana visible (y las capturas del navegador integrado salen "a medio fundido" si el panel está oculto).

## 8. Convenciones
- Windows + Git Bash. Al hacer `cd` aparece un warning de `fnm` en stderr: ignorarlo y usar rutas absolutas o `git -C`. `jq` no está instalado: usar `python -I` (con `PYTHONIOENCODING=utf-8` si hay emojis). Node está en `C:\Program Files\nodejs`; npm anda desde PowerShell.
- El usuario usa gstack (`/office-hours`, `/plan-eng-review`). Las preguntas van por AskUserQuestion, con recomendación.
- Commits con la línea `Co-Authored-By` de Claude. **Nunca subir** `secrets.h`, `.env.local`, `web/.data/` ni CSVs (`.gitignore` ya los cubre; verificar con `git check-ignore`).
- Repo público: antes de cada push, revisar que no haya claves en el diff.
- No guardar datos personales. WhatsApp solo iniciado por el cliente. Ofertas aprobadas por el comercio (Ley 24.240). Datos anónimos y agregados (Ley 25.326).
- Las páginas compartidas de ChatGPT se cargan con JS: leerlas con el navegador integrado, no con WebFetch.
