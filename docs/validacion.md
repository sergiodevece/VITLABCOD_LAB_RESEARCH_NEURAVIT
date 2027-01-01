# Validación de NEURAVIT Polar 01.7

[Proyecto](../README.md) · [Motor](motor.md) · [Guía](guia.md) · [Tomas](../audio/README.md)

**Referencia congelada el 1 de enero de 2027.** El instrumento aprobado por Serx se conserva íntegro en [NEURAVIT-Polar-UI01.html](../NEURAVIT-Polar-UI01.html), de 574.083 bytes. La aprobación corresponde a la escucha del instrumento web. El archivo, los ensayos y los ejemplos forman una referencia para comparar futuras revisiones.

**SHA-256 del HTML**

```text
f4109ed6e34bd64278303642f91db425efe508b7c9df79f507ae72e3e2a2ed01
```

## Resultados de la congelación

| Ensayo | Resultado | Evidencia |
| --- | --- | --- |
| Reconocimiento de acordes | 5.520 casos con 12 fundamentales, inversiones, duplicados, tríadas y cuatro tipos de séptima | [DSP](../evidence/dsp.txt) |
| Notas sueltas | 540.000 sorteos en 60.000 ciclos a partir de 264, 432 y 528 Hz. Nueve proporciones por ciclo sin repetición consecutiva | [DSP](../evidence/dsp.txt) |
| Reloj, rotación y parada | Respuestas de acorde a 1/1, cambios de tempo de 72 a 120, 240 y 30 BPM, 16 capas y STOP | [DSP](../evidence/dsp.txt) |
| Delay | 12 combinaciones de 44,1, 48 y 96 kHz con 30, 72, 120 y 240 BPM. Alternancia izquierda/derecha y factor 0,59 | [DSP](../evidence/dsp.txt) |
| Navegador | 5 escenarios en Chromium y los mismos 5 en WebKit. Pasaron los 10 | [Navegadores](../evidence/browser.txt) |
| Render estéreo de 01.7 | Una pulsación de Do4, nueve respuestas, parada en 0:35 y 25 segundos de caída | [Una nota](../evidence/una-nota.txt) |
| Conservación de audio | 8 de 8 archivos FLAC reconstruyen exactamente el WAV de referencia, incluida la cabecera | [Audio](../evidence/audio.txt) y [huellas WAV](../evidence/WAV-SHA256.txt) |

### Cambio de reverb de 01.6 a 01.7

La [comparación A/B](../audio/NEURAVIT-Arpegio-AB.flac) aísla el arpegiador a 72 BPM. Se usaron el mismo sorteo, el mismo patrón, la misma ganancia y el mismo instante de STOP. Se excluyeron las capas sostenidas y las respuestas a 1/1. La toma se exportó con un único ajuste de nivel para ambas secciones.

El ensayo de desarrollo midió el retorno estéreo entre los segundos 1 y 6, restando la señal directa y su delay antes del filtro de BLOOM. Las cifras reflejan la salida del conjunto de reverberaciones en esa interpretación, incluidos los cambios de delay.

| Espacio | Retorno 01.6, dBFS RMS | Retorno 01.7, dBFS RMS | Diferencia |
| --- | ---: | ---: | ---: |
| 0 % | −37,54 | −33,35 | +4,19 dB |
| 44 % | −37,47 | −31,00 | +6,46 dB |
| 100 % | −35,75 | −27,23 | +8,52 dB |

Son medidas del retorno aislado de esa prueba. El aumento del nivel total de la mezcla depende de la interpretación. La parte B comienza en 0:16. El HTML archivado contiene la 01.7. Para repetir la medición diferencial de desarrollo también se necesitaría la 01.6.

## Cómo repetir los ensayos

Ejecuta los comandos desde la raíz de la copia local. Para tocar el sintetizador basta con el HTML. Las herramientas de esta sección se usan para la validación.

### Integridad y motor

En macOS, comprueba los ficheros con `shasum -a 256 -c SHA256SUMS`. En GNU/Linux usa `sha256sum -c SHA256SUMS`. El [manifiesto](../SHA256SUMS) cubre los demás archivos versionados.

```sh
node tests/dsp.cjs
```

El ensayo con Node 24.24.0 lee el HTML, valida su huella y ejecuta el código de los motores extraído del archivo. Usa una secuencia controlada para comprobar el arpegio. El instrumento normal conserva sus propios sorteos.

### Interfaz, MIDI y audio real de navegador

Entorno de referencia con Python 3.12.16 y Playwright 1.62.0. La preparación inicial descarga los navegadores. Las pruebas abren el archivo local y comprueban que no se solicitan recursos HTTP externos.

```sh
python3 -m venv .venv
source .venv/bin/activate
python -m pip install playwright==1.62.0
python -m playwright install chromium webkit
python tests/browser.py --browser both
python tests/una_nota.py toma.wav
```

También se puede usar `--browser chromium` o `--browser webkit`. Si ya hay navegadores compatibles, se admiten las variables `CHROMIUM_EXECUTABLE` y `WEBKIT_EXECUTABLE`. Usa Python con aserciones habilitadas. El ensayo de render crea un WAV nuevo, que variará musicalmente entre ejecuciones.

### Audio archivado

```sh
python3 tests/audio.py
python3 tests/audio.py --wav wav
```

Ambas variantes requieren FFmpeg en el PATH. La primera decodifica y compara en memoria. La segunda conserva también los archivos WAV, útiles para importar las pistas en un DAW.

## Alcance de las pruebas

- Los eventos MIDI, el tacto y los votos ABX se simularon. El ensayo verifica seis pares, sus doce muestras y el flujo de voto. No aporta resultados de oyentes.
- La escucha del autor es una valoración musical. La prueba ABX mide identificación y preferencia en una sesión. Ninguna de las dos permite deducir efectos sobre la salud.
- WebKit se probó mediante Playwright. Quedan fuera de esta matriz los controladores MIDI físicos, las interfaces de sonido, las interrupciones del sistema y la carga sostenida de cada dispositivo.
- La versión congelada es un instrumento Web Audio. Los formatos AU, VST3 y la ejecución dentro de un DAW quedan fuera de esta entrega.
