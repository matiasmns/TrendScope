# Poner la nube en marcha (Supabase + Vercel)

La app web vive en `web/`. Recibe los datos del ESP32 (`POST /api/ingest`), calcula el embudo (`/api/insights`) y muestra el **`/demo` público** para los jueces.

Hay dos formas de usarla:
- **Local (ya anda):** sin Supabase, guarda en `web/.data/events.json`. Sirve para probar con el ESP32 apuntando a la MSI.
- **Nube (para los jueces):** Supabase guarda los datos y Vercel publica el link.

## 1. Supabase (5 min) · lo hacés vos
1. Entrá a supabase.com → **New project** (región **West US (Oregon)**, la que ya elegiste). Anotá la clave de la base en tu gestor de contraseñas.
2. **SQL Editor** → pegá el contenido de `web/supabase/schema.sql` → **Run**.
3. **Project Settings → API**: copiá la **Project URL** y la **service_role key**. La service_role es secreta: va solo en Vercel o en `.env.local`, nunca en el repo ni en el ESP32.

## 2. Vercel (5 min) · lo hacés vos
1. vercel.com → **Add New → Project** → importá `matiasmns/TrendScope`.
2. **Root Directory: `web`** (importante: la app no está en la raíz del repo).
3. **Environment Variables**:
   - `SUPABASE_URL` = la Project URL
   - `SUPABASE_SERVICE_ROLE_KEY` = la service_role key
   - `DEVICE_TOKENS` = la línea `filomena-01:<hash>` que está en `web/.env.local` (es el **hash**, no el token)
   - `DEMO_DEVICE` = `filomena-01`
4. **Deploy**. Vas a tener una URL tipo `https://trendscope-xxxx.vercel.app`. La región de Vercel queda fijada en Oregon (`pdx1`, en `web/vercel.json`), al lado de la base.

## 3. Apuntar el ESP32 a la nube
1. En `firmware/trendscope_station_v2/secrets.h` (la v1 de `firmware/trendscope_station/` no manda datos a la nube), cambiá `TS_CLOUD_URL` por la URL de Vercel (sin `/` al final).
2. Subí el firmware (Arduino IDE: **Partition Scheme → "No OTA (2MB APP/2MB SPIFFS)"**, porque con el envío a la nube el programa ya no entra en el esquema por defecto).
3. En el Monitor Serie vas a ver cada 30 s: `[NUBE] lote de N eventos -> HTTP 200`.
4. Abrí `https://<tu-app>.vercel.app/demo`: los datos aparecen ahí (se actualiza solo cada 30 s).

## Cómo funciona el envío (resumen)
- Cada sesión que termina y cada voto entra a una **cola en el ESP32** (hasta 150 eventos).
- Cada 30 s, si hay wifi, una **tarea aparte** manda hasta 40 eventos. Así una conexión lenta no traba el sensor ni la pantalla.
- Si la nube no responde, los eventos quedan en la cola y se reintenta. Si un lote llega dos veces, el servidor descarta los repetidos.
- La hora la pone el servidor: el ESP32 solo dice "pasó hace X ms".
- **Límite conocido:** con HTTPS el ESP32 cifra la conexión, pero todavía **no verifica el certificado** del servidor. Pendiente: cargar la CA raíz.

## Seguridad
- El **token del dispositivo** está solo en `secrets.h` (no se sube). En el servidor solo vive su **hash** (`DEVICE_TOKENS`).
- Para cambiar el token: `cd web && npm run token -- filomena-01`, y actualizás `secrets.h` y `DEVICE_TOKENS`.
- `/demo` y `/api/insights` son **públicos y de solo lectura**: muestran agregados, no códigos de cupón ni datos de personas.
