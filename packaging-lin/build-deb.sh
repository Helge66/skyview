#!/bin/sh
# build-deb.sh — erzeugt skyview_<VERSION>_amd64.deb aus dem aktuellen Quellstand.
#
# Aufruf:  ./packaging-lin/build-deb.sh
# Ergebnis: dist/skyview_<VERSION>_amd64.deb
#
# Voraussetzungen (einmalig): sudo apt install cmake ninja-build \
#   qt6-base-dev libcfitsio-dev libtiff-dev libheif-dev libraw-dev
set -e

# Projektverzeichnis = ein Ebene über dem Skript-Verzeichnis
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
PROJECT_DIR=$(dirname "$SCRIPT_DIR")
BUILD_DIR="$PROJECT_DIR/build-release"
DIST_DIR="$PROJECT_DIR/dist"

# Version aus CMakeLists.txt auslesen (project(skyview VERSION x.y.z ...))
VERSION=$(sed -n 's/^project(skyview VERSION \([0-9.]*\).*/\1/p' "$PROJECT_DIR/CMakeLists.txt")
if [ -z "$VERSION" ]; then
    echo "FEHLER: Konnte Version nicht aus CMakeLists.txt auslesen." >&2
    exit 1
fi

echo "==> Skyview $VERSION — Release-Build und .deb-Paketierung"

# 1. Konfigurieren (falls noch nicht geschehen oder Generator/CMakeLists geändert)
echo "==> CMake konfigurieren ($BUILD_DIR)"
# Alten Cache mit falschem Generator verwerfen
if [ -f "$BUILD_DIR/CMakeCache.txt" ] && ! grep -q "CMAKE_GENERATOR:INTERNAL=Ninja" "$BUILD_DIR/CMakeCache.txt" 2>/dev/null; then
    echo "    (alter Build-Cache gefunden — wird zurückgesetzt)"
    rm -rf "$BUILD_DIR"
fi
cmake -S "$PROJECT_DIR" -B "$BUILD_DIR" -G Ninja -DCMAKE_BUILD_TYPE=Release

# 2. Kompilieren
echo "==> Kompilieren"
cmake --build "$BUILD_DIR" -j"$(nproc)"

# 3. Unit-Tests laufen lassen (nur die schnellen, GUI-lastigen optional)
echo "==> Tests ausführen"
QT_QPA_PLATFORM=offscreen ctest --test-dir "$BUILD_DIR" --output-on-failure -j"$(nproc)"

# 4. .deb-Paket erzeugen und nach dist/ verschieben
echo "==> CPack DEB"
cd "$BUILD_DIR"
cpack -G DEB -C Release

mkdir -p "$DIST_DIR"
mv "$BUILD_DIR/skyview_${VERSION}_amd64.deb" "$DIST_DIR/"

DEB_FILE="$DIST_DIR/skyview_${VERSION}_amd64.deb"
echo ""
echo "==> Fertig: $DEB_FILE"
echo "    Installieren mit: sudo apt install $DEB_FILE"
