# Haskap Studio

Estación de trabajo de audio digital de Zaskar Startup. Foundation incluye la ventana acoplable, reproducción WAV, transporte, edición de patrones e intercambio MIDI básico.

Requisitos de compilación: CMake 3.21, compilador con C++23 y Qt 6.5 o posterior con Widgets, LinguistTools y los catálogos de traducción de Qt. En Debian 13 se pueden instalar con `cmake g++ git libasound2-dev qt6-base-dev qt6-tools-dev qt6-translations-l10n`.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
cmake --install build --prefix "$PWD/build/instalacion"
```

- [Guía rápida](docs/guia-rapida.es-MX.md)
- [Mantenimiento de traducciones](docs/internacionalizacion.md)

CMake descarga las revisiones fijadas de PortAudio y RtMidi. Usa `-DHASKAP_DEPLOY_QT=ON` para preparar un artefacto de pruebas con las bibliotecas Qt.

- [Componentes de terceros](THIRD_PARTY_NOTICES.md)
- [Auditoría de referencias](docs/fase-0-auditoria-inicial.md)
