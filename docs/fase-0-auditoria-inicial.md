# Fase 0 de Haskap Studio

Consulta el [informe de las fases 0 a 2](resultados-fases-0-2.md) para las pruebas y las decisiones posteriores.

Revisión inicial de fuentes y arquitectura, 28 de noviembre de 2026. La matriz enlaza el commit revisado de cada repositorio. Las clasificaciones son decisiones preliminares de integración. Las licencias por archivo, submódulos, backends, recursos y cadena de distribución se verifican al elegir un componente concreto.

| Repositorio | Rama y revisión | Hallazgo inicial | Uso y costo de integración |
| --- | --- | --- | --- |
| [storytold/soundcraft](https://github.com/storytold/soundcraft/tree/ab682bf54e63c5a42c0ee2950a796d9710d7f0c8) | `main` · `ab682bf54e63` | Separación modelo, DSP, motor, reproducción y UI en un workspace Rust. MIT/Apache-2.0 en el manifiesto raíz. | Referencia arquitectónica. Una adaptación puntual tendría que justificar ABI C, dependencias transitivas, propiedad de búferes y costo de mantenimiento. |
| [ItsAlphaNeon/Lemon-Studio](https://github.com/ItsAlphaNeon/Lemon-Studio/tree/0aa419ce881558fa51522e517de4db35b284f84d) | `main` · `0aa419ce8815` | Workspace Rust con modelo, motor, DSP, sesión, anfitrión de plugins e importación FLP. GPL-3.0-or-later en el manifiesto. | Referencia de flujo para Channel Rack, Piano Roll, patrones y Drum Sampler. Alto costo de adaptar código y formatos al modelo propio. |
| [audacity/audacity](https://github.com/audacity/audacity/tree/cfc1f6a514998159109e844b11486d27e3cdd339) | `master` · `cfc1f6a51499` | CMake en la rama de Audacity 4 distingue Muse Framework y el árbol au3. | Referencia para edición, formas de onda, espectrogramas y restauración. Comparar una versión estable etiquetada con la rama de desarrollo antes de recomendar componentes. |
| [LMMS/lmms](https://github.com/LMMS/lmms/tree/0c8c130dfda8d7437cb83d284239fb558c800392) | `master` · `0c8c130dfda8` | CMake y organización de plugins en una aplicación C++/Qt. Licencia GPL en el repositorio. | Referencia para separar secuenciador, vistas y catálogo de traducción. Mantener el modelo musical propio. |
| [Ardour/ardour](https://github.com/Ardour/ardour/tree/004f398107321d5d8107c8f57a439f403b74812d) | `master` · `004f39810732` | Configuración Waf y separación de bibliotecas en el árbol de código. | Referencia para sesiones, grabación, buses, sincronización y compensación de latencia. Aislar un módulo sería una tarea de integración independiente. |
| [juce-framework/JUCE](https://github.com/juce-framework/JUCE/tree/654bdbc7a9db0dae90849b44abe91f339e9f0768) | `master` · `654bdbc7a9db` | Framework C++ con módulos de audio y plugins. AGPLv3 o licencia comercial en el commit revisado. | Candidato condicionado. Medir costo de usar módulos concretos con Qt y revisar las condiciones de la versión exacta antes de adoptar. |
| [Tracktion/tracktion_engine](https://github.com/Tracktion/tracktion_engine/tree/691df2a80294ac331a3e09c0a4b6db1d53ef8d72) | `develop` · `691df2a80294` | Motor disponible como módulo JUCE. GPLv3 o posterior o licencia comercial. | Referencia y candidato condicionado. Comparar con motor propio y SoundCraft bajo la misma carga. Mayor acoplamiento al modelo de datos y al framework. |
| [PortAudio/portaudio](https://github.com/PortAudio/portaudio/tree/e8138474e338f545361065776a30878022c26106) | `master` · `e8138474e338` | Biblioteca C de E/S de audio. Aviso de licencia permisivo y condiciones de atribución en LICENSE.txt. | Candidato prioritario para un adaptador de dispositivos. Validar activación de backends, negociación de formato y latencia por sistema operativo. Revisar licencias de backends opcionales por separado. |
| [iPlug2/iPlug2](https://github.com/iPlug2/iPlug2/tree/90160e3906e0a3302ec4f813bfa6bffa41a6f46b) | `master` · `90160e3906e0` | Framework C++ para plugins. Licencia principal de estilo zlib y avisos separados para dependencias. | Candidato para empaquetar plugins propios en fases posteriores. Evaluar un adaptador manteniendo DSP propio y separado de su GUI. |
| [free-audio/clap](https://github.com/free-audio/clap/tree/a47f6badb49d948fd009998f28309cdab78979c9) | `main` · `a47f6badb49d` | SDK de plugins CLAP con licencia MIT. | Candidato para la interfaz de plugins. Fijar una versión y conservar atribución cuando se incorpore. Evaluar eventos, extensiones y ciclo de vida en pruebas. |
| [surge-synthesizer/surge](https://github.com/surge-synthesizer/surge/tree/223f049075bb40feeb2b53554979938b9e2437b3) | `main` · `223f049075bb` | Sintetizador híbrido y referencia para modulación y afinación. Archivo de licencia GPLv3. | Referencia de síntesis y plugin externo de prueba. Usar una instalación independiente y revisar por separado la distribución de presets y muestras. |

## Flujos de trabajo de referencia

| Fuente oficial | Flujo a evaluar en Haskap Studio | Fase |
| --- | --- | --- |
| [FL Studio](https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/basics_workflow.htm) | Canal de instrumento → patrón → arreglo → mezclador. Separar el modelo musical del modo de edición. | 2–4 |
| [Lemon Studio](https://getlemonstudio.app/wiki/plugins/instruments/lemon-drum-sampler/) | Asignar muestras y tocar un kit desde el secuenciador. Evaluar capas y rutas por pad. | 5 |
| [REAPER](https://www.reaper.fm/userguide.php) | Referencia seleccionada para organización flexible y rutas de grabación. Revisión detallada del manual pendiente. | 3–4 |
| [Waves CLA Vocals](https://www.waves.com/plugins/cla-vocals) | Cadena vocal de controles directos. Especificar los controles y ensayar algoritmos propios de forma independiente. | 7 |
| [FabFilter](https://www.fabfilter.com/products) | Referencias por familia de EQ, dinámica, limitación y efectos. Matriz por plugin y pruebas auditivas pendientes. | 8 |

## Prototipo previsto para Foundation

Conservar la ventana Qt y el sistema es-MX del PR #1. El núcleo C++23 puede avanzar con un renderizador de bloques estéreo, transporte, nivel maestro y medidores de pico probados con salida a memoria. Definir un adaptador de dispositivos separado del núcleo y probar PortAudio con un tono de prueba y una fuente WAV. Cargar y validar el archivo fuera del callback. Mantener asignaciones, acceso a disco y llamadas de Qt fuera del hilo de audio.

Comparar el núcleo propio, SoundCraft y Tracktion Engine con las mismas muestras, frecuencia, tamaño de bloque y cantidad de pistas. Medir carga y dispersión de tiempos por bloque, memoria, escalamiento y pérdidas de búfer. Registrar compilador, sistema, arquitectura, dispositivos y backends. Antes de habilitar el adaptador como opción predeterminada, verificar sonido y enumeración de dispositivos en hardware real, además de las pruebas automatizadas.

## Estado de verificación

- Revisión documental y lectura selectiva de manifiestos y licencias. Quedan pendientes inspección detallada de DSP y pruebas por repositorio, comparación de versiones estables, benchmarks, prototipo e inventario transitivo.
- Los repositorios de referencia todavía no son dependencias de Haskap Studio. Qt 6 Widgets y LinguistTools ya forman parte de Foundation. Antes de distribuir binarios finales, documentar su modalidad de licencia y los avisos y componentes que acompañarán cada paquete.
- [CI de la base](https://github.com/arcanokuro-art/HASKAP-STUDIO/actions/runs/46102468310) verificó compilación, pruebas y preparación de artefactos en Windows y macOS. En Ubuntu, el ejecutable de Qt no pudo cargar ICU 73. El encargo incluye validar la corrección de CI y distinguir los artefactos de CI de un instalador distribuible.
