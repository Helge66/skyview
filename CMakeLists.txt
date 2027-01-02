cmake_minimum_required(VERSION 3.22)
# Versionierung: Die Builds selbst bleiben versionsfrei (nur Basis aus der
# VERSION-Datei, Patch = 0). Die volle Version (Major.Minor.Patch, Patch =
# Anzahl Commits seit Basis-Commit) wird ausschliesslich beim Packaging von
# packaging-lin/build-deb.sh bzw. packaging-win/build-installer.ps1 berechnet
# und via -DSKYVIEW_PACKAGE_VERSION=<x.y.z> uebergeben (CPack/Inno Setup).
# VERSION-Datei im Repo-Root: Zeile 1 = "<Major.Minor.0> <Basis-Commit-Hash>".
# Synchronisation zwischen lokalen Repos (Linux/Windows/macOS) erfolgt ueber
# diese committed Datei + die gemeinsame Git-Historie; GitHub-Tags sind nicht
# beteiligt.
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" SKYVIEW_VERSION_FILE)
string(REGEX MATCH "([0-9]+\\.[0-9]+\\.[0-9]+)" _v_base "${SKYVIEW_VERSION_FILE}")
project(skyview VERSION ${CMAKE_MATCH_1} LANGUAGES CXX)
# Volle Paket-Version (vom Packaging-Skript gesetzt), Default = Basis
set(SKYVIEW_PACKAGE_VERSION "${PROJECT_VERSION}" CACHE STRING "Volle Paket-Version x.y.z (packaging)")
set(SKYVIEW_DISPLAY_VERSION "${SKYVIEW_PACKAGE_VERSION}" CACHE STRING "Version in Hilfe/Handbuch")

# Phase 16 AG1: MCP-SDK Neumann-Labs/mcp-cpp benötigt C++20 — das Projekt hebt
# deshalb global auf C++20 an (der bestehende C++17-Code bleibt kompatibel).
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# GUI: Qt6 (Systeminstallation, siehe README); Qt6::Test für Unit-Tests.
# LinguistTools ist optional: wo installiert, liefert es das Target Qt6::lrelease;
# sonst wird lrelease per find_program gesucht (Fallback, siehe i18n-Block).
find_package(Qt6 REQUIRED COMPONENTS Widgets Test)
find_package(Qt6 COMPONENTS LinguistTools QUIET)

# Phase 16 AG1/AG9: MCP-SDK Neumann-Labs/mcp-cpp — stdio (mcp::mcp) + HTTP auf
# 127.0.0.1 (AG9, loopback only, via mcp::HttpServerHost in mcp einkompiliert).
# Erstellungsort/Quelle des SDK: external/mcp-cpp (Tag v0.1.0; wird nicht committet,
# siehe .gitignore) — lokale Quelle statt Download.
# Das SDK löst seine Abhängigkeiten (nlohmann/json, cpp-httplib) selbst (FetchContent).
include(FetchContent)
set(MCP_CPP_BUILD_EXAMPLES OFF CACHE BOOL "mcp-cpp examples" FORCE)
set(MCP_CPP_BUILD_TESTS  OFF CACHE BOOL "mcp-cpp tests"  FORCE)
set(MCP_ENABLE_HTTP ON CACHE BOOL "mcp-cpp HTTP transport (loopback only, AG9)" FORCE)
# Lokale Quelle bevorzugen, wenn vorhanden (external/mcp-cpp, nicht committet);
# sonst (z. B. CI-Runner) von GitHub mit gepinntem Tag laden.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/external/mcp-cpp/CMakeLists.txt")
  set(FETCHCONTENT_SOURCE_DIR_MCP "${CMAKE_CURRENT_SOURCE_DIR}/external/mcp-cpp"
      CACHE PATH "Lokale Quelle des MCP-SDK (external/mcp-cpp)")
  FetchContent_Declare(mcp
    SOURCE_DIR ${FETCHCONTENT_SOURCE_DIR_MCP}
  )
else()
  FetchContent_Declare(mcp
    GIT_REPOSITORY https://github.com/Neumann-Labs/mcp-cpp.git
    GIT_TAG v0.1.0
  )
