# N01 · Cuaderno de pruebas

Las pruebas parten del [motor y panel de N01](https://github.com/sergiodevece/VITLABCOD_LAB_RESEARCH_NEURAVIT/tree/97aa675bb21f66242e07e69ba189469bd90d5f74/native). Los cambios posteriores de esta entrega añaden pruebas, imágenes y documentación.

| Ámbito | Comprobación | Resultado |
|---|---|---|
| C++17 | 20 combinaciones de tempo y muestreo, 20 000 eventos aleatorios, 32 capturas de ocho teclas, límite de 16 capas, Deshacer y Sustituir | [Correcto](evidence/DSP-Linux.txt) |
| Espacio y cola | Salida estéreo, caída después de STOP y silencio tras el reinicio a 44,1, 48 y 96 kHz | [Correcto](evidence/DSP-Linux.txt) |
| Interfaz en Linux | Los 14 programas, 25 teclas por programa, 9 pads en Nueve luces, BLOOM y cambio de Brillo | [Correcto](evidence/Editor-Linux.txt) |
| VST3 de Linux | Anfitrión Pedalboard, MIDI, afinación, estado y cola | [Correcto](evidence/VST3-Linux.txt) |
| VST3 de Windows x64 | Visual Studio 2022, carga de la copia autónoma del módulo PE, MIDI, afinación, recuperación del estado y cola | [Correcto](evidence/Windows-x64.txt) |
| AU de macOS | auval, tipo aumu, subtipo NrvP, fabricante Vtlc | [AU VALIDATION SUCCEEDED](evidence/macOS.txt) |
| VST3 de macOS | Identificación, afinación, estado, BLOOM y STOP en Pedalboard | [Correcto](evidence/macOS.txt) |

## macOS

[Compilación y validación en macOS 26](https://github.com/sergiodevece/VITLABCOD_LAB_RESEARCH_NEURAVIT/actions/runs/53302632340/job/165071693933). Los dos módulos contienen código arm64 y x86_64. Se verificaron ambas arquitecturas con lipo y las firmas ad hoc con codesign. La ejecución se hizo en Apple Silicon. Falta la escucha en un Mac Intel físico y en Logic Pro. No se ha utilizado un certificado Developer ID ni se ha enviado el paquete a notarizar.

## Windows

[Compilación de referencia](https://github.com/sergiodevece/VITLABCOD_LAB_RESEARCH_NEURAVIT/actions/runs/53301613229/job/165068492830) y [prueba del binario exacto](https://github.com/sergiodevece/VITLABCOD_LAB_RESEARCH_NEURAVIT/actions/runs/53302226736/job/165070413728).

En Windows Server 2022, Pedalboard 0.9.26 rechazó la ruta de carpeta del paquete generado por CMake. En la segunda pasada, con el mismo SHA-256, cargó tanto el archivo interior como una copia suelta. El ZIP de pruebas para Windows contiene únicamente esta última variante, junto con instrucciones y avisos. Al compilar por tu cuenta, el archivo está en `NEURAVIT.vst3/Contents/x86_64-win/NEURAVIT.vst3`.

## Escucha de control

[host.py](host.py) carga un VST3 real. Comprueba el La4 de 432 Hz a 44,1, 48 y 96 kHz con bloques de 64, 256 y 1024 muestras respectivamente. Para la toma larga configura directamente los parámetros del programa 11, Espacio al 100 % y BLOOM activado. Dispara un único Do central con velocidad 109, lo suelta a los 2 s y desactiva BLOOM a los 35 s. Captura los 25 s finales sin reiniciar el motor. La prueba comprueba que la salida siga sonando al soltar la tecla, que haya diferencia estéreo y que la cola decaiga. Los niveles cambian entre tomas.

La referencia de escucha N01 procede del VST3 en Linux a 48 kHz y 24 bits, sin normalización. El pico fue de −21,64 dBFS. Su SHA-256 es `95c29126b038ef25e0aa2a919b83b8e40ca7e09fc4dfb5be59cde0ff47e08efb`.

## Comparativa de una nota a 72 BPM

Para comparar la versión web con el motor nativo se usa otro render con tempo explícito de 72 BPM y velocidad 0,86. Las respuestas aleatorias cambian. Las dos mitades comparten afinación, gesto, preset y tiempos de liberación y parada. Se aplica una ganancia fija por mitad, común a los dos canales. Se iguala el nivel RMS estéreo entre los segundos 2 y 35 y se ajusta el pico máximo de la comparativa a 0,69. No se recorta la cola.

| Tramo de cada toma | Web 01.7 · desde 0:00 | Motor C++ N01 · desde 1:00 |
|---|---:|---:|
| 2–35 s, captura sostenida | −16,95 dBFS | −16,95 dBFS |
| 35–40 s, primeros cinco segundos tras STOP | −22,15 dBFS | −23,72 dBFS |
| 40–45 s | −40,27 dBFS | −43,38 dBFS |
| 45–50 s | −57,65 dBFS | −61,63 dBFS |
| 50–55 s | −76,70 dBFS | −79,84 dBFS |
| 55–60 s | −95,18 dBFS | −98,53 dBFS |

En esta pareja concreta, el final de la segunda toma tiene algo menos de nivel. La tabla describe una escucha y no mide una diferencia constante entre los dos motores. El origen A es la [toma congelada](../../audio/NEURAVIT-Polar-01.7-Una-nota.flac) y B sale del mismo motor C++ que integran los plugins, con semilla de prueba 1707. El WAV A/B dura 120 s, a 48 kHz y 24 bits. Véase [registro de las nueve respuestas y huella de esta toma](evidence/Una-nota-AB.txt).

Para reproducir el gesto desde la carpeta nativa con GCC, Python, NumPy y FFmpeg, usa las siguientes órdenes.

```sh
g++ -std=c++17 -O2 -ISource qa/Take.cpp -o take
./take toma.f32
python3 qa/match.py ../audio/NEURAVIT-Polar-01.7-Una-nota.flac toma.f32 AB.wav
```

## Reproducción de las pruebas

Desde `native/`, en Linux con las dependencias de desarrollo de JUCE instaladas y CMake con Ninja, ejecuta las órdenes siguientes.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target PolarTests Neuravit_VST3 --parallel 3
ctest --test-dir build --output-on-failure
bash qa/run-editor.sh build
python3 qa/host.py build/Neuravit_artefacts/Release/VST3/NEURAVIT.vst3 --wav toma.wav
```

Para repetir el análisis de memoria y comportamiento indefinido del motor en GCC, usa las siguientes opciones. La comprobación de fugas está desactivada.

```sh
g++ -std=c++17 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all -ISource tests/Core.cpp -o check-dsp
ASAN_OPTIONS=detect_leaks=0 ./check-dsp
```

## Validación de estudio pendiente

El recorrido automatizado de la interfaz se hizo fuera de pantalla en Linux. Quedan la escucha comparada con la versión web, el controlador MIDI físico, las pantallas de alta densidad y el guardado y reapertura de una sesión real en Logic Pro y en los DAW de Windows. Comprueba especialmente la continuidad del volumen al soltar, el movimiento del filtro sobre las capas y el último eco tras STOP.
