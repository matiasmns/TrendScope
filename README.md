# TrendScope Station

**Una pantalla que entiende cuánto le interesa a la gente, y reacciona.** Sin cámaras.

Un ESP32 con un sensor ultrasónico y dos botones va al pie de una pantalla que rota 5 publicidades, cada una con su propia promo (experimento A-E). El sistema mide:

| Señal | Cómo | Qué significa |
|---|---|---|
| **Pasó** | alguien a menos de 3 m | alcance |
| **Se frenó** | 3 s o más quieto frente a la pantalla | engagement (caso 1) |
| **Se acercó** | a menos de 1,2 m por 1,5 s | interés → la pantalla muestra una **oferta extra con QR** (caso 2) |
| **👍 / 👎** | botones físicos "Me interesa" / "No estoy interesado" | respuesta explícita |
| **Escaneó** | el QR abre WhatsApp al comercio con un código único | lead |

Todo se atribuye a la variante que estaba al aire, así que la comparación entre publicidades se hace con datos del mundo físico. Solo se miden distancia y tiempo: no hay cámara ni datos personales.

Proyecto para la hackathon **Merry Shipmas 2026**. Es el módulo físico de TrendScope ("Understand culture. Anticipate the market.").

## Estado: MVP local (v1, 12 dic 2026)
- **Firmware v2 (pantalla nueva + envío a la nube):** [`firmware/trendscope_station_v2/`](firmware/trendscope_station_v2/).
- **Firmware v1 (la que anda en la placa, congelada):** [`firmware/trendscope_station/`](firmware/trendscope_station/), para el ESP32-C6 o el ESP32 clásico con el core 3.x de Arduino. El ESP32 sirve la pantalla y el panel. No necesita nube.
- **Primera prueba real:** La Filomena (bodegón y marisquería, Mar del Plata).
- **Próximo:** nube (Vercel + Supabase), `/demo` público, un agente que genera ofertas y analiza resultados (Fetch.ai / Nebius). Ver [`docs/design.md`](docs/design.md).

## Probarlo
1. Copiá `firmware/trendscope_station/secrets.example.h` como `secrets.h` y poné tu clave y tu PIN.
2. Abrí `trendscope_station.ino` en el Arduino IDE. Placa: **ESP32C6 Dev Module** (USB CDC On Boot: Enabled · **Partition Scheme: No OTA (2MB APP/2MB SPIFFS)**) o **ESP32 Dev Module**. Subir.
3. Conectate a la red **TrendScope-Station** y abrí `http://192.168.4.1/pantalla` (pantalla) y `http://192.168.4.1/` (panel).

El paso a paso completo, con el cableado, está en [`docs/prueba-hoy.md`](docs/prueba-hoy.md).

**Sin hardware:** `python tools/mock_esp32.py` → `http://localhost:8032/pantalla`.

## Cableado (ESP32-C6)
| Componente | Pin |
|---|---|
| HC-SR04 VCC / GND | 5V / GND |
| HC-SR04 TRIG | GPIO 2 |
| HC-SR04 ECHO | GPIO 3, **con divisor 1 kΩ / 2 kΩ** (el ECHO da 5 V) |
| 👍 Me interesa | GPIO 10 → GND |
| 👎 No estoy interesado | GPIO 11 → GND |

## Nube (parte B)
- [`web/`](web/): Next.js + Supabase. `POST /api/ingest` (lo que manda el ESP32), `/api/insights` y **`/demo` público**. Cómo ponerla en marcha: [`docs/nube-setup.md`](docs/nube-setup.md).
- Arquitectura de agentes: [`docs/arquitectura-agentes.md`](docs/arquitectura-agentes.md).

## Docs
- [`docs/design.md`](docs/design.md): design doc (arquitectura completa, incluida la versión en la nube).
- [`docs/prueba-hoy.md`](docs/prueba-hoy.md): guía de instalación y prueba.
- [`docs/la-filomena-kit.md`](docs/la-filomena-kit.md): kit de la prueba real (oferta, prompts de los flyers, guion de la demo).
- [`docs/imprimibles.html`](docs/imprimibles.html): carteles y etiquetas para imprimir.