endif()
# MCP stdio-Transport als Option: unter Windows (MSVC) ist stdio_transport.cpp
# des SDK (v0.1.0) POSIX-only (<poll.h>, <unistd.h>, <fcntl.h>) und kompiliert nicht
# (C1083) — Default dort OFF. Auf anderen Plattformen per -DSKYVIEW_MCP_STDIO=OFF
# ebenfalls abschaltbar (z. B. HTTP-only-Builds/Tests).
# WICHTIG: Muss VOR FetchContent_MakeAvailable(mcp) ausgewertet werden, weil der
# Hook CMAKE_PROJECT_mcp-cpp_INCLUDE beim project(mcp-cpp)-Aufruf des SDK greift.
if(WIN32)
  set(SKYVIEW_MCP_STDIO_DEFAULT OFF)
else()
  set(SKYVIEW_MCP_STDIO_DEFAULT ON)
endif()
option(SKYVIEW_MCP_STDIO "MCP stdio-Transport bauen (SDK-Code POSIX-only, daher Default OFF auf Windows)"
  ${SKYVIEW_MCP_STDIO_DEFAULT})
if(WIN32 AND SKYVIEW_MCP_STDIO)
  message(FATAL_ERROR
    "SKYVIEW_MCP_STDIO=ON ist unter Windows nicht möglich: stdio_transport.cpp "
    "des MCP-SDK benötigt POSIX-Header (poll.h). Bitte -DSKYVIEW_MCP_STDIO=OFF lassen.")
endif()
if(NOT SKYVIEW_MCP_STDIO)
  # stdio_transport.cpp im Scope des SDK aus der Kompilierung nehmen
  # (CMAKE_PROJECT_mcp-cpp_INCLUDE läuft im Verzeichnis-Scope des SDK —
  # set_source_files_properties wirkt nicht über Verzeichnisgrenzen).
  set(CMAKE_PROJECT_mcp-cpp_INCLUDE
      "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_disable_stdio.cmake"
      CACHE FILEPATH "Hook im Scope des mcp-SDK: stdio_transport.cpp nicht kompilieren" FORCE)
endif()
FetchContent_MakeAvailable(mcp)

# Upstream-Fix: mcp-cpp v0.1.0 nutzt std::deque in http_server_host.cpp ohne
# <deque> — MSVC bricht sonst mit C2039 (CI Build-windows). Auf CI wird das SDK
# per FetchContent aus GitHub geklont (build/_deps/mcp-src), daher patchen wir
# die Datei hier nach dem Download (die Kompilierung liest sie erst beim Build).
# Läuft bei jedem configure in jedem Buildverzeichnis (build/, build-debug/,
# build-release/, build-debug/); idempotent über die MATCHES-Prüfung. Lokal zeigen
# alle Buildverzeichnisse auf external/mcp-cpp (FETCHCONTENT_SOURCE_DIR_MCP) und
# patchen damit dieselbe Datei einmal.
FetchContent_GetProperties(mcp)
set(_mcp_hsh "${mcp_SOURCE_DIR}/src/http_server_host.cpp")
if(EXISTS "${_mcp_hsh}")
  file(READ "${_mcp_hsh}" _mcp_hsh_content)
  if(NOT _mcp_hsh_content MATCHES "#include <deque>")
    string(REPLACE "#include <cstdio>"
                   "#include <cstdio>\n#include <deque>"
                   _mcp_hsh_content "${_mcp_hsh_content}")
    file(WRITE "${_mcp_hsh}" "${_mcp_hsh_content}")
    message(STATUS "mcp-cpp v0.1.0 gepatcht: <deque>-Include in http_server_host.cpp ergänzt")
  endif()
endif()
unset(_mcp_hsh)
unset(_mcp_hsh_content)

# FITS: cfitsio als Systempaket (Standardbibliothek, siehe ../tech-stack.md)
find_library(CFITSIO_LIBRARY NAMES cfitsio)
find_path(CFITSIO_INCLUDE_DIR NAMES fitsio.h)
if(NOT CFITSIO_LIBRARY OR NOT CFITSIO_INCLUDE_DIR)
  message(FATAL_ERROR
    "cfitsio nicht gefunden. Bitte Systempaket installieren "
    "(Linux: apt install libcfitsio-dev, macOS: brew install cfitsio, "
    "Windows: vcpkg install cfitsio). Details siehe README.md.")
endif()

