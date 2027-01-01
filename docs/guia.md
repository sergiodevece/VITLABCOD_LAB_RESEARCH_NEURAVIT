# NEURAVIT Polar 01.7 · Guía del músico

[Volver al proyecto](../README.md) · [Instrumento](../NEURAVIT-Polar-UI01.html)

Descarga el HTML y ábrelo en un navegador con Web Audio. El instrumento funciona sin instalación y sin conexión. Empieza con el volumen bajo. Pulsa **Escuchar** para oír la referencia del preset o toca una tecla para empezar a interpretar. **PANIC** o **Esc** silencian todo, incluidas las colas.

## Tres primeras escuchas

### Una nota que se transforma

Selecciona **05 · Nueve luces**, activa **BLOOM ∞**, pulsa el pad **528 Hz** y suéltalo. Deja **Hold** apagado. A los cuatro pulsos llega la primera respuesta. Observa los Hz bajo **1/1**. A 72 BPM, en 30 segundos habrán pasado las nueve alturas. Prueba después el pad de 396 Hz y escucha cómo conviven las dos capas.

### Dos acordes que se contestan

Pulsa **PANIC** para empezar de cero. Selecciona **11 · Bruma de sal**, activa **BLOOM ∞** y pon **Espacio** al 100 %. Toca **A + D + G** a la vez y suelta el acorde de Do mayor. Toca ahora **S + F + G + U**, Sol menor séptima con Re en el bajo. Procura que pasen dos pulsos entre el momento de soltar el primer acorde y el de soltar el segundo. A 72 BPM son unos 1,67 segundos. Los acordes se contestarán por turnos.

### Dejar solo la cola

Con las dos capas sonando, cambia **PAN** de 1/1 a 1/16. Baja **Filtro** lentamente hasta unos 300 Hz y ábrelo de nuevo con doble clic. Deja **Espacio** al máximo y pulsa **STOP BLOOM**. Escucha cómo se separan los ecos al desaparecer el fondo. Puedes tocar encima o iniciar otra sesión durante la caída.

## Teclado, Hold y MIDI

El teclado de pantalla admite ratón y tacto. En el ordenador, lee las teclas de izquierda a derecha por semitonos. La octava inicial depende del preset.

| Teclas | Notas |
| --- | --- |
| A W S E D F T G Y H U J | Do Do♯ Re Re♯ Mi Fa Fa♯ Sol Sol♯ La La♯ Si |
| K O L P Ñ | Do Do♯ Re Re♯ Mi de la octava siguiente |

- **Oct. − / +** cambia el registro de las próximas notas de pantalla y ordenador. Las notas sostenidas, los pads y el MIDI externo conservan su altura.
- **Hold** permite formar un acorde tecla a tecla, incluso con el ratón. Desactívalo para soltar el conjunto. Hay ocho voces manuales simultáneas. Al superar ese límite se libera la más antigua.
- **MIDI** solicita permiso de entrada en navegadores compatibles con Web MIDI. El instrumento recibe notas con velocidad y sigue el primer reloj MIDI activo entre 30 y 240 BPM. Al perder el reloj o recibir MIDI Stop vuelve a 72 BPM. Para detener la generación pulsa **STOP BLOOM**.
- Si cambias de pestaña, se liberan las teclas manuales. BLOOM puede seguir sonando mientras el navegador mantenga el audio activo. Si el dispositivo lo suspende, vuelve a la página y toca una tecla.

## Modelar el sonido

Elige entre **Seno**, **Ámbar**, **Cristal**, **Cuerda** y **Órgano**. Arrastra los mandos en vertical, mantén **Mayús** para afinar el ajuste o usa las flechas del teclado. El doble clic recupera el valor del preset y, en Volumen, el 30 %. La flecha circular restaura el preset conservando el volumen actual.

| Mando | Rango | Qué escuchar |
| --- | --- | --- |
| Brillo | 120 Hz a 16 kHz | Abre o cierra el paso bajo de las notas manuales. |
| Doble | 0 a 15 cents | Añade una copia desafinada. Los batimientos se aceleran al subirlo. |
| Ataque | 5 ms a 2 s | Tiempo de entrada de la nota. |
| Release | 40 ms a 5 s | Caída al soltar. También alarga la despedida de STOP BLOOM. |
| Velocidad AM | 0 a 60 Hz | Frecuencia de la modulación de amplitud. |
| Profundidad | 0 a 90 % | Intensidad de la AM. Para desactivarla, lleva cualquiera de los dos controles de AM a cero. |
| Espacio | 0 a 100 % | Abre la reverb estéreo y añade ecos. El teclado manual está seco al mínimo. |
| Volumen | 0 a 100 % | Salida general, incluida la prueba ABX. |

En el teclado manual, los ecos cruzados de 337 y 503 ms entran a partir del 35 % de Espacio. Por encima del 85 %, ✧ indica un realce de la cola al soltar la última tecla. Funciona incluso con BLOOM apagado.

Toca el dibujo central para ver la onda teórica antes del filtro y los efectos. El visor indica la frecuencia nominal de la voz principal. La segunda voz y la suma de efectos se escuchan en la salida.

