# Medidas del hardware (para la carcasa / stand)

> Medidas tomadas a mano el 13 dic 2026 (fotos del cuaderno). En cm. Para la carcasa conviene sumar **0,3-0,5 mm de juego** por lado en impresión 3D.

## Sensor ultrasónico HC-SR04
| Letra | Qué mide | Medida |
|---|---|---|
| A | Diámetro de cada cilindro (transductor) | **1,6** |
| B | Altura del cilindro (sobre la placa) | **1,1** |
| C | Largo de la placa | **4,5** |
| D | Ancho de la placa | **2,0** |
| E | Distancia entre centros de los agujeros de tornillo (a lo largo) | **4,2** |
| F | Distancia entre centros de los agujeros de tornillo (a lo ancho) | **1,7** |
| G | Altura total (placa + cilindros) | **1,8** |
| H | Ancho total | **2,6** |

Coincide con la ficha estándar del HC-SR04 (45 × 20 × 15 mm, transductores de Ø16 mm, agujeros M2 a 42 × 17 mm).

**Para diseñar el frente de la carcasa:**
- **Dos agujeros de Ø 17-18 mm** para los cilindros. Que los cilindros queden **al ras del frente o asomando**, nunca hundidos en un tubo: si el sonido rebota en el borde del agujero, el sensor "ve" algo a pocos cm. Eso pasó en las pruebas, con lecturas fijas de unos 20 cm.
- Nada delante del sensor (ni vidrio ni acrílico): el ultrasonido no los atraviesa.
- Montaje **frontal**, a **0,9-1,2 m** de altura, apenas inclinado hacia arriba, apuntando al pasillo y lejos de la caja.
- 4 tornillos M2 (o tetones de encastre) en los centros E × F.
- Dejar salida para los 4 pines (VCC, Trig, Echo, GND) en el lado largo.

## Pulsador (interruptor táctil)
| Letra | Qué mide | Medida |
|---|---|---|
| A | Alto total | **0,8** |
| B | Ancho total | **1,1** |
| C | Largo total | **1,1** |
| D | Alto de la parte móvil | **0,4** |
| E | Alto de la parte superior móvil | **0,2** |
| F | Ancho de la parte superior móvil | **0,4** |
| G | Largo de la parte superior móvil | **0,4** |
| H | Alto de la parte inferior móvil | **0,2** |
| I | Ancho de la parte inferior móvil | **0,2** |
| J | Largo de la parte inferior móvil | **0,2** |

Es un pulsador táctil de 11 × 11 mm con un botón de 4 × 4 mm. **Para que lo use el público es muy chico**:
- Opción rápida: ponerle un **capuchón** (keycap de 12 × 12 mm) o una **tecla impresa grande** (40-50 mm) que apriete el botón, con ✓ / ✕ y el texto "Me interesa" / "No estoy interesado".
- Opción comercial: **botones arcade de 30 mm** (se consiguen en MercadoLibre), sellados y más fáciles de limpiar en un restaurante.
- Los botones van ubicados **igual que en la pantalla**: 👍 Me interesa a la izquierda, 👎 No estoy interesado a la derecha (la pantalla v2 los dibuja así).