# Phase-2-Bildformat-Bibliotheken (Systempakete, siehe specs/tech-stack.md):
# libtiff (TIFF), libheif (HEIF), libraw (ARW). JPG/PNG/BMP über Qt QImage,
# XISF mit eigenem Parser (keine Bibliothek nötig).
find_library(TIFF_LIBRARY NAMES tiff)
find_path(TIFF_INCLUDE_DIR NAMES tiffio.h)
find_library(HEIF_LIBRARY NAMES heif)
find_path(HEIF_INCLUDE_DIR NAMES libheif/heif.h)
find_library(RAW_LIBRARY NAMES raw)
find_path(RAW_INCLUDE_DIR NAMES libraw/libraw.h)
foreach(DEP TIFF HEIF RAW)
  if(NOT ${DEP}_LIBRARY OR NOT ${DEP}_INCLUDE_DIR)
    message(FATAL_ERROR
      "${DEP} nicht gefunden. Bitte Systempaket installieren "
      "(Linux: apt install lib${DEP,,}-dev, macOS: brew install ${DEP,,}, "
      "Windows: vcpkg install ${DEP,,}). Details siehe README.md.")
  endif()
endforeach()

# Kern als Bibliothek, damit ausführbare Datei und Unit-Tests ihn teilen
add_library(skyview_core STATIC
  src/MainWindow.cpp
  src/MainWindow.h
  src/FilePanelWidget.cpp
  src/FilePanelWidget.h
  src/ImageView.cpp
  src/ImageView.h
  src/ImageDocument.h
  src/OriginalDocument.h
  src/HistoryDialog.cpp
  src/HistoryDialog.h
  src/MetadataDialog.cpp
  src/MetadataDialog.h
  src/IImageLoader.h
  src/IImageWriter.h
  src/ImageIO.cpp
  src/ImageIO.h
  src/FitsLoader.cpp
  src/FitsLoader.h
  src/FitsWriter.cpp
  src/FitsWriter.h
  src/QtImageLoader.cpp
  src/QtImageLoader.h
  src/QtImageWriter.cpp
  src/QtImageWriter.h
  src/TiffLoader.cpp
  src/TiffLoader.h
  src/TiffWriter.cpp
  src/TiffWriter.h
  src/HeifLoader.cpp
  src/HeifLoader.h
  src/HeifWriter.cpp
  src/HeifWriter.h
  src/ArwLoader.cpp
  src/ArwLoader.h
  src/ArwWriter.cpp
  src/ArwWriter.h
  src/XisfLoader.cpp
  src/XisfLoader.h
  src/XisfWriter.cpp
  src/XisfWriter.h
  src/ErrorDialog.cpp
  src/ErrorDialog.h
  src/MtfStretch.cpp
  src/MtfStretch.h
  src/StretchDialog.cpp
  src/StretchDialog.h
  src/Histogram.cpp
  src/Histogram.h
  src/HistogramWidget.cpp
  src/HistogramWidget.h
  src/Debayer.cpp
  src/Debayer.h
  src/DirGuard.cpp
  src/DirGuard.h
  src/SkyviewError.h
  src/mcp/McpServer.cpp
  src/mcp/McpServer.h
  src/mcp/McpBridge.cpp
  src/mcp/McpBridge.h
  src/mcp/McpTools.cpp
  src/mcp/McpTools.h
  src/mcp/McpPathGuard.cpp
  src/mcp/McpPathGuard.h
)
target_link_libraries(skyview_core PUBLIC
  Qt6::Widgets ${CFITSIO_LIBRARY} ${TIFF_LIBRARY} ${HEIF_LIBRARY} ${RAW_LIBRARY}
  mcp::mcp)
target_include_directories(skyview_core PUBLIC
  ${CFITSIO_INCLUDE_DIR} ${TIFF_INCLUDE_DIR} ${HEIF_INCLUDE_DIR} ${RAW_INCLUDE_DIR} src)
# Keine Version mehr zur Build-Zeit einbetten: Hilfe → Über skyview und der
# MCP-Server lesen die Version zur Laufzeit aus der VERSION-Datei (neben der
# exe bzw. /usr/share/doc/skyview/VERSION; Dev: Repo-Root).
# stdio-Transport an/aus (Default: an, außer Windows — siehe Option oben). Wirkt in
# src/mcp/McpServer.cpp; skyview_core PRIVATE genügt, nur McpServer.cpp liest das Makro.
if(SKYVIEW_MCP_STDIO)
  target_compile_definitions(skyview_core PRIVATE SKYVIEW_MCP_STDIO=1)
endif()

add_executable(skyview src/main.cpp)
target_link_libraries(skyview PRIVATE skyview_core)

# Programm-Icon: SVG + PNG-Größen als Ressource; Windows zusätzlich als .ico in die exe.
target_sources(skyview PRIVATE resources/icons.qrc)
if(WIN32)
  target_sources(skyview PRIVATE resources/skyview.rc)
