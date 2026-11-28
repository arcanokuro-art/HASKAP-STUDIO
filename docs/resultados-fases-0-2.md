# Foundation y composición inicial

## Fase 0 · revisión y pruebas

La [matriz inicial](fase-0-auditoria-inicial.md) identifica las ramas, los commits y las categorías de reutilización. Se revisaron además estas superficies en las revisiones identificadas allí. PortAudio se evaluó también en la revisión estable v19.7.0 usada para la implementación.

| Referencia | Superficies inspeccionadas | Decisión |
| --- | --- | --- |
| SoundCraft | `docs/architecture.md`, lockfile y manifiestos de `engine` y `dsp`. El motor de comandos y el DSP son crates diferentes. | Referencia de modularidad. Un puente Rust/C requeriría acordar el ciclo de vida y la propiedad de los búferes y medirlo. |
| Lemon Studio | Manifiestos de `os-engine`, `os-dsp` y `lemon-drum-sampler`. Hay fronteras entre carga y render, DSP reutilizable y plugin CLAP/VST3. | Estudiar flujos; usar el modelo propio de patrones. |
| Audacity | README, CMake y licencia. La rama de Audacity 4 incorpora Muse Framework y conserva código `au3`. El [tag 3.7.9](https://github.com/audacity/audacity/tree/86d74c770974b25188ca2f23bcce47c1181bd08a) documenta CMake y Conan 2 y el árbol de desarrollo de Audacity 4 organiza el nuevo front-end sobre Muse Framework. La distribución se identifica como GPLv3 y algunos archivos tienen términos distintos. | Referencia de edición y restauración. Fijar el archivo y la versión antes de evaluar una adaptación. |
| LMMS | Motor de audio C++, fuentes y preparación de plugins mediante CMake, licencia GPL de la distribución. | Referencia para separar el estado del secuenciador, la interfaz y el renderizado. |
| Ardour | `wscript`, código de proceso de sesión y rutas de audio en `libs/ardour`. | Referencia para grabación, rutas, buses, pruebas de sincronización y latencia. |
| JUCE | Declaraciones de módulos de DSP y dispositivos y términos de licencia. | Candidato condicionado a una necesidad concreta que justifique adoptar un segundo framework. |
| Tracktion Engine | CMake, puntos de entrada del módulo y submódulo JUCE. | Referencia para la organización de proyectos y grafos; la integración completa cambiaría el control del motor, la base técnica y la distribución. |
| PortAudio | `portaudio.h`, `pa_front.c`, CMake, implementación ALSA y licencia v19.7.0. | Adoptado exclusivamente como backend de salida. El formato de proyecto y el renderizador pertenecen a Haskap. |
| iPlug2 | Interfaces de procesamiento y API, licencia principal y lista de dependencias. | Candidato para adaptar plugins propios de forma separada del DSP. |
| CLAP | Licencia y cabeceras de plugin, eventos y procesamiento. | Referencia para el futuro adaptador de plugins y su contrato de eventos. |
| Surge XT | Código de sintetizador y almacenamiento, CMake y licencia GPLv3. | Referencia de síntesis y candidato como plugin instalado independientemente para pruebas futuras. |

En el prototipo propio se midió el tiempo de render de un patrón completo de dos segundos, a 48 kHz, 120 BPM, con cuatro notas por canal y 20 iteraciones medidas tras una de calentamiento. Prueba reproducible en Release con `audio-test --benchmark`. GNU C++ 14.2 en Linux x86-64, CPU AMD EPYC 9V74, en el entorno de trabajo compartido.

| Canales | Mediana | Percentil 95 |
| ---: | ---: | ---: |
| 1 | 1.167 ms | 1.562 ms |
| 8 | 10.547 ms | 13.154 ms |
| 32 | 47.109 ms | 53.519 ms |

Estos tiempos incluyen síntesis y asignación del búfer en el hilo de preparación. La salida se valida de forma independiente con `bash tests/alsa-output.sh build/audio-test`. Esta prueba capturó 357120 bytes de PCM mediante PortAudio y ALSA en un dispositivo virtual. Quedan pendientes la ejecución de los otros motores con la misma carga, la revisión de licencias transitivas archivo por archivo y las pruebas físicas de latencia y estabilidad en los tres sistemas operativos.

### Comprobaciones de referencia

- SoundCraft, commit `ab682bf54e63`. Con Rust 1.95.0 se ejecutó `cargo test --locked -p soundcraft-dsp --lib`: 50 pruebas aprobadas, incluidas precisión de eventos del sampler, ADSR, paneo, true peak y resampling. El tiempo de esta suite corresponde a una carga diferente del renderizador de Haskap.
- Tracktion Engine, commit `691df2a80294`, con su submódulo JUCE `7ff644f65d7d`. Se revisó el target `Benchmarks` y el flujo que lo ejecuta en CI. La primera configuración local se detuvo al compilar `juceaide` por falta de encabezados FreeType y otras dependencias de desarrollo de Linux.
- [Manual oficial de REAPER 7.86](https://dlx.reaper.fm/userguide/ReaperUserGuide786c.pdf), secciones 2.23, 2.27 y 12.7. Se verificaron la matriz de rutas, el acoplamiento de paneles y el administrador de pistas. El acoplamiento inspiró el uso de docks nativos de Qt.

## Fase 1 · Foundation

El motor C++ genera el tono, lee WAV, renderiza patrones y entrega PCM estéreo a una interfaz de salida separada. El callback entrega las tramas preparadas, aplica ganancia maestra, mide el pico y cuenta interrupciones sin asignaciones, acceso a disco ni llamadas de Qt. La lista de dispositivos se obtiene de PortAudio. WAV mono se duplica a estéreo. La conversión de frecuencias inicial usa interpolación lineal.

La interfaz Qt conserva es-MX desde el primer arranque e incorpora transporte, BPM, compás, selector de dispositivo, paneles acoplables, biblioteca, vista previa del patrón y forma de onda, y Mezclador con volumen y pico reales. El formato JSON v1 guarda los patrones y una referencia relativa al WAV. La escritura usa un archivo temporal y un reemplazo atómico mediante Qt. La grabación y el arreglo lineal multipista corresponden a la Fase 3. El backend está limitado a salida estéreo en esta fase. Los paquetes de CI son para pruebas y los instaladores comerciales siguen pendientes.

## Fase 2 · composición inicial

Channel Rack y Piano Roll utilizan los mismos eventos y el mismo renderizador. Hay patrones y canales múltiples, cuatro timbres sintetizados, pasos, velocidad, duración, volumen, panorama, mute, solo, swing, probabilidad por canal y por nota, notas fantasma, selección, transposición, duplicación y borrado, portapapeles, ciclos rítmicos de longitud independiente, acordes y arpegios iniciales, variación de tiempo y velocidad, guías de escala, cuantización de la selección, zoom y deshacer/rehacer. La importación MIDI admite archivos SMF 0 y 1 de hasta cuatro pulsos y cuantiza notas a semicorcheas. La exportación escribe SMF 0 del canal activo.

El editor usa 16 divisiones por compás. Se prepara un búfer al iniciar la reproducción y se repite en bucle. Reiniciar la reproducción aplica las ediciones de patrón, tempo o compás. La entrada RtMidi permite capturar notas en el paso seleccionado. Quedan pendientes la grabación MIDI en tiempo real, automatización, MPE, polirritmos con ciclos que atraviesen el límite del compás, edición microtonal, afinaciones detalladas y los modos lineal e híbrido.

## Verificación

- `audio-core` comprueba WAV válido y truncado, conversión de frecuencia, paneo, probabilidad e intercambio MIDI.
- `localization` verifica el primer inicio es-MX, el cambio de idioma, la persistencia, edición compartida entre paneles, guardado y reapertura y deshacer/rehacer.
- GitHub Actions compila, prueba y prepara artefactos de Windows, Linux y macOS en el PR de Foundation. La prueba adicional de Linux utiliza la salida virtual ALSA.
