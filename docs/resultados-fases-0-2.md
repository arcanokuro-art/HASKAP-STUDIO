# Foundation y composición inicial

## Fase 0 · revisión y pruebas

La [matriz inicial](fase-0-auditoria-inicial.md) identifica las ramas, los commits y las categorías de reutilización. Se revisaron además estas superficies en las revisiones identificadas allí. PortAudio se evaluó también en la revisión estable v19.7.0 usada para la implementación. El [SBOM de Foundation](sbom-foundation.cdx.json) identifica las dependencias directas fijadas en código y CI.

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
| 1 | 1.283 ms | 2.009 ms |
| 8 | 9.114 ms | 9.916 ms |
| 32 | 38.650 ms | 53.781 ms |

Estos tiempos incluyen síntesis y asignación del búfer en el hilo de preparación. La salida se valida de forma independiente con `bash tests/alsa-output.sh build/audio-test`. Esta prueba capturó 357120 bytes de PCM mediante PortAudio y ALSA en un dispositivo virtual. Quedan pendientes la comparación de los tres motores con el mismo DSP, la revisión de licencias transitivas archivo por archivo y las pruebas físicas de latencia y estabilidad en los tres sistemas operativos.

### Sondas de referencia

Para SoundCraft se ejecutó la [sonda reproducible](../benchmarks/soundcraft-probe.rs) con el mismo número de canales, duración, frecuencia y eventos de nota que el patrón de Haskap. La sonda mide creación, preparación, síntesis y mezcla en memoria. SoundCraft usa su sintetizador sustractivo con envolventes y filtrado. Haskap usa un oscilador sencillo. Los resultados miden estas dos configuraciones y sirven para dimensionar el prototipo. Una evaluación de motores que aísle el costo de la arquitectura necesitará el mismo algoritmo, un tamaño de bloque equivalente y mediciones de latencia y memoria.

| Canales | Mediana SoundCraft | P95 SoundCraft |
| ---: | ---: | ---: |
| 1 | 7.749 ms | 8.187 ms |
| 8 | 58.832 ms | 80.804 ms |
| 32 | 250.258 ms | 291.174 ms |

El pico RSS observado mediante `/proc/<pid>/status` fue 3620 KiB para la sonda Haskap y 3024 KiB para la de SoundCraft. Son procesos de consola, con muestreo cada 10 ms, sin GUI ni salida física. Estos valores incluyen código, asignadores y bibliotecas de cada proceso.

### Comprobaciones de referencia