endif()

# i18n (AG1): .ts-Dateien mit lrelease zu .qm kompilieren und in die
# ausführbare Datei einbetten (Ressourcen-Pfad :/i18n/skyview_<lang>.qm).
# lrelease: bevorzugt das CMake-Target Qt6::lrelease (LinguistTools-Paket,
# z. B. Linux qt6-tools-dev), Fallback find_program (Binary im Qt-bin-Verzeichnis,
# z. B. /usr/lib/qt6/bin oder Homebrew-keg).
if(TARGET Qt6::lrelease)
  set(SKYVIEW_LRELEASE Qt6::lrelease)
else()
  get_target_property(QMAKE_EXECUTABLE Qt6::qmake IMPORTED_LOCATION)
  get_filename_component(QT_BIN_DIR ${QMAKE_EXECUTABLE} DIRECTORY)
  find_program(LRELEASE_EXECUTABLE NAMES lrelease lrelease6
    HINTS ${QT_BIN_DIR} ${QT_BIN_DIR}/../libexec/bin /usr/lib/qt6/bin
          /opt/homebrew/opt/qt6/bin /opt/homebrew/opt/qt6/libexec/bin
    REQUIRED)
  set(SKYVIEW_LRELEASE ${LRELEASE_EXECUTABLE})
endif()
set(SKYVIEW_TS_FILES
  ${CMAKE_CURRENT_SOURCE_DIR}/translations/skyview_de.ts
  ${CMAKE_CURRENT_SOURCE_DIR}/translations/skyview_en.ts
)
set(SKYVIEW_QM_FILES "")
foreach(TS_FILE IN LISTS SKYVIEW_TS_FILES)
  get_filename_component(QM_NAME ${TS_FILE} NAME_WE)
  set(QM_FILE ${CMAKE_CURRENT_BINARY_DIR}/i18n/${QM_NAME}.qm)
  add_custom_command(OUTPUT ${QM_FILE}
    COMMAND ${SKYVIEW_LRELEASE} ${TS_FILE} -qm ${QM_FILE}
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
# i18n-Ressourcen in skyview_core (nicht nur in der exe), damit auch die
# Unit-Tests (tst_*) die .qm-Dateien unter :/i18n/ finden (Phase 9 AG3: Live-Sprachwechsel testen).
target_sources(skyview_core PRIVATE ${SKYVIEW_QRC})
set_source_files_properties(${SKYVIEW_QRC} PROPERTIES OBJECT_DEPENDS "${SKYVIEW_QM_FILES}")

# Unit-Tests (Qt Test) — siehe specs/tech-stack.md "Test und Validierung"
enable_testing()
add_subdirectory(tests)

# ============================================================================
# Installation & Packaging (Linux .deb via CPack)
# ============================================================================
# Install-Regeln definieren, WAS wohin installiert wird (DESTDIR-basiert,
# Standard-Prefix /usr). Wirksam bei: cmake --install <build> --prefix /usr
# und beim Paketieren via: cpack -G DEB

install(TARGETS skyview
  RUNTIME DESTINATION bin                          # /usr/bin/skyview
)

# Desktop-Datei → /usr/share/applications/skyview.desktop
# Ermöglicht Menüeintrag und Datei-Zuordnung im Dateimanager.
install(FILES packaging-lin/skyview.desktop
  DESTINATION share/applications
)

# Icons in allen Auflösungen → /usr/share/icons/hicolor/<size>/apps/skyview.png
# hicolor ist das Standard-Icon-Theme unter Linux; die Größenkonvention
# (16/32/48/64/128/256/512) deckt Toolbar, Menü und Dateimanager ab.
foreach(SIZE 16 32 48 64 128 256 512)
  install(FILES resources/icon-${SIZE}.png
    DESTINATION share/icons/hicolor/${SIZE}x${SIZE}/apps
    RENAME skyview.png
  )
endforeach()
# SVG-Icon für skalierbare Darstellung (z. B. Retina/HiDPI)
install(FILES resources/icon.svg
  DESTINATION share/icons/hicolor/scalable/apps
  RENAME skyview.svg
)

# Dokumentation → /usr/share/doc/skyview/
# Phase 14: Handbuch manual.md und Lizenzdatei LICENSE als Lieferartefakte
# (Hilfe → Handbuch bzw. Lizenz-Link in Hilfe → Über skyview).
# manual.md wird mit der Paket-Version konfiguriert (@SKYVIEW_DISPLAY_VERSION@),
# damit Hilfe → Handbuch die gepackte Version anzeigt.
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/manual.md
               ${CMAKE_CURRENT_BINARY_DIR}/manual.md @ONLY)
