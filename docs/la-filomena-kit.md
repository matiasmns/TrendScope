# Kit La Filomena · prueba del 12 dic

## 1. Mensaje al encargado (borrador: revisalo y mandalo vos)
> Hola! Soy [tu nombre]. Hoy queremos probar en La Filomena una pantalla con un sensor de distancia (sin cámara, sin datos de nadie) que muestra 3 versiones del **Combo Dúo Marino** y mide cuál frena más a la gente.
> Si alguien se acerca, la pantalla le ofrece un beneficio y le da un código que les llega por WhatsApp al número del local. Proponemos una promo distinta por cada publicidad: **(A) postre de la casa de regalo con los Langostinos al Fernet**, **(B) una pinta Heller de regalo con el Combo Dúo Marino** **(C) 10% off en la Picada Josefa**, **(D) una limonada de regalo con las Rabas a la Provenzal** y **(E) fainá de regalo con la pizza con tinta de calamar**. Válidas solo hoy, una por mesa.
> ¿Les sirve ese beneficio u otro? ¿Quién lo valida en caja cuando alguien muestra el código? Te paso al final el reporte de qué versión funcionó mejor.

**Antes de prender la pantalla, cerrá con el encargado:**
- [ ] El beneficio exacto, la condición ("con el Combo Dúo Marino") y la vigencia ("solo hoy").
- [ ] Quién valida el código en caja. Los códigos son de 4 caracteres, por ejemplo `K7P2`.
- [ ] Si los mensajes van al WhatsApp del local (`+54 9 223 558-4421`) o a otro número.
- [ ] Dónde poner el sensor: del lado del salón, en el paso de la gente, lejos de la caja.
- [ ] Si la oferta cambia, actualizar `offerTitle`, `offerText` y `offerShort` en el `.ino` y volver a subirlo.

## 2. Prompts para Nano Banana (16:9, 1920×1080, JPG de menos de 270 KB, calidad ~70%)
Cada publicidad promociona **un plato distinto con su propia promo**: A = Langostinos al Fernet (postre de regalo), B = Combo Dúo Marino (pinta de regalo), C = Picada Josefa (10% off), D = Rabas a la Provenzal (limonada de regalo), E = Pizza con tinta de calamar (fainá de regalo). Ojo: como cambian plato, estética y beneficio a la vez, el resultado dice qué publicidad funcionó, no por qué.

**Reglas para las 3:**
- Dejar libre el 15% inferior (ahí la pantalla pone "Acercate…" y "👍/👎").
- Sin precios: cambian, y la oferta la muestra la pantalla.
- Pedir el texto en español y revisar que salga bien escrito.

**A · Bodegón clásico**
> Afiche horizontal 16:9 de bodegón marisquería argentino: plato de langostinos al Fernet y rabas doradas sobre mantel a cuadros, pinta de cerveza dorada, luz cálida de mediodía, madera y azulejos, sensación casera y familiar. Título grande en tipografía clásica: "Langostinos al Fernet". Subtítulo chico: "La especialidad de la casa". El 15% inferior de la imagen queda liso y oscuro, sin elementos. Sin logos, sin precios.

**B · Urbana**
> Afiche horizontal 16:9 estilo street food urbano, fondo negro, tipografía amarilla gigante y condensada: "Rabas. Langostinos. Birra." Foto con flash directo de una bandeja con rabas, langostinos y dos pintas de cerveza, alto contraste, estética editorial de redes. El 15% inferior queda negro liso. Sin logos, sin precios.

**C · Cinematográfica**
> Afiche horizontal 16:9 cinematográfico: mesa junto a la ventana de una marisquería en Mar del Plata de noche, luz ámbar tenue y reflejos azules del mar, langostinos y rabas humeantes, dos pintas, profundidad de campo, grano de película. Título elegante en serif: "Sabores que narran el mar". El 15% inferior queda oscuro y liso. Sin logos, sin precios.

**D · Fresca de playa**
> Afiche horizontal 16:9 luminoso y fresco, tonos turquesa y arena: Rabas a la Provenzal doradas con ajo y perejil en un plato blanco, limonada con hielo al lado, luz de día de playa marplatense. Título grande: "Rabas a la Provenzal". El 15% inferior queda liso, sin elementos. Sin logos, sin precios.

**E · Pop**
> Afiche horizontal 16:9 estilo pop y atrevido, fondo bordó intenso, colores saturados: pizza negra con tinta de calamar y porción de fainá al lado, vista cenital, tipografía gruesa: "Pizza negra". El 15% inferior queda liso y oscuro. Sin logos, sin precios.

**Después:** panel → "Piezas de la pantalla" → subir A, B, C, D y E → recargar la pantalla.

## 3. Guion de la demo y del video (2 min, grabar con el celular)
1. **0:00** Plano general: La Filomena, la pantalla, el cartel "sin cámara".
2. **0:15** Alguien pasa de largo → en el panel suma una "pasada".
3. **0:30** Alguien se frena a mirar unos 4 s → "se frenó" con la variante al aire.
4. **0:45** Alguien se acerca → la pantalla cambia a la oferta con QR → escanea → WhatsApp abre con el código.
5. **1:15** Alguien toca 👍 Me interesa → "¡Gracias por tu respuesta!".
6. **1:30** El panel: la tabla A/B/C ("la variante C frenó al 46%…").
7. **1:50** Cierre: "TrendScope Station: probá tu campaña en la calle antes de invertir. Sin cámaras."

Este video sirve para la v1 en la hackathon y para la landing de Matías.
