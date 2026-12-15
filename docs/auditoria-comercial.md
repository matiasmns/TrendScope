# Auditoría: de MVP a producto comercial

> 13 dic 2026. Fuentes:
> - auditoría propia de la pantalla en tamaño TV (1920×1080), estado por estado;
> - 3 investigaciones en internet: buenas prácticas de cartelería y QR, mercado y competencia, hardware y legal;
> - cálculos de legibilidad.
>
> Cada recomendación lleva su fuente o dice "criterio propio".

## 0. Veredicto
El **concepto es único en el mercado** y eso es lo valioso. Nadie cierra el ciclo **interés físico → promo → lead por WhatsApp → IA que propone algo mejor**, y nadie lo hace **sin cámara** con hardware de unos USD 15-30. La competencia usa cámaras o sensores de USD 300 a 3.500.

Hoy es un **prototipo de laboratorio que funciona**, no un producto. Las tres brechas más grandes:

1. **La pantalla no está diseñada para leerse a la distancia a la que habla.** El cartel "¡Acercate!" apunta a gente a 1,2-3 m y se lee recién a **1,7 m**. La barra de abajo se lee a **0,8 m**. Además, la promo es invisible hasta que la persona ya se acercó.
2. **Todo se configura recompilando el firmware:** publicidades, promos, WhatsApp y fotos. Un comercio no puede hacer eso. Falta la "capa de producto": cargar contenido, horarios, estado remoto y reportes.
3. **El hardware es de laboratorio:** el HC-SR04 es ruidoso y no distingue personas. La pantalla depende de consultar al ESP32 por la red local, que es frágil. No hay actualización remota, configuración de wifi sin código, carcasa ni homologación.

---

## 1. La pantalla (UI/UX): diagnóstico y rediseño

