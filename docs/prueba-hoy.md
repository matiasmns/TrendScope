# Prueba de hoy · TrendScope Station (MVP local)

Tiempo total: unos 30 min en casa más 15 min de armado en el restaurante.

## 0. Antes de subir el código (2 min)
Abrí `firmware/trendscope_station/trendscope_station.ino` y completá la sección CONFIGURACIÓN:
- `RESTAURANT_NAME` = nombre del restaurante.
- `RESTAURANT_WHATSAPP` = el número del restaurante (o el tuyo para probar), solo dígitos.
  - Formato Argentina: `549` + característica sin 0 + número sin 15. Ejemplo: `5491123456789`.
- `VARIANTS`: los textos de la oferta real (`offerTitle`, `offerText`, `offerShort`). Si vas a usar flyers, los títulos de las diapositivas pueden quedar como están.
- Copiá `secrets.example.h` como `secrets.h` (misma carpeta) y poné la clave del wifi del ESP32 y el PIN del panel. `secrets.h` no se sube al repo.

## 1. Cableado (10 min) · placa **ESP32-C6**
| HC-SR04 | ESP32-C6 |
|---|---|
| VCC | **5V** (no 3V3) |
| GND | GND |
| TRIG | **GPIO 2** |
| ECHO | **GPIO 3 a través del divisor**: ECHO → 1 kΩ → GPIO 3, y GPIO 3 → 2 kΩ → GND |

| Botón | ESP32-C6 |
|---|---|
| 👍 | una pata a **GPIO 10**, la otra a **GND** |
| 👎 | una pata a **GPIO 11**, la otra a **GND** |

(Con un ESP32 clásico los pines son TRIG 5, ECHO 18, 👍 32 y 👎 33: el código elige solo según la placa.)

No hacen falta resistencias en los botones (se usa el pull-up interno).

## 2. Subir el firmware (5 min; la primera compilación puede tardar 3-10 min)
1. Enchufá el ESP32 a la MSI por USB.
2. En el Arduino IDE: **Archivo → Abrir** → `trendscope-station/firmware/trendscope_station/trendscope_station.ino`.
3. **Herramientas → Placa → esp32 → ESP32C6 Dev Module**, **Herramientas → USB CDC On Boot → Enabled** (si no, el Monitor Serie no muestra nada) y **Herramientas → Partition Scheme → "No OTA (2MB APP/2MB SPIFFS)"** (con el envío a la nube, el programa no entra en el esquema por defecto).
4. **Herramientas → Puerto** → el COM que aparece al enchufar.
5. **Subir** (→). Si se queda en `Connecting.....`, mantené apretado el botón **BOOT** de la placa hasta que empiece a escribir.
6. **Herramientas → Monitor Serie** a **115200**. Tiene que decir:
   `Red propia: TrendScope-Station  Clave: <la de secrets.h>`

## 3. Conectar la MSI (2 min)
1. En el Wi-Fi de Windows, conectate a **TrendScope-Station** (la clave de `secrets.h`). Windows avisa "sin internet": es normal.
2. Abrí Chrome o Edge en **http://192.168.4.1/**: es el **panel**. El PIN es el de `secrets.h`.
3. En otra pestaña o ventana: **http://192.168.4.1/pantalla** → tocá "Tocá para iniciar" y queda en pantalla completa.
4. En Windows: **Configuración → Energía → Pantalla y suspensión → Nunca** (mientras dure la prueba).

## 4. Pruebas en casa (10 min)
| # | Qué hacer | Qué tiene que pasar |
|---|---|---|
| 1 | Panel → **Calibrar pasillo vacío**, sin nadie enfrente | La "Referencia" muestra una distancia, o "sin eco" si no hay nada en 4 m (también está bien) |
| 2 | Pasá caminando frente al sensor a unos 2 m | En "Sesiones recientes" aparece **pasó** |
| 3 | Quedate quieto a unos 2 m durante 4 s y andate | Aparece **se frenó**, con la variante que estaba al aire |
| 4 | Acercate a menos de 1 m y quedate 2 s | La pantalla cambia a la **oferta con QR y código** (en menos de 1 s) |
| 5 | Escaneá el QR con el celular (con datos móviles) | Se abre WhatsApp con "Quiero mi … Código: XXXX" |
| 6 | Apretá 👍 (Me interesa) | La pantalla muestra "¡Gracias por tu respuesta!" y el panel suma 1 en 👍 |
| 7 | Panel → **Probar oferta** | Muestra la oferta sin necesidad de acercarse (sirve para la demo) |
| 8 | Panel → **Descargar CSV** | Baja `trendscope-station.csv` con las sesiones y los totales por variante |

Anotá la distancia que marca el panel cuando una persona está a 3 m, a 2 m y a 1 m. Si no coincide con las zonas (media 1,2-3 m, cerca menos de 1,2 m), ajustá `FAR_CM` y `NEAR_CM`.

## 5. Flyers (opcional, 5 min)
1. Generá 5 imágenes 16:9 (1920×1080) en Nano Banana, una por publicidad A-E (prompts en `la-filomena-kit.md`), con la franja de abajo libre.
2. Exportalas en **JPG, calidad ~70%, de menos de 270 KB** cada una (tienen que entrar las 5 en el ESP32).
3. Panel → **Piezas de la pantalla**. Dos opciones por publicidad:
   - **URL de la foto** (por fuera del ESP32, sin límite de tamaño, necesita internet en la MSI): pegá el link directo a la imagen (`.jpg`/`.png`; no sirven links de Drive o Instagram) → **Usar URL**. Lo más simple: subir las fotos a `media/` del repo y usar `https://raw.githubusercontent.com/matiasmns/TrendScope/main/media/a.jpg`.
   - **Archivo en el ESP32** (funciona sin internet): elegí el JPG de menos de 270 KB. Si hay URL cargada, tiene prioridad.
4. Recargá la pantalla (F5 y "Tocá para iniciar").

## 6. En el restaurante (15 min)
1. Sensor **del lado del salón** (el ultrasonido no atraviesa el vidrio), a la altura del pecho, apuntando al pasillo y **lejos de la caja**, para que no cuente al personal.
2. La MSI al lado, con la pantalla hacia la gente. Los botones al alcance.
3. Cartel A5: **"Sensor de distancia · Sin cámara · Sin datos personales"**.
4. Calibrá con el pasillo vacío.
5. Cerrá con el encargado: qué se regala, con qué condición y quién lo honra en caja cuando alguien muestra el código.
6. Dejalo andando al menos 1 hora. Al final, **Descargar CSV** (las sesiones viven en memoria; los totales sí se guardan).

## 7. Si algo falla
| Síntoma | Causa probable |
|---|---|
| Distancia siempre "--" | Falta el 5 V en VCC, ECHO/TRIG invertidos o el divisor mal armado |
| Cuenta gente que no está | Hay un objeto dentro de los 3 m: calibrá de nuevo con el pasillo vacío |
| La pantalla dice "Pantalla sin conectar" en el panel | La pestaña `/pantalla` está cerrada o la MSI se desconectó de la red |
| El acercamiento no da oferta | Cooldown de 60 s entre ofertas, o la pantalla no está abierta |
| El QR no abre WhatsApp | `RESTAURANT_WHATSAPP` vacío o con un formato incorrecto |
| No sube el código | Mantené BOOT apretado al subir; probá otro cable USB (algunos solo cargan) |
