# NEURAVIT · Polar 01.7

**VITLABCOD Research Lab · Audio Pro**  
Sintetizador generativo y laboratorio de escucha para navegador. Versión congelada el 1 de enero de 2027.

[Descargar el sintetizador](https://github.com/sergiodevece/VITLABCOD_LAB_RESEARCH_NEURAVIT/raw/refs/heads/freeze/polar-01.7/NEURAVIT-Polar-UI01.html) · [Guía del músico](docs/guia.md) · [Ocho tomas de audio](audio/README.md) · [Pruebas y resultados](docs/validacion.md)

![Panel de NEURAVIT con Bruma de sal y BLOOM en modo Solfeggio](media/NEURAVIT-Polar-Panel-UI01.png)

## Una nota, un minuto

Abre [Una nota · Polar 01.7](https://github.com/sergiodevece/VITLABCOD_LAB_RESEARCH_NEURAVIT/raw/refs/heads/freeze/polar-01.7/audio/NEURAVIT-Polar-01.7-Una-nota.flac). Al principio suena un Do. A los dos segundos se suelta la tecla. Todo lo que oyes a partir de ahí lo genera BLOOM. A los 35 segundos se detienen los nuevos ataques y quedan los ecos y la reverb.

Para tocarlo, guarda [NEURAVIT-Polar-UI01.html](NEURAVIT-Polar-UI01.html) y abre el archivo local en un navegador con Web Audio. El HTML contiene el instrumento completo, incluidas las tipografías y el motor de audio. No necesitas instalar paquetes ni descargar los ejemplos sonoros.

1. Empieza con el volumen bajo. Selecciona **11 · Bruma de sal**.
2. Activa **BLOOM ∞**, abre **Espacio** al 100 % y toca **K** durante dos segundos. En pantalla corresponde a Do4 con la octava inicial.
3. Suelta y escucha. La primera respuesta llega cuatro pulsos después. El orden de las siguientes cambia en cada interpretación.
4. Prueba ahora **A + D + G**. Al soltar las tres teclas se suma un acorde de Do mayor con su propio reloj.
5. Pulsa **STOP BLOOM** para dejar caer la cola. **PANIC** o **Esc** silencian el instrumento.

## Qué hace BLOOM

| Al tocar | Al soltar |
| --- | --- |
| Una nota aislada | El motor multiplica su frecuencia por cada una de las nueve proporciones Solfeggio relativas a 528 Hz, en orden aleatorio. |
| Un acorde | Vuelve el acorde completo, con su inversión, transportado a tercera, quinta, séptima u octava según las notas tocadas. Puede salirse de la tonalidad. |
| Una sucesión de gestos | Cada captura conserva su propio pulso a 1/1. Entran hasta 16 capas. La siguiente desplaza a la más antigua con un fundido. |

El arpegiador recorre cuatro octavas a corcheas. **PAN** gobierna su recorrido estéreo. La 01.7 añade una reverb de 13,2 s y un delay alterno a 3/8 con un 59 % de realimentación. En la [comparativa A/B](audio/NEURAVIT-Arpegio-AB.flac), la misma interpretación aislada cambia de versión en el segundo 16.

## Un instrumento para escuchar y comparar

El diseño parte de una imagen propuesta por Serx. Un glaciar al sol, cielo abierto y ni una ráfaga de viento. El panel busca transmitir esa quietud a través del color, el espacio y la alineación de los controles.

El punto de partida del laboratorio fueron las preguntas sobre Tesla, Rife, las afinaciones de referencia y la resonancia de Schumann. El banco explora afinación, tono, modulación y movimiento estéreo. **NEURALAB** incluye seis comparaciones ABX para separar la capacidad de distinguir dos sonidos de la preferencia por uno de ellos. El instrumento no mide respuestas fisiológicas ni acredita beneficios terapéuticos.

## Archivo de la versión

- [Guía de interpretación](docs/guia.md) con los 14 programas, el teclado, los pads, MIDI y ABX.
- [Arquitectura e historial](docs/motor.md) con las decisiones musicales y la ruta de señal.
- [Sesiones de escucha](audio/README.md) con marcas de tiempo y recuperación de los WAV originales.
- [Validación](docs/validacion.md) con los comandos para repetir los ensayos y las limitaciones.
- [Manifiesto SHA-256](SHA256SUMS) para comprobar los ficheros de esta referencia.

La rama de referencia es `freeze/polar-01.7`. El archivo HTML conserva su nombre histórico. La versión aparece en el título y en el pie del instrumento.