- SoundCraft, commit `ab682bf54e63`. Con Rust 1.95.0 se ejecutó `cargo test --locked -p soundcraft-dsp --lib`: 50 pruebas aprobadas, incluidas precisión de eventos del sampler, ADSR, paneo, true peak y resampling.
- Lemon Studio, commit `0aa419ce8815`. Con Rust 1.95.0 y el directorio de encabezados de GCC indicado a bindgen, se ejecutó `cargo test --locked -p os-dsp --lib`: 53 pruebas aprobadas. Cubren paneo, filtros, afinación, estiramiento y remuestreo.
- Tracktion Engine, commit `691df2a80294`, con su submódulo JUCE `7ff644f65d7d`. Se compiló y ejecutó el target `Benchmarks` en Release. Terminó con código 0, 225 casos completados y 37 mediciones de procesamiento. Para compilar en este entorno se prepararon las dependencias de Linux fuera del sistema, se usó un solo proceso y se conservaron como advertencias los diagnósticos de ALSA en la unidad de dispositivos de JUCE. Se omitieron las credenciales de publicación, por lo que los resultados permanecieron locales.
- [Manual oficial de REAPER 7.86](https://dlx.reaper.fm/userguide/ReaperUserGuide786c.pdf), secciones 2.23, 2.27 y 12.7. Se verificaron la matriz de rutas, el acoplamiento de paneles y el administrador de pistas. El acoplamiento inspiró el uso de docks nativos de Qt.

En el benchmark oficial RackMixBus de Tracktion, el grafo de 1062 nodos reportó 1.7 MB. A 96 kHz, con bloques de 128 tramas y 15000 bloques, un caso monohilo promedió 105 µs por bloque y el caso multihilo `lock-free, realTime` promedió 163 µs. La duración del audio simulado fue de 20 segundos. Los tiempos de Tracktion corresponden a un grafo de mezcla con plugins y no se usan para comparar directamente su costo con el de los sintetizadores de las sondas Haskap y SoundCraft.

### Correspondencias funcionales

| Referencia | Contrato de producto para Haskap |
| --- | --- |
| [FL Studio](https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/basics_workflow.htm) | Compartir eventos entre Channel Rack, Piano Roll y arreglo. La secuencia lineal y los buses se incorporan en las Fases 3 y 4. |
| [Lemon Drum Sampler](https://getlemonstudio.app/wiki/plugins/instruments/lemon-drum-sampler/) | Separar pad, muestra y capa de velocidad. El manual documenta afinación, grupos de corte y reproducción de capas de kits existentes. La creación de capas en su interfaz tiene una limitación documentada. |
| [REAPER](https://dlx.reaper.fm/userguide/ReaperUserGuide786c.pdf) | Acoplar paneles y organizar sesiones sin fijar su posición de forma permanente. La matriz de rutas inspira la Fase 4. |
| [Waves CLA Vocals](https://assets.wavescdn.com/pdf/plugins/cla-vocals.pdf) | Inspiración para los controles de nivel, graves, agudos, compresión, reverb, delay y separación estéreo. El ecualizador de medios, el de-esser, la puerta y la corrección de tono son ampliaciones de Haskap. |
| [FabFilter](https://www.fabfilter.com/products) | Verificados Pro-Q 4, Pro-C 3, Pro-L 2, Pro-R 2, Pro-MB, Pro-DS, Pro-G, Saturn 2, Timeless 3, Volcano 3, Twin 3, One, Simplon y Micro como referencias de su categoría. Sirven para delimitar la futura suite nativa. |

## Fase 1 · Foundation

El motor C++ genera el tono, lee WAV, renderiza patrones y entrega PCM estéreo a una interfaz de salida separada. El callback entrega las tramas preparadas, aplica ganancia maestra, mide el pico y cuenta interrupciones sin asignaciones, acceso a disco ni llamadas de Qt. La lista de dispositivos se obtiene de PortAudio. WAV mono se duplica a estéreo. La conversión de frecuencias inicial usa interpolación lineal.

La interfaz Qt conserva es-MX desde el primer arranque e incorpora transporte, BPM, compás, selector de dispositivo, paneles acoplables, biblioteca, vista previa del patrón y forma de onda, y Mezclador con volumen y pico reales. El formato JSON v1 guarda los patrones y una referencia relativa al WAV. La escritura usa un archivo temporal y un reemplazo atómico mediante Qt. La grabación y el arreglo lineal multipista corresponden a la Fase 3. El backend está limitado a salida estéreo en esta fase. Los paquetes de CI son para pruebas y los instaladores comerciales siguen pendientes.

## Fase 2 · composición inicial

Channel Rack y Piano Roll utilizan los mismos eventos y el mismo renderizador. Hay patrones y canales múltiples, cuatro timbres sintetizados, pasos, velocidad, duración, volumen, panorama, mute, solo, swing, probabilidad por canal y por nota, notas fantasma, selección, transposición, duplicación y borrado, portapapeles, ciclos rítmicos de longitud independiente, acordes y arpegios iniciales, variación de tiempo y velocidad, guías de escala, cuantización de la selección, zoom y deshacer/rehacer. La importación MIDI admite archivos SMF 0 y 1 de hasta cuatro pulsos y cuantiza notas a semicorcheas. La exportación escribe SMF 0 del canal activo.

El editor usa 16 divisiones por compás. Se prepara un búfer al iniciar la reproducción y se repite en bucle. Reiniciar la reproducción aplica las ediciones de patrón, tempo o compás. La entrada RtMidi permite capturar notas en el paso seleccionado. Quedan pendientes la grabación MIDI en tiempo real, automatización, MPE, polirritmos con ciclos que atraviesen el límite del compás, edición microtonal, afinaciones detalladas y los modos lineal e híbrido.

## Verificación

- `audio-core` comprueba WAV válido y truncado, conversión de frecuencia, paneo, probabilidad por canal y nota, desplazamiento temporal, compás e intercambio MIDI.
- `localization` verifica el primer inicio es-MX, el cambio de idioma, la persistencia, edición compartida entre paneles, guardado y reapertura y deshacer/rehacer.
- [GitHub Actions #17](https://github.com/arcanokuro-art/HASKAP-STUDIO/actions/runs/46161518959) compiló, probó y preparó artefactos de Windows, Ubuntu y macOS. La prueba adicional de Ubuntu utiliza la salida virtual ALSA. Se descargó y abrió el paquete Linux en Xvfb con las bibliotecas Qt del propio paquete. La importación de un WAV PCM mono de 32 kHz seguida de Reproducir produjo 180480 bytes PCM en la salida virtual. Al repetir con el volumen maestro al 0 %, el archivo capturado quedó en silencio. Las pruebas de audio y MIDI en hardware físico y las compilaciones ARM64 adicionales requieren infraestructura de prueba específica.
