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
# VERSION nur bei Phasenwechsel anfassen, nie automatisch pro Commit.
VERSION_BASE=$(awk 'NR==1{print $1}' "$PROJECT_DIR/VERSION")
BASE_HASH=$(awk 'NR==1{print $2}' "$PROJECT_DIR/VERSION")
if ! echo "$VERSION_BASE" | grep -qE '^[0-9]+\.[0-9]+\.[0-9]+$' \
   || ! echo "$BASE_HASH" | grep -qE '^[0-9a-f]{7,40}$'; then
    echo "FEHLER: VERSION-Datei Zeile 1 muss '<x.y.z> <commit-hash>' sein, ist: '$VERSION_BASE $BASE_HASH'" >&2
    exit 1
fi
if ! git -C "$PROJECT_DIR" rev-parse --verify --quiet "$BASE_HASH^{commit}" >/dev/null; then
    echo "FEHLER: Basis-Commit $BASE_HASH nicht im lokalen Repo gefunden." >&2
    exit 1
fi
PATCH=$(git -C "$PROJECT_DIR" rev-list --count "$BASE_HASH..HEAD") || {
    echo "FEHLER: git rev-list fehlgeschlagen (git nicht im PATH?)." >&2
    exit 1
}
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
