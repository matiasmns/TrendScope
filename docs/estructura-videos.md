# Estructura para muchos videos: el ESP32 "solo nutre"

> 13 dic 2026. Reemplaza el modelo del MVP (el ESP32 sirve la pantalla) por el que recomienda `auditoria-comercial.md` §3, ahora necesario por los videos.

## 1. Por qué cambia
| Restricción | Dato | Consecuencia |
|---|---|---|
| Peso de los videos | 1080p H.264, 12-15 s, a 6-8 Mbps ≈ **8-15 MB cada uno**. 20 videos ≈ 200 MB | El ESP32 (2 MB de archivos) no puede guardarlos ni servirlos |
| Internet en el local | Hotspot del celular = datos móviles | Los videos se bajan **una vez** y se reproducen desde el disco del reproductor |
| Caché sin conexión del navegador | Service Worker + Cache Storage **solo en https** | La página de la pantalla tiene que venir de la nube (Vercel), no del ESP32 |
| Página https | El navegador bloquea pedidos a `http://192.168.x.x` | La reacción a la persona (te vi / promo) viaja **ESP32 → nube → pantalla** |
| Reproducción automática | Chrome solo reproduce solo **sin sonido** | Los videos van **mudos** (en un restaurante es lo correcto) |

## 2. El nuevo reparto
```
           ESP32 (sensor + botones)  ── "solo nutre" ──┐
   mide zonas/distancia, botones, sesiones              │ HTTPS: eventos en vivo (presencia,
   NO sirve páginas · NO decide promos · NO guarda      │ distancia, acercamiento, votos)
   contenido. Panel local mínimo solo para instalar     │ + lotes de sesiones
                                                        ▼
                                   NUBE (Vercel + Supabase)
   • API: ingesta, playlist, ofertas/códigos, insights
   • Realtime: reenvía "presencia/acercamiento" a la pantalla del local (~0,5-1 s)
   • Storage + CDN: los videos (URLs versionadas, caché de 1 año)
   • Agentes (parte B): analizan, proponen promos, predicen
                                                        │
                                                        ▼ https
   REPRODUCTOR (MSI / TV box con Fully Kiosk) = app "Pantalla" (PWA)
   • Baja la playlist y PRE-DESCARGA todos los videos a su disco (Service Worker)
   • Reproduce desde el disco: sin cortes y sin gastar datos en cada vuelta
   • Sin internet: sigue reproduciendo lo que tiene (las promos se pausan)
   • Avisa a la nube qué video está al aire (proof-of-play y atribución)
```

## 3. Modelo de contenido: campaña → piezas (videos)
"Muchos videos" significa que **cada promo puede tener varias piezas**. Separarlas permite medir qué video funciona dentro de la misma promo.

| Entidad | Campos clave |
|---|---|
| **Campaña** (lo que antes era una "variante") | `key` (A-E), plato, **promo** (`offerTitle`, `teaser`, `terms`, `offerShort`), vigencia, franjas horarias, estado (borrador/aprobada) |
| **Pieza** (un video o una foto) | `id`, `campaign_key`, `type` (video/imagen), `url` (CDN, versionada), `poster` (primer cuadro en JPG), `duration_ms`, `orientation` (16:9 / 9:16), `weight` (cuánto sale), estado |
| **Playlist del local** | `version` + campañas aprobadas + sus piezas, ordenadas y filtradas por franja horaria |

**Atribución:** cada evento lleva `campaign_key` **y** `piece_id`. El ranking responde dos preguntas: qué promo funciona y qué video de esa promo funciona.

## 4. Reglas de reproducción con video
1. **Cada pieza dura lo que dura el video** (mínimo 8 s: si es más corto, se repite).
2. **Si hay alguien enfrente, no se cambia de pieza:** se repite el mismo video (tope de 60 s), igual que hoy con las fotos.
3. **Sin pantallas negras entre videos:** el próximo video se precarga en un segundo `<video>` oculto y se hace un fundido cuando ya puede reproducirse.
4. **Primero el `poster`:** si el video tarda, se muestra el primer cuadro en JPG. Nunca se ve negro.
5. **La promo y el gancho son capas HTML encima del video, no van dentro del video.** Así se pueden editar, traducir, hacer A/B o cambiar la vigencia sin re-renderizar. El video lleva la imagen y la emoción; la pantalla pone la oferta.

## 5. Especificación para quien hace los videos (Flow / Veo / Nano Banana / Matías)
| Parámetro | Valor |
|---|---|
| Formato | **MP4, H.264** (High profile), **sin audio** |
| Resolución | **1920×1080** (horizontal). Si la pantalla es vertical: 1080×1920. Una versión por orientación |
| Duración | **8-15 s**, pensado para que **dé la vuelta sin corte** (el último cuadro empalma con el primero) |
| Peso | **6-8 Mbps** → 6-15 MB por video. Nada de 4K ni HEVC (los TV box baratos no lo decodifican bien) |
| Primeros 2 s | El plato y la emoción tienen que estar **en el primer segundo**: la gente mira 4,6 s en promedio |
| **Zonas libres** (por las capas de la pantalla) | **Abajo a la izquierda** (~40% de ancho × 30% de alto): el gancho de la promo. **Franja de abajo** (9% de alto): los botones. **Arriba al centro**: aparece "¡Acercate!" cuando hay alguien |
| Texto dentro del video | Como mucho el **nombre del plato** (≤ 5 palabras). **Sin precios ni promos** (las pone la pantalla) |
| Movimiento | Suave (cámara lenta, vapor, brillo). Sin destellos ni cortes rápidos de más de 3 por segundo (WCAG 2.3.1) |
| Póster | Exportar también el primer cuadro en **JPG de 1920×1080** (o lo genera la nube) |