install(FILES README.md CHANGELOG.md ${CMAKE_CURRENT_BINARY_DIR}/manual.md LICENSE
  DESTINATION share/doc/skyview
)
# VERSION-Datei als Lieferartefakt: Hilfe → Über skyview liest die Version zur
# Laufzeit daraus. Im Paket steht die volle Paket-Version (z. B. 0.17.3),
# im Dev-Build die Basis aus dem Repo-Root.
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/VERSION_PACKAGED
     "${SKYVIEW_PACKAGE_VERSION}\n")
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/VERSION_PACKAGED
  DESTINATION share/doc/skyview RENAME VERSION)

# ============================================================================
# CPack-Konfiguration für .deb-Pakete (nur Linux)
# ============================================================================
# CPack ist in CMake eingebaut. Generator DEB erzeugt ein natives
# Debian/Ubuntu-Paket. Aufruf nach dem Build:
#   cpack -G DEB -C Release --output-dir .
# Erzeugt: skyview_0.14.0_amd64.deb (Name aus CPACK_PACKAGE_* Variablen)

if(UNIX AND NOT APPLE)
  set(CPACK_GENERATOR "DEB")

  # Paket-Metadaten (erscheinen in dpkg -I / apt show)
  set(CPACK_PACKAGE_NAME "skyview")
  set(CPACK_PACKAGE_VERSION "${SKYVIEW_PACKAGE_VERSION}") # volle Version vom Packaging-Skript
  set(CPACK_PACKAGE_DESCRIPTION_SUMMARY
    "Astronomy image viewer (FITS, TIFF, HEIF, ARW, XISF, JPG, PNG, BMP)")
  set(CPACK_PACKAGE_DESCRIPTION
    "Skyview is a native Qt6 image viewer focused on astronomy image formats. \
It supports FITS, TIFF, HEIF, ARW, XISF, JPG, PNG and BMP files, with \
16-bit pipeline, histogram/MTF stretching, clipping overlay and pixel measurement.")
  set(CPACK_PACKAGE_VENDOR "skyview")
  set(CPACK_PACKAGE_CONTACT "skyview@example.com")      # TODO: echte Kontaktadresse
  set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/Helge66/skyview")

  # Dateiname des Pakets: skyview_0.14.0_amd64.deb
  set(CPACK_PACKAGE_FILE_NAME
    "${CPACK_PACKAGE_NAME}_${CPACK_PACKAGE_VERSION}_${CMAKE_SYSTEM_PROCESSOR}")
  # CMAKE_SYSTEM_PROCESSOR ist auf x86_64-Maschinen "x86_64",
  # Debian erwartet aber "amd64" → umbenennen:
  set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "amd64")
  set(CPACK_PACKAGE_FILE_NAME
    "${CPACK_PACKAGE_NAME}_${CPACK_PACKAGE_VERSION}_amd64")

  # Laufzeit-Abhängigkeiten (erscheinen als Depends: im control-File).
  # Paketnamen richten sich nach Ubuntu 24.04 (Noble):
  #   libqt6widgets6 / libqt6gui6 / libqt6core6  — Qt6-Laufzeitbibliotheken
  #   libcfitsio10                                — FITS
  #   libtiff6                                    — TIFF
  #   libheif1                                    — HEIF
  #   libraw23                                    — ARW (libraw)
  # libheif-plugin-ffmpegdec ist optional (schneller HEIF-Decode), daher
  # als Recommends statt Depends.
  set(CPACK_DEBIAN_PACKAGE_DEPENDS
    "libqt6widgets6, libqt6gui6, libqt6core6, libcfitsio10, libtiff6, libheif1, libraw23")
  set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "libheif-plugin-ffmpegdec")

  # Section/Priority im Paket
  set(CPACK_DEBIAN_PACKAGE_SECTION "science")
  set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")

  # Maintainer-Skripte (postinst/prerm aus packaging/)
  set(CPACK_DEBIAN_PACKAGE_CONTROL_EXTRA
    "${CMAKE_CURRENT_SOURCE_DIR}/packaging-lin/postinst"
    "${CMAKE_CURRENT_SOURCE_DIR}/packaging-lin/prerm")

  # Kompression und Paketgröße
  set(CPACK_DEBIAN_COMPRESSION_TYPE "xz")

  include(CPack)
endif()
