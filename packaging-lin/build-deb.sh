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

# Volle Version nur fuers Packaging berechnen und in VERSION (Repo-Root)
# eintragen: VERSION-Datei enthaelt "<Major.Minor.Patch>". Patch ist kumulativ:
# alter Patch aus der lokalen VERSION-Datei + neue Commits seit dem letzten
# Packaging (HEAD-Hash in .last-package-hash gespeichert), mindestens aber +1
# pro Packaging-Lauf. Fallback beim ersten Lauf: Commits seit dem letzten
# Commit, der VERSION selbst geaendert hat. GitHub-Tags sind nicht beteiligt.
VERSION_BASE=$(tr -d '[:space:]' < "$PROJECT_DIR/VERSION")
if ! echo "$VERSION_BASE" | grep -qE '^[0-9]+\.[0-9]+\.[0-9]+$'; then
    echo "FEHLER: VERSION-Datei muss '<x.y.z>' enthalten, ist: '$VERSION_BASE'" >&2
    exit 1
fi
OLD_PATCH=${VERSION_BASE##*.}
LAST_HASH_FILE="$PROJECT_DIR/.last-package-hash"
if [ -f "$LAST_HASH_FILE" ]; then
    LAST_HASH=$(tr -d '[:space:]' < "$LAST_HASH_FILE")
    NEW_COMMITS=$(git -C "$PROJECT_DIR" rev-list --count "${LAST_HASH}..HEAD" 2>/dev/null) || NEW_COMMITS=0
else
    BASE_HASH=$(git -C "$PROJECT_DIR" log -1 --format=%H -- VERSION) || {
        echo "FEHLER: kein Commit fuer VERSION gefunden (git nicht im PATH?)." >&2
        exit 1
    }
    NEW_COMMITS=$(git -C "$PROJECT_DIR" rev-list --count "$BASE_HASH..HEAD") || {
        echo "FEHLER: git rev-list fehlgeschlagen." >&2
        exit 1
    }
fi
git -C "$PROJECT_DIR" rev-parse HEAD > "$LAST_HASH_FILE"
# Jeder Packaging-Lauf erhoeht den Patch um mindestens 1
if [ "$NEW_COMMITS" -lt 1 ]; then NEW_COMMITS=1; fi
PATCH=$((OLD_PATCH + NEW_COMMITS))
VERSION="${VERSION_BASE%.*}.${PATCH}"
# Volle Version in VERSION eintragen (Repo-Root), damit alle lokalen Repos
# nach pull synchron sind und Hilfe/Ueber + Handbuch sie anzeigen.
printf '%s\n' "$VERSION" > "$PROJECT_DIR/VERSION"

echo "==> Skyview $VERSION (Basis $VERSION_BASE, +$NEW_COMMITS neue Commits, Patch $OLD_PATCH -> $PATCH) — Release-Build und .deb-Paketierung"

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
