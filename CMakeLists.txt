cmake_minimum_required(VERSION 3.21)
project(HaskapStudio VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
    add_compile_options(/utf-8)
endif()

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets LinguistTools)
qt_standard_project_setup()

add_library(haskap_localization STATIC app/i18n/Localization.cpp)
target_link_libraries(haskap_localization PUBLIC Qt6::Widgets)
target_include_directories(haskap_localization PUBLIC app)

include(FetchContent)
set(PA_BUILD_SHARED OFF CACHE BOOL "")
set(PA_BUILD_STATIC ON CACHE BOOL "")
set(PA_DISABLE_INSTALL ON CACHE BOOL "")
set(PA_USE_ASIO OFF CACHE BOOL "")
set(PA_USE_JACK OFF CACHE BOOL "")
FetchContent_Declare(portaudio
    GIT_REPOSITORY https://github.com/PortAudio/portaudio.git
    GIT_TAG 147dd722548358763a8b649b3e4b41dfffbcfbb6)
if(CMAKE_VERSION VERSION_GREATER_EQUAL 4 AND NOT DEFINED CMAKE_POLICY_VERSION_MINIMUM)
    set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
    FetchContent_MakeAvailable(portaudio)
    unset(CMAKE_POLICY_VERSION_MINIMUM)
else()
    FetchContent_MakeAvailable(portaudio)
endif()

set(RTMIDI_BUILD_SHARED_LIBS OFF CACHE BOOL "")
set(RTMIDI_BUILD_TESTING OFF CACHE BOOL "")
set(RTMIDI_API_JACK OFF CACHE BOOL "")
FetchContent_Declare(rtmidi
    GIT_REPOSITORY https://github.com/thestk/rtmidi.git
    GIT_TAG 1e5b49925aa60065db52de44c366d446a902547b)
FetchContent_MakeAvailable(rtmidi)
set_property(DIRECTORY "${rtmidi_SOURCE_DIR}" PROPERTY EXCLUDE_FROM_ALL TRUE)

add_library(haskap_audio STATIC engine/audio/Audio.cpp engine/devices/Output.cpp
    engine/devices/MidiInput.cpp composition/Midi.cpp)
set_target_properties(haskap_audio PROPERTIES AUTOMOC OFF AUTOUIC OFF)
set_target_properties(portaudio_static rtmidi PROPERTIES AUTOMOC OFF AUTOUIC OFF)
target_include_directories(haskap_audio PUBLIC . PRIVATE "${portaudio_SOURCE_DIR}/include")
target_link_libraries(haskap_audio PRIVATE portaudio_static rtmidi)

set(haskap_window_sources
    app/MainWindow.cpp ui/SessionView.cpp ui/PatternEditor.cpp ui/ArrangementPreview.cpp project/Project.cpp)
qt_add_executable(haskap-studio WIN32 MACOSX_BUNDLE app/main.cpp ${haskap_window_sources})
target_link_libraries(haskap-studio PRIVATE haskap_localization haskap_audio)

qt_add_translations(haskap-studio
    TS_FILES resources/translations/haskap_es_MX.ts
    QM_FILES_OUTPUT_VARIABLE haskap_catalogs)

if(NOT DEFINED HASKAP_QT_SPANISH_CATALOG)
    get_target_property(qmake_executable Qt6::qmake IMPORTED_LOCATION)
    execute_process(COMMAND "${qmake_executable}" -query QT_INSTALL_TRANSLATIONS
        OUTPUT_VARIABLE qt_catalog_directory OUTPUT_STRIP_TRAILING_WHITESPACE
        COMMAND_ERROR_IS_FATAL ANY)
    set(HASKAP_QT_SPANISH_CATALOG "${qt_catalog_directory}/qtbase_es.qm")
endif()
if(NOT EXISTS "${HASKAP_QT_SPANISH_CATALOG}")
    message(FATAL_ERROR "Falta qtbase_es.qm. Instala los catálogos de traducción de Qt.")
endif()

add_custom_target(haskap_catalogs_bundle ALL
    COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_FILE_DIR:haskap-studio>/translations"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        ${haskap_catalogs} "${HASKAP_QT_SPANISH_CATALOG}" "$<TARGET_FILE_DIR:haskap-studio>/translations"
    VERBATIM)
# TARGET_FILE_DIR may create an implicit target dependency under older CMake policies.
add_dependencies(haskap_catalogs_bundle haskap-studio)

include(GNUInstallDirs)
install(TARGETS haskap-studio RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}" BUNDLE DESTINATION .)
set(catalog_destination "${CMAKE_INSTALL_BINDIR}/translations")
if(APPLE)
    set(catalog_destination "haskap-studio.app/Contents/MacOS/translations")
endif()
install(FILES ${haskap_catalogs} "${HASKAP_QT_SPANISH_CATALOG}" DESTINATION "${catalog_destination}")
install(FILES "${portaudio_SOURCE_DIR}/LICENSE.txt" DESTINATION "${CMAKE_INSTALL_DOCDIR}" RENAME PortAudio-LICENSE.txt)
install(FILES "${rtmidi_SOURCE_DIR}/LICENSE" DESTINATION "${CMAKE_INSTALL_DOCDIR}" RENAME RtMidi-LICENSE.txt)
install(FILES docs/guia-rapida.es-MX.md THIRD_PARTY_NOTICES.md DESTINATION "${CMAKE_INSTALL_DOCDIR}")

option(HASKAP_DEPLOY_QT "Incluye el entorno de ejecución de Qt en la instalación" OFF)
if(HASKAP_DEPLOY_QT)
    qt_generate_deploy_app_script(TARGET haskap-studio OUTPUT_SCRIPT deploy_script
        NO_TRANSLATIONS NO_UNSUPPORTED_PLATFORM_ERROR)
    install(SCRIPT "${deploy_script}")
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(audio-test tests/AudioTest.cpp)
    set_target_properties(audio-test PROPERTIES AUTOMOC OFF AUTOUIC OFF)
    target_link_libraries(audio-test PRIVATE haskap_audio)
    add_test(NAME audio-core COMMAND audio-test)

    add_executable(localization-test tests/LocalizationTest.cpp ${haskap_window_sources})
    set_property(TARGET localization-test PROPERTY QT_EXCLUDE_FROM_TRANSLATION TRUE)
    target_link_libraries(localization-test PRIVATE haskap_localization haskap_audio)
    add_dependencies(localization-test haskap_catalogs_bundle)
    qt_add_lrelease(localization-test TS_FILES tests/haskap_en_US.ts
        QM_FILES_OUTPUT_VARIABLE test_catalog)
    add_test(NAME localization COMMAND localization-test
        "$<TARGET_FILE_DIR:haskap-studio>/translations" "${test_catalog}")
    set_tests_properties(localization PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
