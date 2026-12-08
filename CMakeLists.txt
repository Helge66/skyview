cmake_minimum_required(VERSION 3.19)
project(skyview VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# GUI: Qt6 (Systeminstallation, siehe README); Qt6::Test für Unit-Tests
find_package(Qt6 REQUIRED COMPONENTS Widgets Test)

# FITS: cfitsio als Systempaket (Standardbibliothek, siehe ../tech-stack.md)
find_library(CFITSIO_LIBRARY NAMES cfitsio)
find_path(CFITSIO_INCLUDE_DIR NAMES fitsio.h)
if(NOT CFITSIO_LIBRARY OR NOT CFITSIO_INCLUDE_DIR)
  message(FATAL_ERROR
    "cfitsio nicht gefunden. Bitte Systempaket installieren "
    "(Linux: apt install libcfitsio-dev, macOS: brew install cfitsio, "
    "Windows: vcpkg install cfitsio). Details siehe README.md.")
endif()

# Kern als Bibliothek, damit ausführbare Datei und Unit-Tests ihn teilen
add_library(skyview_core STATIC
  src/MainWindow.cpp
  src/MainWindow.h
  src/ImageView.cpp
  src/ImageView.h
  src/ImageDocument.h
  src/IImageLoader.h
  src/FitsLoader.cpp
  src/FitsLoader.h
  src/ErrorDialog.cpp
  src/ErrorDialog.h
  src/SkyviewError.h
)
target_link_libraries(skyview_core PUBLIC Qt6::Widgets ${CFITSIO_LIBRARY})
target_include_directories(skyview_core PUBLIC ${CFITSIO_INCLUDE_DIR} src)

add_executable(skyview src/main.cpp)
target_link_libraries(skyview PRIVATE skyview_core)

# i18n (AG1): .ts-Dateien mit lrelease zu .qm kompilieren und in die
# ausführbare Datei einbetten (Ressourcen-Pfad :/i18n/skyview_<lang>.qm).
get_target_property(QMAKE_EXECUTABLE Qt6::qmake IMPORTED_LOCATION)
get_filename_component(QT_BIN_DIR ${QMAKE_EXECUTABLE} DIRECTORY)
find_program(LRELEASE_EXECUTABLE NAMES lrelease lrelease6
  HINTS ${QT_BIN_DIR} /usr/lib/qt6/bin
  REQUIRED)
set(SKYVIEW_TS_FILES
  ${CMAKE_CURRENT_SOURCE_DIR}/translations/skyview_de.ts
  ${CMAKE_CURRENT_SOURCE_DIR}/translations/skyview_en.ts
)
set(SKYVIEW_QM_FILES "")
foreach(TS_FILE IN LISTS SKYVIEW_TS_FILES)
  get_filename_component(QM_NAME ${TS_FILE} NAME_WE)
  set(QM_FILE ${CMAKE_CURRENT_BINARY_DIR}/i18n/${QM_NAME}.qm)
  add_custom_command(OUTPUT ${QM_FILE}
    COMMAND ${LRELEASE_EXECUTABLE} ${TS_FILE} -qm ${QM_FILE}
    DEPENDS ${TS_FILE}
    COMMENT "lrelease ${TS_FILE}"
    VERBATIM)
  list(APPEND SKYVIEW_QM_FILES ${QM_FILE})
endforeach()

set(SKYVIEW_QRC ${CMAKE_CURRENT_BINARY_DIR}/i18n/skyview_i18n.qrc)
file(WRITE ${SKYVIEW_QRC} "<!DOCTYPE RCC>\n<RCC version=\"1.0\">\n<qresource prefix=\"/i18n\">\n")
foreach(QM_FILE IN LISTS SKYVIEW_QM_FILES)
  get_filename_component(QM_NAME ${QM_FILE} NAME)
  file(APPEND ${SKYVIEW_QRC} "  <file alias=\"${QM_NAME}\">${QM_FILE}</file>\n")
endforeach()
file(APPEND ${SKYVIEW_QRC} "</qresource>\n</RCC>\n")
target_sources(skyview PRIVATE ${SKYVIEW_QRC})
set_source_files_properties(${SKYVIEW_QRC} PROPERTIES OBJECT_DEPENDS "${SKYVIEW_QM_FILES}")

# Unit-Tests (Qt Test) — siehe specs/tech-stack.md "Test und Validierung"
enable_testing()
add_subdirectory(tests)