### 1.1 Lo que encontré (auditoría en 1920×1080)
| # | Estado | Problema | Evidencia o fuente |
|---|---|---|---|
| P1 | Loop de avisos | **La promo no aparece en el aviso.** Se ve "Pizza negra", pero nada dice "acercate y llevate fainá de regalo". El gancho principal es invisible | Captura de la auditoría |
| P2 | Barra inferior | Texto de 28 px (x-height ~7 mm): **se lee a ~0,8 m**. Además, tapa el pie de las fotos (dirección, @) | Cálculo: regla de 2,5 cm de letra cada 3 m ([Crown TV](https://www.crowntv-us.com/blog/digital-signage-design/), [Daktronics](https://www.daktronics.com/en-us/support/kb/000030569)) |
| P3 | "¡Acercate!" | 56 px (x-height ~14 mm): **se lee a ~1,7 m**, pero se muestra a 1,2-3 m. Además, aparece cuando la persona ya está adentro de la zona (landing effect) | Cálculo + [Müller et al. 2012](https://www.medien.ifi.lmu.de/pubdb/publications/pub/mueller2012chi/mueller2012chi.pdf) |
| P4 | "Te vi" | No hay una señal inmediata de que la pantalla detectó a alguien | Silueta o reflejo inmediato: **+47% a +90%** de interacción ([Looking Glass, Müller](https://www.unibw.de/usable-security-and-privacy-en/research/projects/looking-glass)) |
| P5 | Promo | **Parece un cartel del sistema:** fondo azul genérico, sin foto del plato ni marca, con el texto chico (38 px, se lee a ~1,1 m). No sirve para que otros miren desde atrás (honeypot) | Captura + cálculo + [Müller 2012](https://www.medien.ifi.lmu.de/pubdb/publications/pub/mueller2012chi/mueller2012chi.pdf) |
| P6 | Promo | **Faltan condiciones** (vigencia, "1 por mesa", "sin obligación de compra" si fuera sorteo) y los pasos (escaneá → mandá → mostrá en caja) | DNU 274/2019 ([Marval](https://www.marval.com/publicacion/nuevas-reglamentaciones-sobre-concursos-y-sorteos-13126)), Ley 24.240 |
| P7 | QR | 20 cm en 43" (escanea hasta ~1,6 m: bien). **En 32" baja a 15 cm.** El CTA es genérico ("Escaneá el QR") | Regla 10:1 + 25% ([Uniqode](https://www.uniqode.com/blog/qr-code-best-practices/how-to-perfectly-size-your-qr-codes)). Los CTA que dicen el beneficio rinden más ([QRCG](https://www.qr-code-generator.com/blog/qr-code-scan-rate-benchmark/)) |
| P8 | Botones | La pantalla nombra 👍/👎, pero **no muestra dónde están** los botones físicos. El significado depende del color o del emoji | [JMU](https://www.jmu.edu/accessibility/digital-accessibility/guides/digital-signs.shtml), [CU](https://www.colorado.edu/webcentral/2021/06/22/digital-signs-content-accessibility) |
| P9 | Transiciones | Las fotos cambian de golpe. El modal entra con zoom | WCAG 2.3.3 ([W3C](https://w3c.github.io/wcag/understanding/animation-from-interactions)) |
| P10 | Arranque | Hace falta **"Tocá para iniciar"**. Un local no puede hacer clic cada vez que se reinicia la TV | Criterio propio + [Fully Kiosk](https://www.fully-kiosk.com/docs/en/features/all) |
| P11 | Aviso sin foto | La diapositiva de texto (A) se ve vacía, como una pantalla sin terminar | Captura |
| P12 | Marca y confianza | No se ve el logo del local ni un "sin cámara" | Criterio propio. El cartel de privacidad ayuda a la aceptación |

### 1.2 Rediseño propuesto: 5 estados más uno operativo
El modelo de 4 zonas de [Vogel & Balakrishnan](https://www.dgp.toronto.edu/public_user/ravin/papers/uist2004_ambient.pdf) dice que lo que se ve de lejos es público y que se vuelve más personal a medida que la persona se acerca. Nuestras zonas encajan ahí.

**Tamaños mínimos (TV de 43" a 1080p, 0,5 mm por px; escalan con `vh`):**
| Elemento | Distancia | Tamaño mínimo |
|---|---|---|
| Titular del aviso y gancho de la promo | 3 m | **≥ 100 px** de cuerpo (x-height de ~2,5 cm) |
| Cartel de invitación | 3 m | ≥ 100 px |
| Promo: título | 2-3 m | ≥ 110 px |
| Promo: código | 2-3 m | ≥ 90 px |
| Promo: texto | 1-1,5 m | ≥ 52 px |
| Contraste de todo el texto | — | **≥ 4,5:1** ([WCAG](https://www.w3.org/WAI/WCAG22/Understanding/pause-stop-hide)) |

**E1 · Loop de avisos (nadie cerca)**
- **Cada aviso muestra su gancho:** una etiqueta grande "🎁 Acercate: **fainá de regalo**", sacada de `offerShort`. Se entiende en 3 s: un transeúnte mira la pantalla **4,6 s en promedio** ([ScreenCloud/Quividi](https://screencloud.com/digital-signage/your-screen-has-4.6-seconds)).
- **Titular de ≤ 7 palabras** ([OAAA](https://thoughtleadership.oaaa.org/wp-content/uploads/2021/09/OAAA-Creative-Best-Practices-.pdf)).
- **Fundido de 600 ms entre avisos y zoom lento de la foto** (Ken Burns, 1,00 → 1,04 en 15 s). Es un solo movimiento suave, que capta la atención sin molestar.
- **Duración de cada aviso:** pasar de 20 a **12-15 s**. Un ciclo de 60-75 s queda dentro del rango recomendado de 60-120 s ([DSF](https://digitalsignagefederation.org/how-long-should-you-keep-each-piece-of-media-playing-for-on-your-digital-signage)). Sigue pausándose si hay alguien enfrente.
- **Zona segura:** la barra inferior pasa a ser una **franja fina de marca** (logo del local + "📏 Sin cámara"), no un texto. Los flyers se piden con el 12% de abajo libre.
- **Aviso sin foto:** una plantilla con diseño (color de la estética, textura y el plato en ilustración o ícono). Nunca una pantalla vacía.

**E2 · "Te vi" (alguien entra a 3 m)**
- Reacción **inmediata, en el borde de los 3 m**: un **medidor de cercanía** (una barra o arco que se llena con la distancia: "Estás a 2,4 m · acercate a 1 m"). Es la versión sin cámara de la silueta que dio +47-90%.
- Con el sensor LD2450 (§3) se puede mostrar **un punto por persona** en una mini-vista, que es lo más parecido al "espejo".

**E3 · Invitación (1,2-3 m, quieto)**
- El cartel deja de ser genérico y dice **la promo de ese aviso**: "👋 Acercate y llevate **fainá de regalo**" + flecha hacia la pantalla. Cuerpo de ≥ 100 px.
- Un solo elemento animado, con pulso lento (≥ 1 s por ciclo), sin parpadeo ([WCAG 2.3.1](https://www.w3.org/WAI/WCAG22/Understanding/pause-stop-hide)).

**E4 · Promo (< 1,2 m)**
- **Tarjeta con la marca del aviso:** la foto del plato desenfocada de fondo, los colores de la estética y el logo del local. Entra con un fundido de 300-500 ms, sin zoom.
- **El QR:**
  - **negro sobre placa blanca**, con margen de 4 módulos ([QRStuff](https://www.qrstuff.com/feeds/blog/gs1-qr-code-quiet-zone-4-modules));
  - **tamaño en cm calculado según la TV** (≥ 15-18 cm), configurable con el tamaño de la pantalla;
  - opcional: logo al centro con corrección de errores alta (QR con logo: +53% de escaneos, dato correlacional, [Bitly](https://bitly.com/blog/qr-code-trends-in-2025/)).
- **CTA con el beneficio y 3 pasos:** "**Escaneá y pedí tu fainá por WhatsApp** · 1 Escaneá · 2 Mandá el mensaje · 3 Mostrá el código en caja".
- **El código grande (≥ 90 px)**, que también viaja en el mensaje de WhatsApp (`wa.me?text=`, ya implementado).
- **Línea de condiciones:** "Válido hoy hasta las 23 h · 1 por mesa · con la compra de la pizza negra". Sale de la configuración de la promo.
- **Contador honesto:** "Este código queda en pantalla 20 s, y también te llega por WhatsApp". El contador mide la pantalla, no la oferta ([FTC](https://www.huntonprivacyblog.com/2022/09/27/ftc-releases-report-on-dark-patterns/), [ACM](https://acm.nl/en/node/23838)).
- **Que se lea desde 2-3 m**, para que el que mira atrás se acerque (honeypot).
- **Tiempo de gracia:** mientras la persona sigue cerca, el modal no se cierra. Cuando se va, queda 5 s más (criterio propio).

**E5 · Respuesta a un botón**
- **Íconos ✓ Me interesa / ✕ No es para mí ubicados donde están los botones físicos** (izquierda/derecha), en todos los estados.
- El agradecimiento puede sumar **prueba social real**: "Hoy 23 personas dijeron Me interesa". Solo con datos reales, nunca inventados.

**E0 · Operativo (no lo ve el público)**
- **Arranque sin clic:** reproductor en modo kiosco (Fully Kiosk en un TV box, o Chrome `--kiosk` con flags que evitan el congelamiento de pestañas: [Chrome](https://developer.chrome.com/blog/background_tabs)).
- **Si falla el sensor o la red, el loop sigue igual.** El público nunca ve un error. El aviso va al panel y al dueño.
- **Franjas horarias:** promos de mediodía y de noche, según el horario del local (La Filomena: 11-16 y 19-23).

### 1.3 Métricas para saber si mejoró
| Métrica | Cómo se mide |
|---|---|
| **Tasa de invitación** | se acercaron ÷ entraron a 3 m |
| **Tasa de escaneo** | mensajes de WhatsApp con código ÷ promos mostradas. Referencia: un dígito bajo-medio (%) en carteles en general ([QRCG](https://www.qr-code-generator.com/blog/qr-code-scan-rate-benchmark/)) |
| **Canje** | códigos canjeados ÷ mensajes |

Comparar antes y después del rediseño **en las mismas franjas horarias**.

---

## 2. El producto: qué espera el que compra
| Imprescindible para vender | Diferencial (lo nuestro) | Después |
|---|---|---|
| **Cargar avisos y promos sin recompilar** (panel o nube), con plantillas y desde Canva | Pasan / se frenan / se acercan **sin cámara** | Integración con POS (Fudo) para cruzar ventas |
| **Horarios por franja** y playlists | **Promo disparada por cercanía** + QR a WhatsApp con código | Varios locales con roles de usuario |
| **Sigue andando sin internet** + **estado remoto** de la pantalla (alerta si se cae) | **Ranking de avisos por interés y por lead** | Vender espacio a marcas (retail media) |
| **Proof-of-play** y reporte exportable (PDF/CSV) | **IA que propone promos** y el dueño aprueba | Más sensores y kits |
| **Instalación en 10 min** (wifi sin código) y 1 pantalla gratis | **Jurado IA que predice el ganador** antes de medir | Expansión a LatAm |
| Opt-in de WhatsApp y precios en ARS | Kit de unos USD 25-35 (contra USD 300+) | |

**Referencias de precio** (por pantalla por mes):
- Yodeck: USD 8-16; OptiSigns: USD 10-45. El plan "Engage", con QR, sensores y analítica, cuesta **USD 30**. Es lo más parecido a lo nuestro y **necesita cámara**. ([OptiSigns](https://www.optisigns.com/pricing), [Yodeck](https://www.yodeck.com/docs/user-manual/2026-yodeck-pricing-update/))
- Fudo: ARS 23.900 a 93.500 por mes, más la Recepcionista IA a **ARS 60.000** ([Fudo](https://fu.do/es-ar/precios)). El dueño **ya paga por software y por IA**.

**Hipótesis de precio para validar con 3-5 locales:**
- **A · Freemium:** 1 pantalla gratis; plan Pro a ARS 15.000 por pantalla por mes, con promo y WhatsApp.
- **B · Kit + plan:** kit a ARS 45.000, más ARS 25.000 por mes con agentes y jurado.
- **C · Por local:** ARS 35.000 por mes con hasta 3 pantallas, más un piloto pago de 30 días.

Recomendación: arrancar con la **C (piloto pago)**. El valor se mide en leads y ventas, no en pantallas.

---

## 3. Hardware v2 y confiabilidad
- **Sensor:** pasar del HC-SR04 al **radar HLK-LD2450**. Cuesta unos USD 9, sigue hasta **3 personas con su posición X/Y y velocidad**, alcanza 6 m y cubre ±60°.
  - Con eso se puede clasificar a cada persona: cruza en X = **pasa**; velocidad cercana a 0 = **se frenó**; Y < 1,2 m = **se acercó**.
  - Además alimenta el "te vi" con un punto por persona.
  - Opcional: un LD2410C para gente quieta. ([LD2450](https://shillehtek.com/blogs/shillehtek-product-manuals/hlk-ld2450-24ghz-mmwave-radar-human-body-tracking-sensor-module-manual), [ESPHome](https://esphome.io/components/sensor/ld2450/), [comparativa](https://esp32.co.uk/ld2410-vs-ld2450-vs-ld2420-vs-rd-03d-best-mmwave-sensor/))
- **Arquitectura (cambio importante):** **la pantalla se carga desde la nube** y **el ESP32 pasa a ser solo sensor**, que manda eventos.
  - Se termina la fragilidad de consultar al ESP32 por la red local (pestañas congeladas, hotspot, IP que cambia).
  - Permite gestionar contenido y estado de forma remota.
  - **Para la reacción en tiempo real:** el ESP32 manda a la nube y la pantalla escucha por Realtime. El modo local queda como respaldo.
  - Esto cambia la parte B: ver `arquitectura-agentes.md`.
- **Confiabilidad:**
  - **OTA con rollback:** particiones ota_0/ota_1, y si la versión nueva no arranca, vuelve sola a la anterior ([Espressif](https://docs.espressif.com/projects/esp-idf/en/release-v4.4/esp32/api-reference/system/ota.html)).
  - **Wifi por BLE desde el celular** (`wifi_prov_mgr`, funciona en el C6) ([Espressif](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32c6/api-reference/provisioning/wifi_provisioning.html)).
  - Watchdog y detección de brownout.
  - Reproductor: **Fully Kiosk PLUS** (USD 11 por equipo, pago único: arranque al encender, se reinicia solo si se cuelga, horarios) en un TV box ([Fully Kiosk](https://www.fully-kiosk.com/docs/en/faq/difference)).
- **Instalación:**
  - carcasa de PETG **sin pintar** delante del radar;
  - montaje frontal (no en el techo) a 0,9-1,2 m de altura;
  - botones arcade de 30 mm, sellados;
  - fuente USB **certificada** ([radomo](https://radar-blog.innosent.de/en/design-of-a-radome/)).
- **Costo de materiales:** unos **USD 30-35** con placa de desarrollo y unos **USD 22-25** con placa propia. No incluye la pantalla ni el TV box.

## 4. Legal en Argentina (a confirmar con un abogado o gestor)
1. **Datos personales (25.326):** solo distancia y conteos anónimos, sin identificadores, quedarían **fuera** de la ley porque son datos disociados. Igual conviene tener política de privacidad y cartel en el local ([Ley 25.326](https://www.argentina.gob.ar/normativa/nacional/norma-64790/texto)).
2. **Promos:**
   - Los **descuentos directos** son lo más simple.
   - Si hay sorteos: "sin obligación de compra" + bases y fechas publicadas (DNU 274/2019).
   - Toda promo con condiciones y vigencia visibles (Ley 24.240).
3. **WhatsApp:** que el cliente escriba primero abre **24 h** para responderle. No es opt-in para marketing posterior: hay que pedirlo aparte y respetar las bajas ([Meta](https://developers.facebook.com/docs/whatsapp/overview/getting-opt-in)).
4. **Vender el hardware:**
   - **Homologación ENACOM** del wifi y del radar de 24 GHz, con etiqueta "CONTIENE" y los números de los módulos (Res. 586/2023). El RAMATEL nuevo **quedó sin efecto el 4/12/2026**: hay que confirmar el régimen vigente ([abogados.com.ar](https://abogados.com.ar/el-enacom-deja-sin-efecto-la-entrada-en-vigencia-del-nuevo-reglamento-del-registro-de-actividades-y-materiales-de-telecomunicaciones/40630)).
   - **Fuente con seguridad eléctrica certificada** (Res. 169/2018).
   - Factura, garantía y manual en español.
   - Mientras tanto, una opción es vender **el software y la instalación** y que el local compre el hardware.

---

## 5. Hoja de ruta
### Ahora: pantalla v2 (antes de seguir con la nube; 1-2 días)
1. **Gancho de la promo en cada aviso**, con tamaños para 3 m (P1, P2, P3).
2. **Medidor "te vi"** al cruzar los 3 m (P4), con el HC-SR04 por ahora.
3. **Invitación con la promo de ese aviso**, a ≥ 100 px (P3).
4. **Promo rediseñada:**
   - marca y foto;
   - QR en cm según la TV;
   - CTA con el beneficio y los 3 pasos;
   - condiciones;
   - contador honesto;
   - se lee a 2-3 m;
   - 5 s de gracia (P5, P6, P7).
5. **Botones ubicados en pantalla** con ✓/✕ (P8). **Fundidos** (P9). **Plantilla para avisos sin foto** (P11). **Franja de marca + "sin cámara"** (P12).
6. **Condiciones y vigencia por promo** en la configuración (texto por variante).

### Hackathon (14-19 dic): parte B ajustada
- **Ingesta + `/demo`** (ya hecho) → **contenido editable desde la nube** (playlist) → agentes (Analista, Concierge, Jurado, Creativo).
- Probar el **modo "pantalla desde la nube"**, con el ESP32 solo como sensor.

### Después (comercial)
- **Hardware:** LD2450 + carcasa + OTA + wifi por BLE + Fully Kiosk.
- **Producto:** horarios, proof-of-play, alertas y varios locales.
- **Negocio:** piloto pago con 3-5 locales (hipótesis C), y homologación y fuente certificada antes de vender el hardware.

---

### Lagunas de la investigación
- No hay benchmarks públicos de escaneo de QR en restaurantes.
- No hay precios públicos de Quividi, AdMobilize ni Spotsign.
- No encontré precios en ARS de LD2450/LD2410 en MercadoLibre.
- Tiempo de gracia, cartel de privacidad para sensores y vertical vs. horizontal: criterio propio, sin fuente.
