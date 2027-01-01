# NEURAVIT Polar 01.7 · Motor e historial

[Proyecto](../README.md) · [Guía del músico](guia.md) · [Pruebas](validacion.md) · [Audio](../audio/README.md)

## Una sola fuente

[NEURAVIT-Polar-UI01.html](../NEURAVIT-Polar-UI01.html) contiene la interfaz, el código JavaScript, las formas de onda, los programas y los procesadores de audio. Se puede inspeccionar directamente y abrir sin servidor. Los FLAC de este repositorio son ejemplos de escucha. El instrumento sintetiza el sonido en tiempo real.

El panel usa Manrope, DM Mono y Space Grotesk. El HTML conserva los avisos y textos de SIL Open Font License 1.1 de las tipografías integradas. La [imagen del panel](../media/NEURAVIT-Polar-Panel-UI01.png) procede de la etapa 01.6. La revisión 01.7 conservó la disposición y el logotipo.

## De la tecla a la salida

| Ruta | Funciones o clases | Comportamiento |
| --- | --- | --- |
| Interpretación | `play`, `off`, `connectBus`, `makeSpace` | Hasta ocho notas manuales. Dos osciladores por nota, con una segunda voz desafinable, envolvente, paso bajo, AM y efectos estéreo. |
| Captura | `sampleBloom`, `releaseBloom`, `plantChord` | Retiene el conjunto simultáneo al soltar la última tecla. Transfiere los osciladores con una transición lineal de 280 ms para mantener la fase y la envolvente. |
| Evolución | `plantChord`, `updateStack` | Añade tres parciales por capa y modulación lenta. Las capas antiguas ceden nivel progresivamente. La retirada de una capa impide nuevas respuestas y deja un fundido. |
| Respuestas | `chordPlan`, `replyPlan`, `ChordReplies` | Un contador de cuatro pulsos por captura. Las respuestas llegan al bus de las capas sostenidas. |
| Arpegio | `arpBank`, `PolarArp` | Agrupa las alturas activas en una octava, elimina duplicados y extiende el conjunto a cuatro octavas. Las corcheas y el autopan comparten reloj. |
| Mezcla | `newGarden`, `stopBloom` | Suma las voces y los retornos antes del filtro de BLOOM y de su nivel. La mezcla de BLOOM y la interpretación manual llegan al control de salida y al compresor común. |

Los dos procesadores se cargan como AudioWorklets generados con código incluido en el HTML. Si la carga falla, el motor intenta utilizar ScriptProcessor con bloques de 1.024 muestras. La ejecución en segundo plano depende del navegador y del dispositivo.

## Cómo se eligen las notas

**Una sola altura.** Si la nota capturada tiene frecuencia `f`, cada respuesta usa `f × p / 528`. Los posibles valores de `p` son 174, 285, 396, 417, 528, 639, 741, 852 y 963. Elegir 528 como referencia central es una decisión musical. El primer salto evita el unísono. Se sortean los nueve valores sin reemplazo y el primer valor de la vuelta siguiente difiere del anterior.

**Acordes.** El detector evalúa las clases de altura presentes e intenta reconocer una fundamental incluso en inversiones. Prioriza acordes completos con séptima. Si hay empate, el orden del bajo influye. En disposiciones ambiguas o incompletas la lectura puede diferir de la intención del intérprete.

| Material tocado | Saltos habituales en semitonos |
| --- | --- |
| Do, Mi, Sol | +4, +7, +11, +12 |
| Do, Mi♭, Sol | +3, +7, +10, +12 |
| Do, Mi, Sol, Si♭ | +4, +7, +10, +12 |
| Do, Mi♭, Sol, Si | +3, +7, +11, +12 |

Un salto de `s` aplica el factor `2^(s/12)` a **todas** las frecuencias originales. Conserva el registro relativo y la inversión. Las respuestas no se encadenan para calcular la siguiente altura. El detector musical utiliza las notas MIDI. Si se capturan varios pads fijos sin alturas MIDI, el conjunto responde a la octava.

**Tiempo.** A 72 BPM, una redonda dura 3,333 s. Cada capa cuenta desde su propia suelta. Los cambios de tempo actualizan el avance sin reiniciar esos contadores. El receptor MIDI estima el tempo a partir de 24 pulsos de reloj por negra. Conserva los desfases entre capas y permite superponerlas libremente.

## Dos espacios distintos

El teclado manual varía la apertura y la mezcla entre sala corta, sala grande y un campo estéreo largo. La AM se controla en vivo y la transferencia a BLOOM conserva el reloj de modulación. Las capas sostenidas mantienen un centro estable, con sus propios retornos estéreo.

El arpegiador tiene una ruta directa y otra de ecos alternos. El tiempo entre ecos es `90 / BPM` segundos. Cada vuelta se filtra y envía el 59 % al lado contrario. La realimentación es independiente del nivel de mezcla. La reverb larga recibe arpegio y ecos en paralelo y queda fuera del bucle de realimentación. El impulso estéreo dura 13,2 s, incluidos 83 ms iniciales de retardo. Su entrada está filtrada en graves y agudos.

**STOP BLOOM** detiene nuevas generaciones y conserva los efectos hasta completar la caída. Se pueden solapar hasta dos sesiones en retirada con una nueva. La duración reservada para liberar memoria incluye ecos muy por debajo del nivel perceptible. **PANIC** acorta las colas y libera también las voces manuales.

## Evolución de Polar

| Revisión | Cambio principal |
| --- | --- |
| 01.1 | Continuidad al cambiar de octava y expansión de Espacio. |
| 01.2 | BLOOM opcional sin temporizador. |
| 01.3 | Suma de capas, filtro en vivo y salida con cola. |
| 01.4 | Arpegio aleatorio de cuatro octavas, PAN sincronizado y ecos. |
| 01.5 | Suma automática de 16 capturas, conservación de voces, PAN exclusivo del arpegio y transporte de acordes a 1/1. |
| 01.6 | Solfeggio proporcional para notas aisladas y visor de la respuesta en Hz. |
| **01.7** | **Reverb larga dedicada al arpegio y delay a 3/8 con realimentación del 59 %.** |

El archivo de referencia corresponde a la última fila. Las [tomas](../audio/README.md) documentan la evolución del sonido.
