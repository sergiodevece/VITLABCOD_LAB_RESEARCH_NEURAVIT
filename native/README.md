# NEURAVIT Polar · N01

**VITLABCOD** · Instrumento polifónico y generativo para pistas MIDI. Esta primera versión nativa parte de la [01.7 web congelada](https://github.com/sergiodevece/VITLABCOD_LAB_RESEARCH_NEURAVIT/tree/freeze/polar-01.7). El panel y el motor de audio se ejecutan en C++17 con JUCE. Las referencias de frecuencia son materiales de exploración musical.

![Panel Polar con Bruma de sal y BLOOM en marcha](qa/Panel-N01.png)

## Una nota

1. Pon el proyecto a **72 BPM** y abre **11 · Bruma de sal** desde el selector del panel. Empieza a volumen bajo.
2. Sube **Espacio** al 100 % y activa **BLOOM**. Toca el do central (MIDI 60) durante dos segundos y suéltalo.
3. Espera cuatro pulsos para oír la primera respuesta. Cierra suavemente el filtro de BLOOM. Mueve **PAN** para cambiar la velocidad del arpegio entre 1/1 y 1/32.
4. Toca una tríada y suelta todas las notas. La nueva capa convive con la primera. **Deshacer** retira la más reciente cuando hay al menos dos. **Sustituir** prepara el relevo de todas las capas con la siguiente captura.
5. Pulsa **STOP BLOOM** y deja correr el audio. **PANIC** vacía también los ecos y la reverb.

La sesión recuerda los ajustes y el programa. Las capas, las colas y las decisiones aleatorias pertenecen a cada interpretación. **Graba la salida estéreo** si quieres volver a escucharla exactamente igual. El DAW ha de mantener activo el procesamiento de la pista. Un reinicio del motor de audio vacía las voces.

## Instalar

| Sistema | Instrumento | Destino |
|---|---|---|
| macOS · Logic Pro | `NEURAVIT.component` | `~/Library/Audio/Plug-Ins/Components/` |
| macOS · VST3 | `NEURAVIT.vst3` | `~/Library/Audio/Plug-Ins/VST3/` |
| Windows x64 | `NEURAVIT.vst3` | `C:\Program Files\Common Files\VST3\` |

Cierra el DAW antes de copiar los archivos. Vuelve a explorar los instrumentos y busca **VITLABCOD → NEURAVIT**. Instala solo una copia por formato. En Windows, usa el archivo suelto del ZIP de estudio. En macOS conserva ambos paquetes completos. En el Mac los dos paquetes son universales, con firma ad hoc y sin notarización de Apple. El sistema puede impedir la carga de binarios descargados. También puedes compilar en tu equipo.

## Qué pasa al soltar

- Cada capa conserva las fases de las voces de entrada y su propio contador de cuatro pulsos. Se mantienen las 16 capturas más recientes, sin límite de tiempo mientras el motor esté activo.
- Una tecla usa las nueve proporciones de Solfeggio respecto a 528. Una tríada se transporta entera por terceras, quintas, séptimas y octavas. Si tocas la séptima se respeta la que hayas elegido.
- El arpegiador recorre cuatro octavas en corcheas. PAN mueve exclusivamente el arpegio. El delay estéreo a 3/8 devuelve un 59 % y alimenta el campo largo con 83 ms de predelay.
- Los 14 presets de fábrica se eligen desde el panel. El preset 05 añade [nueve pads de frecuencia fija](qa/Nueve-luces-N01.png). Hay ocho voces manuales, Hold, pedal CC64 y entrada MIDI del anfitrión.
- Los 16 parámetros automatizables incluyen afinación, forma de onda, velocidad y profundidad AM, doble, espacio, movimiento, PAN, filtro, nivel, volumen, ataque, release, brillo, Hold y BLOOM. El tempo sigue al proyecto entre 30 y 240 BPM, con 72 BPM si el DAW no lo comunica.

## Diferencias de la edición nativa

La edición web usa convolución. N01 usa seis redes de retardos con realimentación para aproximar las salas de 2,7, 5,8 y 13,2 s. La fase, la difusión, el limitador y el color de la cola pueden variar. El motor calcula tablas con límite de armónicos y usa su propio generador pseudoaleatorio. La comparación ABX y los atajos alfabéticos siguen disponibles en el HTML original.

El selector interno es la referencia para cambiar de preset. En la prueba automatizada con Pedalboard, cambiar el parámetro externo Program por sí solo no actualizó de forma fiable los demás controles. Usa el nombre del preset o las flechas del panel. La prueba de audio configura los parámetros de Bruma de sal directamente.

## Compilar

CMake 3.22 o superior descarga JUCE 8.0.12 y comprueba su SHA-256. Ejecuta las órdenes desde este directorio. Se puede usar una copia local con `-DFETCHCONTENT_SOURCE_DIR_JUCE=/ruta/a/JUCE`.

### macOS con Xcode

```sh
cmake -S . -B build -G Xcode -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release --target PolarTests Neuravit_AU Neuravit_VST3 --parallel 3
ctest --test-dir build -C Release --output-on-failure
```

Con el AU instalado, ejecuta `auval -v aumu NrvP Vtlc`.

### Windows con Visual Studio 2022 y herramientas de C++

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target PolarTests Neuravit_VST3 --parallel 3
ctest --test-dir build -C Release --output-on-failure
```

Los paquetes quedan en `build/Neuravit_artefacts/Release/`. Las carpetas AU y VST3 corresponden a formatos distintos. El kit de compilación cruzada para MinGW usa JUCE 7.0.12. La entrega de Windows se compila con MSVC.

## Pruebas independientes

```sh
cmake -S . -B check -DNV_ONLY_DSP=ON -DCMAKE_BUILD_TYPE=Release
cmake --build check --config Release
ctest --test-dir check -C Release --output-on-failure
```

En Linux con GCC, Ninja y las dependencias de JUCE, compila el VST3 en Release y ejecuta `bash qa/run-editor.sh build` para renderizar el panel y recorrer los controles sin abrir una ventana. Para procesar MIDI con el VST3 ya compilado en Python 3.12 usa `python -m pip install pedalboard==0.9.26 numpy==2.3.5` y `python qa/host.py RUTA/NEURAVIT.vst3 --wav toma.wav`. En Windows, si el anfitrión espera un archivo, indica la ruta del módulo interior. Cada escucha genera una evolución diferente.

Consulta [pruebas y alcance](qa/README.md). La compilación de referencia se define en [GitHub Actions](../.github/workflows/neuravit.yml).
