# NEURAVIT · Sesiones de escucha

[Volver al proyecto](../README.md) · [Guía del músico](../docs/guia.md)

Ocho tomas en FLAC estéreo sin pérdida, 48 kHz y 24 bits. Duración total de 6 min 44 s. Abre una pista y usa **Download raw file** para guardarla. Las tomas históricas conservan el sonido de la etapa en la que se hicieron. Cada escucha tiene su propio nivel de reproducción.

## Polar 01.7

| Pista | Duración | Qué escuchar |
| --- | --- | --- |
| [Una nota](NEURAVIT-Polar-01.7-Una-nota.flac) | 1:00 | Preset 11, Espacio al 100 %. Se suelta Do4 en 0:02. Una capa, nueve respuestas a 1/1 y STOP en 0:35. El resto es la cola. |
| [Arpegio A/B](NEURAVIT-Arpegio-AB.flac) | 0:46 | Arpegiador aislado con la misma secuencia y el mismo ajuste de ganancia. A en 0:00 es la 01.6. B en 0:16 es la 01.7. Compara los finales a partir de 0:06,25 y 0:22,25. |

En **Una nota**, la tecla K parte de Do4, unos 256,87 Hz con La4 a 432 Hz. Los valores que salieron del sorteo fueron 285, 528, 963, 174, 396, 639, 852, 741 y 417. Cada valor se divide por 528 y se multiplica por la frecuencia de Do4. La [prueba de renderizado](../tests/una_nota.py) permite grabar otra interpretación. El orden variará.

## Del primer espacio al modo Solfeggio

| Versión | Pista | Duración | Momento de interés |
| --- | --- | --- | --- |
| 01.1 | [Espacio · Bruma de sal](NEURAVIT-Espacio-Bruma-de-sal.flac) | 0:32 | Espacio al 0 % en 0:00, al 65 % en 0:05 y al 100 % en 0:14. |
| 01.2 | [BLOOM infinito](NEURAVIT-Bloom-Infinito.flac) | 1:16 | Se suelta el acorde en 0:02,5. Sigue sonando pasado el minuto y se detiene en 1:14. |
| 01.3 | [Capas](NEURAVIT-Bloom-Capas.flac) | 0:51 | El segundo acorde se incorpora en 0:12. El filtro cierra entre 0:20 y 0:25 y abre entre 0:28 y 0:34. |
| 01.4 | [PAN](NEURAVIT-Bloom-Pan.flac) | 0:46 | El ciclo estéreo pasa de 1/1 a 1/32. Espacio sube al máximo antes de STOP en 0:35,5. |
| 01.5 | [Respuestas a 1/1](NEURAVIT-Bloom-1-1.flac) | 0:47 | Do mayor y Sol menor séptima en inversión. Al soltar el segundo acorde en 0:17, las respuestas quedan separadas por medio compás. |
| 01.6 | [Solfeggio](NEURAVIT-Bloom-Solfeggio.flac) | 0:46 | Una pulsación del pad de 528 Hz. La primera respuesta llega hacia 0:05,33 y la novena en 0:32. |

## Recuperar los WAV

El siguiente comando se ejecuta desde la raíz del proyecto y requiere Python 3 y FFmpeg.

```sh
python3 tests/audio.py --wav wav
```

El comando decodifica cada FLAC con su resolución original y escribe un WAV PCM estéreo de 24 bits en la carpeta `wav`. Comprueba los bytes del archivo completo, incluida la cabecera, frente a las [huellas de los másteres](../evidence/WAV-SHA256.txt). Si ya hay un archivo de contenido distinto, se detiene sin reemplazarlo. Omite `--wav wav` para verificar en memoria.

La conversión recupera las ocho tomas archivadas de forma exacta. Tocar el instrumento de nuevo produce otras variaciones.
