# Componentes de terceros en Foundation

| Componente | Uso | Versión y procedencia |
| --- | --- | --- |
| Qt | Core, Gui, Widgets y controles localizados. LinguistTools se usa al compilar. | Qt 6.5 como mínimo, 6.8.3 en CI. Consulta los [avisos por módulo de Qt](https://doc.qt.io/qt-6/licenses-used-in-qt.html) y la [información de licencias](https://www.qt.io/licensing/). |
| PortAudio | Biblioteca C de salida estéreo y enumeración de dispositivos. | [v19.7.0, commit 147dd7225483](https://github.com/PortAudio/portaudio/tree/147dd722548358763a8b649b3e4b41dfffbcfbb6). CMake instala el archivo [LICENSE.txt](https://github.com/PortAudio/portaudio/blob/147dd722548358763a8b649b3e4b41dfffbcfbb6/LICENSE.txt). |
| RtMidi | Entrada MIDI por pasos. | [6.0.0, commit 1e5b49925aa6](https://github.com/thestk/rtmidi/tree/1e5b49925aa60065db52de44c366d446a902547b). Licencia permisiva de estilo MIT, incluida en el directorio de documentación de la instalación. |

La configuración usa ALSA en Linux y los backends disponibles de Windows y macOS. ASIO y JACK están desactivados en esta configuración. La distribución comercial, el inventario transitivo completo por plataforma y la licencia del código de Haskap Studio siguen pendientes de revisión. Los artefactos de CI sirven para QA.

## Fuentes de Qt para los artefactos de CI

Se incluyen bibliotecas dinámicas de Qt Base y el catálogo español de Qt Translations de la versión 6.8.3. Los avisos de ambos módulos acompañan al paquete de CI. Los fuentes de esa revisión están disponibles en [Qt Base 6.8.3](https://github.com/qt/qtbase/tree/c07c2d5a527a644d36e7853d55132ae38921682f), [Qt Translations 6.8.3](https://github.com/qt/qttranslations/tree/abe01d7de31d311db8bc485d4e7e8d0c30493425) y el [archivo oficial de Qt 6.8.3](https://download.qt.io/archive/qt/6.8/6.8.3/submodules/).
