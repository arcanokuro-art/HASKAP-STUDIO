# Internacionalización

La capa `app/i18n` administra únicamente la presentación. El motor de audio y el DSP podrán devolver códigos y datos para que la interfaz construya el mensaje localizado. Usa el mismo criterio para los instrumentos y plugins nativos. Conserva los nombres comerciales en constantes, fuera de los catálogos, y pásalos como argumentos cuando formen parte de un mensaje.

- Envuelve los textos visibles con `tr()` o con `QCoreApplication::translate()` y llama a estas funciones en el momento de presentar el texto. Usa `%1` para valores y `%n` para plurales.
- Maneja `QEvent::LanguageChange` en ventanas y paneles que retengan texto. En una vista creada con Qt Designer, llama a `retranslateUi()` al recibir ese evento.
- Ejecuta `cmake --build build --target update_translations` para extraer cadenas. Abre `resources/translations/haskap_es_MX.ts` en Qt Linguist y revisa las entradas nuevas. La compilación genera los archivos `.qm`.
- Para agregar otro idioma, usa un catálogo `haskap_<locale>.ts`, genera su `.qm` con `lrelease` y colócalo en `translations/` junto al ejecutable o dentro de la ubicación de datos locales que Qt asigna a Haskap Studio. Si corresponde, coloca también `qtbase_<locale>.qm` para los controles de Qt. El menú descubre los catálogos al abrirse.
- Configura en español los instaladores cuando se incorporen. Sus cadenas se gestionan con el sistema de localización de cada empaquetador. Mantén la guía para usuarios en español desde el primer paquete.
- Usa diálogos de Qt para flujos cuyo idioma deba seguir la configuración de Haskap Studio. Los diálogos nativos del sistema pueden utilizar la configuración del escritorio.
