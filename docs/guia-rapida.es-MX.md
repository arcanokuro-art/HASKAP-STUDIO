# Guía rápida de Haskap Studio

Abre Haskap Studio. El primer inicio usa español de México aunque el sistema esté en otro idioma. **Configuración → Idioma** permite elegir otros catálogos instalados. La preferencia se guarda.

## Reproducir

1. Selecciona una salida estéreo en la barra de transporte.
2. Pulsa **Tono de prueba** para comprobar la salida. Ajusta **Maestro** en el Mezclador.
3. Usa **Insertar → Importar WAV** y pulsa **Reproducir** con **Audio importado** seleccionado. Usa **Detener** para volver al inicio.

La importación admite WAV mono o estéreo, PCM de 8/16/24/32 bits y flotante de 32 bits. Al abrir un proyecto, conserva el WAV en su ubicación relativa al archivo del proyecto.

## Componer

- Selecciona **Patrón** en el transporte. Configura BPM y compás. Cada patrón tiene 16 divisiones por compás. Pulsa **Reproducir** para escuchar el patrón en bucle. Vuelve a pulsar **Reproducir** para aplicar cambios de notas o tempo.
- En el **Channel Rack**, añade un canal, elige un timbre y pulsa los pasos para activarlos. Selecciona el encabezado de un canal para editarlo en el **Piano Roll**. Haz clic derecho para duplicarlo o moverlo.
- En el **Piano Roll**, elige Lápiz, Pincel, Borrador o Selección. Ajusta Velocidad y Duración antes de dibujar. Selecciona notas para duplicarlas, borrarlas o transponerlas. El menú contextual permite insertar acordes y arpegios, editar velocidad y duración de la selección, cuantizar a corcheas, activar una guía de escala y cambiar el zoom.
- Usa **Insertar → Importar MIDI al canal** o **Archivo → Exportar MIDI del canal**. El intercambio inicial usa notas de hasta cuatro pulsos y una cuadrícula de semicorcheas, por lo que su duración al reproducir puede variar con el compás que elijas en Haskap. La importación reemplaza las notas del canal activo y admite deshacer.
- En **Configuración → Entrada MIDI por pasos**, elige un controlador. Selecciona un paso del Piano Roll y toca notas para añadirlas ahí con su velocidad.
- Guarda y vuelve a abrir el proyecto con **Archivo**. Los paneles se pueden acoplar y mostrar desde **Ver**.

El arreglo muestra los eventos del patrón o la forma de onda del WAV con un cursor de reproducción. El control de pistas muestra los canales del patrón activo. La grabación y edición lineal multipista se incorporarán en una fase posterior.
