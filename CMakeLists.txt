cmake_minimum_required(VERSION 3.21)
project(HaskapStudio VERSION 0.1.0 LANGUAGES CXX)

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

qt_add_executable(haskap-studio WIN32 MACOSX_BUNDLE app/main.cpp app/MainWindow.cpp)
target_link_libraries(haskap-studio PRIVATE haskap_localization)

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
install(FILES docs/guia-rapida.es-MX.md DESTINATION "${CMAKE_INSTALL_DOCDIR}")

include(CTest)
if(BUILD_TESTING)
    add_executable(localization-test tests/LocalizationTest.cpp app/MainWindow.cpp)
    set_property(TARGET localization-test PROPERTY QT_EXCLUDE_FROM_TRANSLATION TRUE)
    target_link_libraries(localization-test PRIVATE haskap_localization)
    add_dependencies(localization-test haskap_catalogs_bundle)
    qt_add_lrelease(localization-test TS_FILES tests/haskap_en_US.ts
        QM_FILES_OUTPUT_VARIABLE test_catalog)
    add_test(NAME localization COMMAND localization-test
        "$<TARGET_FILE_DIR:haskap-studio>/translations" "${test_catalog}")
    set_tests_properties(localization PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
