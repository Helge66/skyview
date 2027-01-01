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

# Volle Version nur fuers Packaging berechnen (Builds bleiben versionsfrei):
# VERSION-Datei Zeile 1 = "<Major.Minor.0> <Basis-Commit>"; Patch = Commits seit Basis.
VERSION_BASE=$(awk 'NR==1{print $1}' "$PROJECT_DIR/VERSION")
BASE_HASH=$(awk 'NR==1{print $2}' "$PROJECT_DIR/VERSION")
if [ -z "$VERSION_BASE" ] || [ -z "$BASE_HASH" ]; then
    echo "FEHLER: VERSION-Datei muss '<x.y.z> <commit-hash>' enthalten." >&2
    exit 1
fi
PATCH=$(git -C "$PROJECT_DIR" rev-list --count "$BASE_HASH..HEAD" 2>/dev/null || echo 0)
VERSION="${VERSION_BASE%.*}.${PATCH}"

echo "==> Skyview $VERSION (Basis $VERSION_BASE + $PATCH Commits) — Release-Build und .deb-Paketierung"

# 1. Konfigurieren (falls noch nicht geschehen oder Generator/CMakeLists geändert)
echo "==> CMake konfigurieren ($BUILD_DIR)"
# Alten Cache mit falschem Generator verwerfen
if [ -f "$BUILD_DIR/CMakeCache.txt" ] && ! grep -q "CMAKE_GENERATOR:INTERNAL=Ninja" "$BUILD_DIR/CMakeCache.txt" 2>/dev/null; then
    echo "    (alter Build-Cache gefunden — wird zurückgesetzt)"
    rm -rf "$BUILD_DIR"
fi
cmake -S "$PROJECT_DIR" -B "$BUILD_DIR" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DSKYVIEW_PACKAGE_VERSION="$VERSION" -DSKYVIEW_DISPLAY_VERSION="$VERSION"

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