## Cómo escucha BLOOM

La captura ocurre al soltar la última tecla. **Escuchar** queda fuera de las capturas. Cada capa conserva su punto de partida y responde una vez por redonda, cada cuatro pulsos de negra. Cada una baraja sus opciones por separado y las agota antes de repetir el ciclo.

| Gesto | Respuesta a 1/1 |
| --- | --- |
| Una nota, sin solapar la siguiente | Solfeggio. La frecuencia de la nota se multiplica por el valor de un pad y se divide por 528. El visor muestra Hz. |
| Dos o más alturas de teclado superpuestas | El acorde completo se transporta desde su posición original. Conserva los intervalos y la inversión. El visor muestra semitonos. |
| Varios pads de Hz juntos | El conjunto responde una octava por encima. |

Los nueve valores de Solfeggio son **174, 285, 396, 417, 528, 639, 741, 852 y 963 Hz**. Con una nota de 264 Hz, todas las respuestas suenan una octava por debajo de esos valores. El redondeo del visor no afecta al sonido.

En Do mayor, los saltos de +4, +7, +11 y +12 producen Mi mayor, Sol mayor, Si mayor y Do mayor una octava arriba. Pueden aparecer notas ajenas a la tonalidad. En las tríadas menores se usan +3, +7, +10 y +12. Si ya hay séptima, se respeta. En acordes ambiguos el detector favorece las séptimas completas y usa el bajo para desempatar.

### Capas y mezcla en vivo

- **AUTO** mantiene las 16 capturas más recientes, mezclando notas y acordes. La 17 desplaza a la primera con un fundido. El visor sigue la última. Pasa el puntero sobre las notas para consultar la lista.
- **↶** retira la captura más reciente cuando hay dos o más. **Sustituir** reemplaza todas con la siguiente captura y después vuelve a sumar.
- **Movimiento** modifica la evolución interna de las capas. **Nivel** mezcla BLOOM con el teclado. Empieza en el 68 % para conservar la continuidad al soltar.
- **Filtro** es un paso bajo de 24 dB por octava, de 60 Hz a 16 kHz. Afecta a las capas, respuestas, ecos y reverb mientras BLOOM está activo.
- Al cambiar de preset se liberan las notas manuales. Las capas retenidas mantienen su afinación y reciben los nuevos ajustes de Doble, AM y Espacio.

### El arpegiador y sus ecos

El arpegiador elige notas de las capas activas en cuatro octavas y toca a corcheas. **PAN** mueve solo el arpegio entre los canales. Va de 1/1 a 1/32 y vuelve a 1/2 con doble clic. Las notas sostenidas y las respuestas a 1/1 permanecen centradas.

El arpegio conserva ambiente incluso al mínimo de Espacio. Su reverb estéreo de 13,2 s tiene 83 ms de retardo inicial. Desde el 27 % de Espacio entra el eco alterno a 3/8, con un 59 % de realimentación. A 72 BPM transcurren 1,25 s entre rebotes. Cada uno pierde algo de brillo.

## Banco de sonidos

| Preset | Punto de partida |
| --- | --- |
| 01 y 02 · Niebla | Mismo timbre Ámbar con La4 a 432 o 440 Hz. |
| 03 · Umbral | La4 a 444 Hz. Do5 queda cerca de 528 Hz. |
| 04 · Prisma | Seno afinado para obtener exactamente 528 Hz en Do5. |
| 05 · Nueve luces | Nueve pads fijos y teclado con La4 a 440 Hz. |
| 06 · Ionosfera | AM a 7,83 Hz sobre una nota audible. |
| 07 · Subsuelo | La1 a 40 Hz. Si tu equipo no reproduce el subgrave, evita subir el volumen para compensarlo. |
| 08, 09 y 10 · Gamma | Seno de referencia a 440 Hz con AM a 40 Hz, a 37 Hz o apagada. |
| 11 · Bruma de sal | Cuerdas de entrada lenta afinadas con La4 a 432 Hz. |
| 12 · Cobre | Bajo de ataque corto y modulación rápida. |
| 13 · Órbita | Órgano con Do4 a 264 Hz y segunda voz desafinada. |
| 14 · Fósforo | Cristal con ataque rápido y caída larga para líneas melódicas. |

## NEURALAB · Escucha ABX

Detén BLOOM y abre **ABX**. Elige una de seis comparaciones de afinación o modulación. Escucha A, B y X tantas veces como quieras. Marca tu preferencia, incluido **Igual**, y decide si X corresponde a A o a B.

Cada serie tiene 12 rondas aleatorias. Al terminar, descarga el **CSV** antes de reiniciar o cambiar de prueba. Ambas acciones borran la serie. Las muestras duran tres segundos y tienen el mismo nivel RMS digital, aunque el volumen percibido puede variar. Solo interviene el volumen general del instrumento.

Los resultados distinguen identificación y preferencia personal. NEURAVIT es un instrumento musical experimental y la prueba no evalúa efectos sobre la salud.