## 6. Qué pasa sin internet
| Situación | Pantalla | Sensor y promos |
|---|---|---|
| Hay internet | Reproduce y actualiza la playlist | Te vi / promo en ~0,5-1 s; eventos en vivo |
| Se corta internet | **Sigue reproduciendo** los videos ya descargados | Sin "te vi" ni promo (la nube no recibe al sensor). El ESP32 guarda los eventos en la cola y los manda cuando vuelve |
| Primera vez, sin internet | Muestra un póster de "Instalando…" | — |

*Opción a futuro (si la reacción tiene que andar sin internet): el reproductor corre una app nativa o Fully Kiosk con contenido local y escucha al ESP32 por la red local. Agrega complejidad; no es para la hackathon.*

## 7. Qué cambia en el código
| Componente | Cambio |
|---|---|
| **ESP32** | Deja de servir `/pantalla`, de generar el QR y de decidir la promo. Manda **eventos en vivo** (presencia, distancia cada ~300 ms mientras haya alguien, acercamiento, votos) + lotes de sesiones. Queda un panel mínimo para instalar (wifi, calibrar, diagnóstico) |
| **Nube: API** | `POST /api/live` (eventos en vivo del ESP32 → Realtime), `GET /api/screens/{id}/playlist` (campañas + piezas), `POST /api/screens/{id}/airtime` (qué pieza está al aire), ofertas y códigos generados en el servidor, `/c/{code}` |
| **Nube: Storage** | Supabase Storage (o Cloudflare R2) con bucket público de solo lectura, URLs versionadas (`/v/{hash}.mp4`) y `Cache-Control: max-age=31536000, immutable` |
| **Pantalla (PWA en Vercel)** | Hoy es el `SCREEN_HTML` del ESP32; pasa a `web/app/pantalla/`. Se agrega: Service Worker que pre-descarga y responde los videos **con soporte de Range (206)** (detalle técnico: sin eso, los videos cacheados no se reproducen bien), doble `<video>` para los fundidos y suscripción a Realtime |
| **Panel del dueño** | Sube videos (o pega links), arma campañas y franjas, aprueba promos, ve el ranking por campaña y por pieza |

## 7b. Dónde se hostea cada cosa (servicios de la hackathon)
| Pieza | Dónde | Por qué / pendiente |
|---|---|---|
| **Videos, pósters, fotos** | **Nebius Object Storage** (S3) | URL `https://storage.<región>.nebius.cloud/<bucket>/<archivo>`. Standard: USD 0,0147 por GiB al mes y USD 0,015 por GiB de salida ([precios](https://docs.nebius.com/object-storage/resources/pricing)). Con caché en el reproductor, el gasto es casi nulo. **Confirmar:** bucket público de solo lectura y si los créditos de la hackathon cubren AI Cloud |
| **Procesar los videos** (`ffmpeg`: H.264 a 6-8 Mbps, póster, duración, chequeo del loop) | **Luxor Sandbox** | Máquinas desechables que el agente usa como computadora ([docs](https://luxor.ai/docs/sandbox/concepts.md)). Suben el resultado a Nebius. Ejecución real y visible para el Power-Up. **No sirve para hostear la web**: las sesiones expiran a los 30 min (o 24 h extendibles) |
| **Agentes** (Concierge en ASI:One, Analista, Creativo, Jurado) | **Fetch.ai** uAgents + Agentverse | Main Challenge |
| **Modelos** (textos, promos, Jurado; modelo de visión para "mirar" los cuadros de cada video) | **Nebius Token Factory** | Power-Up de modelos abiertos |
| **Web siempre prendida** (reproductor PWA, API, `/demo`) | **Vercel** (recomendado) o una Nebius VM | El link tiene que estar vivo del 21 al 23 dic. Vercel no requiere mantenimiento; una VM suma un sponsor pero también trabajo de operación |
| **Base + tiempo real** (presencia → pantalla) | **Supabase** (recomendado) | Nebius tiene PostgreSQL administrado, pero no tiempo real |

## 8. Orden sugerido
1. **Pantalla v2 en la nube** (lo que ya está hecho pasa a `web/app/pantalla/`), con playlist de **video + póster** desde Storage y caché sin conexión.
2. **ESP32 "solo nutre":** eventos en vivo → `/api/live` → Realtime → pantalla. Medir la latencia real por el hotspot (objetivo: menos de 1 s).
3. **Ofertas y códigos en el servidor** + `/c/{code}` + QR generado en la pantalla.
4. **Panel de contenido** (subir videos, campañas, franjas) → después, los agentes de la parte B sobre esto.
