# skyview

Bilddatei-Viewer zur vorwiegend Darstellung von Astronomiebilddateien.
**Kurzbeschreibung und Shortcut-Tabelle siehe Handbuch `manual.md`**
(liegt im Repo-Root und wird als `/usr/share/doc/skyview/manual.md`
installiert; im Programm unter Hilfe → Handbuch angezeigt).

## Entwicklung mit KI und Spec-driven Development

Mein erstes Projekt mit KI-Unterstützung liegt hinter mir – und dabei habe ich
direkt einen neuen Ansatz ausprobiert: **Spec-driven Development (SDD)** zur
Steuerung der Entwicklung. Statt direkt in den Code einzusteigen oder der KI
vage Prompts zu geben, lag der Fokus zu Beginn voll auf einer sauberen,
strukturierten Spezifikation. Das hat den gesamten Prozess spürbar verändert:

- **Klare Leitplanken für die KI:** Durch präzise Vorgaben vorab lieferte die
  KI deutlich zuverlässigere und konsistentere Ergebnisse, statt ins Raten zu
  geraten.
- **Weniger Nacharbeit:** Da Architektur, Anforderungen und Arbeitspakete vor
  der Implementierung feststanden, mussten wir kaum Code verwerfen oder mühsam
  korrigieren.
- **Rollenwechsel in der Entwicklung:** Meine Arbeit hat sich stärker vom
  reinen Coden hin zum Durchdenken, Spezifizieren und Reviewen verlagert.

**Mein erstes Fazit:** Die Kombination aus KI und SDD funktioniert erstaunlich
gut. Der initiale Aufwand für eine gute Spezifikation zahlt sich in der
Umsetzung mehrfach durch Geschwindigkeit und Codequalität aus. Es braucht etwas
Umdenken, macht den Entwicklungsprozess aber extrem strukturiert.

## Voraussetzungen pro Plattform

### Linux (Ubuntu/Debian)

```sh
sudo apt install cmake ninja-build build-essential qt6-base-dev qt6-tools-dev libcfitsio-dev libtiff-dev libheif-dev libheif-plugin-ffmpegdec libraw-dev
```

### macOS

```sh
brew install cmake ninja qt6 cfitsio libtiff libheif libraw  # libheif inkl. ffmpeg-Decoder-Plugin für schnelle HEIF-Dekodierung
```

### Windows

- CMake und Visual Studio 2022 mit C++-Buildtools (MSVC); Ninja wird in der CI verwendet
- Qt6 (z. B. `pip install aqtinstall` und
  `aqt install-qt windows desktop 6.8.3 win64_msvc2022_64 --outputdir C:\Qt`)
- vcpkg mit `VCPKG_ROOT` als Pfad zum vcpkg-Verzeichnis
- Bibliotheken (PowerShell):
  `& "$env:VCPKG_ROOT\vcpkg.exe" install cfitsio:x64-windows tiff:x64-windows libheif:x64-windows libraw:x64-windows`
  (JPG/PNG/BMP über Qt, XISF mit eigenem Parser)

## Build

Unter Windows in PowerShell (für die VS-Code-Tasks muss `VCPKG_ROOT` ebenfalls
in der Umgebung gesetzt sein):

```powershell
cmake -S . -B build-debug -G "Visual Studio 17 2022" -A x64 `
  "-DCMAKE_PREFIX_PATH=C:\Qt\6.8.3\msvc2022_64" `
  "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT\scripts\buildsystems\vcpkg.cmake" `
  -DVCPKG_TARGET_TRIPLET=x64-windows
cmake --build build-debug --config Debug
```

Für den Windows-Installer wird zusätzlich ein Release-Build in `build-release`
benötigt:

```powershell
cmake -S . -B build-release -G "Visual Studio 17 2022" -A x64 `
  "-DCMAKE_PREFIX_PATH=C:\Qt\6.8.3\msvc2022_64" `
  "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT\scripts\buildsystems\vcpkg.cmake" `
  -DVCPKG_TARGET_TRIPLET=x64-windows
cmake --build build-release --config Release
.\packaging-win\build-installer.ps1
```

Unter Linux/macOS wird `build` verwendet:

```sh
cmake -S . -B build -G Ninja
cmake --build build
```

Ausführbare Datei: `build/skyview` (Linux/macOS), `build-debug/Debug/skyview.exe`
(Windows Debug) bzw. `build-release/Release/skyview.exe` (Windows Release).

## Tests 

Unit-Tests (Qt Test, siehe `specs/tech-stack.md` „Test und Validierung"): 

Windows:

```powershell
ctest --test-dir build-debug -C Debug --output-on-failure
```

Linux/macOS:

```sh
ctest --test-dir build --output-on-failure
```

Die GUI-Tests laufen headless (`QT_QPA_PLATFORM=offscreen`, wird per CTest gesetzt). In der CI laufen die Tests automatisch nach dem Build auf Linux, Windows und macOS.

## Start und Debug in VS Code

1. Extensions installieren: **CMake Tools** und **C/C++** (siehe `.vscode/extensions.json`).
2. Projekt in VS Code öffnen.
3. Bauen: Task `cmake: build (Debug)`; dieser konfiguriert automatisch
   `build-debug`. Zum Erstellen des Installers die Release-Tasks für
   `build-release` verwenden.
4. Debug starten: F5 (Konfiguration „skyview (Debug)" in `.vscode/launch.json`).
   Unter Windows muss der `PATH` dort neben Qt auch auf das `bin`-Verzeichnis
   der vcpkg-Installation zeigen, damit Laufzeit-DLLs wie `tiff.dll` und
   `raw.dll` gefunden werden; den vcpkg-Pfad bei Bedarf an die eigene
   Installation anpassen.

## Kurzanleitung

Die Bedienungsanleitung (Kurzbeschreibung, Bedienung, Shortcut-Tabelle) ist
in das Handbuch **`manual.md`** überführt (Phase 14, mission.md Kernprinzip 6/11):
siehe `manual.md` im Repo-Root — installiert als `/usr/share/doc/skyview/manual.md`,
im Programm unter **Hilfe → Handbuch** angezeigt.

## CI

GitHub Actions (`.github/workflows/build.yml`) baut bei jedem Push/PR auf
Linux, Windows und macOS.

## Dokumentation

- `manual.md` — Handbuch/Bedienungsanleitung (wird als `/usr/share/doc/skyview/manual.md` installiert)
- `CLASS-DIAGRAM.md` — Klassen-/Strukturdiagramm der Anwendung mit Kurzbeschreibung
- `konzepte/MTF-Transformation.md` — Konzept (Mathematik, Randbedingungen) der MTF-/Histogramm-Transformation
- `specs/mission.md` — Zweck und Kernprinzipien
- `specs/tech-stack.md` — Tech Stack
- `specs/` — ergänzende Projekt- und Feature-Dokumentation
