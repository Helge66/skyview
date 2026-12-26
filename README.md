# skyview

Bilddatei-Viewer zur vorwiegend Darstellung von Astronomiebilddateien
(siehe `specs/mission.md`). Umsetzung in C/C++ mit nativer Qt6-GUI,
plattformübergreifend für Linux, Windows und macOS (siehe `specs/tech-stack.md`).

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
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 `
  "-DCMAKE_PREFIX_PATH=C:\Qt\6.8.3\msvc2022_64" `
  "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT\scripts\buildsystems\vcpkg.cmake" `
  -DVCPKG_TARGET_TRIPLET=x64-windows
cmake --build build --config Debug
```

Unter Linux/macOS:

```sh
cmake -S . -B build -G Ninja
cmake --build build
```

Ausführbare Datei: `build/skyview` (Linux/macOS), `build/Debug/skyview.exe`
(Windows mit Visual-Studio-Generator) bzw. `build/skyview.exe` (Windows mit Ninja).

## Tests

Unit-Tests (Qt Test, siehe `specs/tech-stack.md` „Test und Validierung"):

```sh
ctest --test-dir build -C Debug --output-on-failure
```

Die GUI-Tests laufen headless (`QT_QPA_PLATFORM=offscreen`, wird per CTest gesetzt). In der CI laufen die Tests automatisch nach dem Build auf Linux, Windows und macOS.

## Start und Debug in VS Code

1. Extensions installieren: **CMake Tools** und **C/C++** (siehe `.vscode/extensions.json`).
2. Projekt in VS Code öffnen.
3. CMake konfigurieren und bauen: Tasks `cmake-configure` und `cmake-build`.
4. Debug starten: F5 (Konfiguration „skyview (Debug)" in `.vscode/launch.json`).
   Unter Windows muss der `PATH` dort neben Qt auch auf das `bin`-Verzeichnis
   der vcpkg-Installation zeigen, damit Laufzeit-DLLs wie `tiff.dll` und
   `raw.dll` gefunden werden; den vcpkg-Pfad bei Bedarf an die eigene
   Installation anpassen.

## Kurzanleitung

Bedienung von skyview. **Regel (mission.md Kernprinzip 6):** Diese Kurzanleitung
ist die kurze, für Menschen lesbare Bedienungsbeschreibung — jede Änderung,
die eine neue Bedienung durch den Anwender erfährt (neue Features, Menüs,
Shortcuts, sichtbares UI-Verhalten), wird hier sofort dokumentiert
(siehe auch `specs/roadmap.md` Querschnitt).

**Ablauf im Überblick:** Bild öffnen (Datei → Öffnen… oder per Dateizuordnung)
→ Bild wird linear angezeigt, zoomen/verschieben mit der Maus → optional
Stretch (Autostretch oder Histogrammtransformation), Overlays und Messungen
zuschalten → Ergebnis **erst auf ausdrücklichen Wunsch speichern**
(Datei → Speichern / Speichern unter…); nichts wird ohne Rückfrage
überschrieben. Alle Details und Shortcuts siehe Liste unten.

- **Bild öffnen:** Datei → Öffnen… (Filter auf Bildformate, im Dialog auf
  „Alle Dateien (*)" umstellbar) oder Datei direkt über die Dateizuordnung
  öffnen.
- **Sprache (Phase 9):** Einstellungen → Allgemein → Sektion „Sprache":
  Deutsch/Englisch wählbar; Default = Systemsprache (Fallback Deutsch); nach
  der Auswahl werden alle Dialoge sofort live in der neuen Sprache ausgegeben,
  die Wahl wird persistiert. Menüreihenfolge in Einstellungen: Allgemein,
  Stretch, Overlay.
- **Speichern:** Datei → Speichern bzw. Speichern unter…
- **Zoom:** stufenlos über das Mausrad; Hineinzoomen durch Ziehen eines
  Auswahlfensters mit **Strg + linker Maustaste** (links nach rechts); Reset
  mit **Strg + linker Maustaste** von rechts nach links. Nach dem Zoom wird die
  Zoomstufe 1 s zentral als Prozent-Label angezeigt (100 % = 1 Bildpixel auf
  1 Monitorpixel).
- **Pan (Phase 6):** Bei gezoomtem Bild verschiebt die **linke Maustaste allein**
  den Ausschnitt (Bild folgt der Maus; Loslassen = Ausschnitt bleibt).
- **Einpassen:** Letterbox (Default) / Pillarbox umschalten — siehe
  Shortcut-Tabelle unten.
- **Farbkanäle:** RGB / Rot / Grün / Blau — siehe Shortcut-Tabelle unten.
- **Stretch (Phase 4):** Funktionen → Transformation → Histogrammtransformation
  öffnet das MTF-Funktionsfenster (nicht-modal — Anzeigefenster bleibt bedienbar;
  Parameter Schwarzpunkt/Mitteltöne/Weißpunkt mit 6 Nachkommastellen, Live-Vorschau,
  Reset-Button auf Default; OK übernimmt, Abbrechen verwirft); Autostretch
  schaltet die automatische Histogramm-Transformation an/aus (keine
  Manipulation, wird nicht gespeichert) — Shortcut **Strg+A**, Toolbar-Button
  **A** (Phase 8), Einstellung **auto/Link** unter Einstellungen → Stretch.
- **Histogramm (Phase 5):** Im MTF-Funktionsfenster wird oberhalb der Schieberegler
  das Histogramm des aktuell dargestellten Bildes als Liniengraph angezeigt
  (256 Bins, Kanal wählbar RGB oder einzeln R/G/B — bei Monobildern keine
  Kanalwahl; linear oder log10-Skala, Hover-Tooltip mit Y-Wert an der
  Maus-X-Position) plus
  die MTF-Streckkurve mit Markierungen bei Schwarzpunkt/Weißpunkt; aktualisiert
  sich live mit den Schiebereglern.
- **Histogramm-Leiste (Phase 6):** eigene Leiste zwischen Bildanzeige und
  Werkzeugleiste mit transparentem Hintergrund (der Fensterhintergrund scheint
  durch; das Bild liegt nicht dahinter) —
  **Einstellungen → Overlay → Sektion „Histogramm"**: an/aus (Default **aus**),
  **Log10** (Default **linear**), **16Bit** (Default **aus** = 256 Bins; an =
  65536 Bins, 1 Bin pro 16-Bit-Wert), **Kammfilter** (Default **aus**; an =
  D-Medianfilter Fenster 3 gegen Kammeffekt, nur Anzeige; 16Bit und Kammfilter gelten auch für das Histogramm im
  MTF-Funktionsfenster, Änderung 2026-12-18), Höhe 40–480 px (Default **120 px**).
- **Clipping-Overlay (Phase 6):** markiert Pixel am Helligkeitsrand des
  **angezeigten (ggf. gestreckten) Bilds** (blau = Schwarzpunkt, rot =
  Weißpunkt; User-Entscheid 2026-12-18) — **Einstellungen → Overlay → Sektion
  „Clipping"**: an/aus (Default **aus**), Schwarzpunkt < 0,05 %, Weißpunkt >
  99 % (bezogen auf 16-Bit-Max 65535). Reine Anzeige, kein Dirty-Flag.
- **Pixelanzeige / Messen (Phase 7):** Fährt der Mauszeiger über das Bild, werden
  rechts in der Werkzeugleiste die Farbwerte des Bildpunkts relativ angezeigt
  (R/G/B 0,000–1,000, 3 Nachkommastellen, **übereinander in drei Zeilen, 8 pt**;
  Graustufen R=G=B) — an/aus per **Strg+P** oder Checkbox „Pixel“ in
  Einstellungen → Overlay → Sektion „Messen“ (Default **an**).
- **Werkzeugleiste (Phase 8):** unten im Hauptfenster — links Toggle-Buttons
  **A** (Autostretch), **H** (Histogramm), **●** (Clipping, rot), **★**
  (Sterne-Detection, Funktion folgt in Phase 11); zentriert **<** **>**
  (vorheriges/nächstes Bild im Arbeitsverzeichnis, Wrap-Around); rechts daneben
  **🖌** (Werkzeugmenü, vorläufig ohne Funktion); dann die **Anzeige-Kurzinfo**
  (Phase 10: HQ-Status-Badge, darunter Auflösung und Pixelformat der
  **Quelldatei** — z. B. „8 Bit Int" für ein 8-Bit-JPEG, auch wenn intern mit
  16 Bit gearbeitet wird); ganz rechts die Pixelanzeige.
- **HQ Mode (Phase 10):** Einstellungen → Allgemein → Sektion „HQ Mode"
  (Default **aus**, persistiert). Bei **HQ an** werden >16-Bit-Quellen
  (FITS BITPIX 32/64/−32/−64, XISF UInt32/Float, TIFF 32 Bit Float)
  verlustfrei als Float geladen, bearbeitet (Histogramm, MTF/Autostretch,
  Clipping) und gespeichert; ≤16-Bit-Quellen bleiben immer in der
  16-Bit-Pipeline. **Speichern** schreibt exakt im Einleseformat und
  Einlese-Pixelformat der Quelldatei; **Speichern unter…** erlaubt wahlfreies
  Dateiformat + Pixelformat (Default = Einleseformat; bei reinen 8-Bit-Formaten
  wie JPEG/BMP/HEIF/ARW ist die Pixelformat-Wahl inaktiv).
  Toggle-Buttons übernehmen beim Start den persistierten Menü-Wert; ein Klick
  auf einen Button wird nicht persistiert und ändert nicht die Menü-Checkbox
  (User-Entscheid 2026-12-19).
- Alle Einstellungen (inkl. Autostretch unter Einstellungen → Stretch) werden
  persistiert (QSettings). Sektionen im Menü „Einstellungen" sind sichtbar
  getrennt und tragen zentrierte Kurzüberschriften.
- **Menü-Verdrahtung (Phase 9):** Jeder Menüpunkt mit Shortcut zeigt die
  Tastenkombination als **grauen** Hinweis rechts im Menü (User-Entscheid
  2026-12-19). Menü **„Anzeige“**: Farbkanäle RGB/Rot/Grün/Blau (**Strg+1–4**,
  exklusiv) und Einpassen Letterbox/Pillarbox (**Strg+L**). Die An/Aus-Toggles
  sitzen direkt an den Einstellungs-Zeilen (keine Dopplung unter „Funktionen“):
  **Strg+A** an der „auto“-Zeile in Einstellungen → Stretch („Link“ liegt
  darunter, ohne Shortcut), **Strg+H**/**Strg+C**/**Strg+P** an den
  Sektionen Histogramm/Clipping/Messen unter Einstellungen → Overlay,
  **Strg+Shift+S** an der neuen Sektion „Sternanalyse“ unter Einstellungen → Overlay.
  Einstellungen → Allgemein enthält außerdem die Sektionen **„Sprache“** (Sprachwahl)
  und **„Werkzeugleiste“** (pro Toolbar-Button — A, H, Clipping, Sternanalyse, Bildwechsel,
  Werkzeugmenü — eine persistierte Checkbox zum Ein-/Ausblenden, Default alle
  sichtbar; die Pixelanzeige steuerst du wie bisher über Overlay → Messen → „Pixel“).
  Datei-Menü: Öffnen **Strg+O**, Speichern **Strg+S**, Speichern unter
  **Strg+Alt+S**.

### Shortcut-Tabelle

Zentrale gepflegte Liste aller Shortcutkeys (globale Shortcut-Regel siehe
`specs/roadmap.md` Querschnitt — Änderungen nur mit User-Zustimmung):

| Funktion | Taste | Aktiv ab |
|---|---|---|
| Farbkanal RGB | Strg+1 | Phase 6 (zuvor `1`) |
| Farbkanal Rot | Strg+2 | Phase 6 (zuvor `2`) |
| Farbkanal Grün | Strg+3 | Phase 6 (zuvor `3`) |
| Farbkanal Blau | Strg+4 | Phase 6 (zuvor `4`) |
| Letterbox/Pillarbox umschalten | Strg+L | Phase 6 (zuvor `P`, dann Strg+P; seit 2026-12-18 Strg+L, da Strg+P an Pixelanzeige) |
| Datei → Öffnen | Strg+O | Phase 9 |
| Datei → Speichern | Strg+S | Phase 9 |
| Datei → Speichern unter | Strg+Alt+S | Phase 9 (zuvor Strg+Shift+S, Änderung 2026-12-18: Strg+Shift+S geht an Sterne-Detection) |
| Autostretch an/aus | Strg+A | Phase 6 (AG1); Menü-Hinweis Phase 9 |
| Histogramm an/aus | Strg+H | Phase 6 (Shortcut), Phase 9 (Menü-Hinweis); zuvor F2, Änderung 2026-12-18 |
| Clipping-Overlay an/aus | Strg+C | Phase 6 (Shortcut), Phase 9 (Menü-Hinweis); zuvor F3, Änderung 2026-12-18 |
| Sterne-Detection an/aus | Strg+Shift+S | Phase 8 (Toolbar), Phase 9 (Menü-Hinweis); User-Entscheid 2026-12-18: zuvor Strg+S — Kollision mit Speichern |
| Pixelanzeige (Messen) an/aus | Strg+P | Phase 7 (zuvor Strg+M, Änderung 2026-12-18) |

Hinweis (User-Entscheid 2026-12-19): Unter **Einstellungen** tragen nur die
Sektions-Zeilen einen Shortcut (Strg+A/H/C/P, Strg+Shift+S) — als grauer Hinweis
**inline rechts direkt hinter der Funktions-Checkbox** sichtbar (bei Sektions-Zeilen
als graues Label im Zeilen-Widget, da Qt für Widget-Actions keinen Hinweis malt);
die Untermenüs (Stretch, Overlay)
und die Einträge Sprachwahl / Werkzeugleiste haben keine eigenen Shortcutkeys.
Shortcutkeys sind fest im Programm vorgegeben (User-Entscheid 2026-12-19) —
die aktuelle Belegung steht in dieser Shortcut-Tabelle.

## CI

GitHub Actions (`.github/workflows/build.yml`) baut bei jedem Push/PR auf
Linux, Windows und macOS.

## Dokumentation

- `CLASS-DIAGRAM.md` — Klassen-/Strukturdiagramm der Anwendung mit Kurzbeschreibung
- `konzepte/MTF-Transformation.md` — Konzept (Mathematik, Randbedingungen) der MTF-/Histogramm-Transformation aus Phase 4
- `specs/mission.md` — Zweck und Kernprinzipien
- `specs/roadmap.md` — Phasenplan (Phase 0: Entwicklungsumgebung, Phase 1: Release 0.1.0, Phase 2: Release 0.2.0)
- `specs/tech-stack.md` — Tech Stack
- `specs/2026-12-03-phase0-dev-env/` — Feature-Doku Phase 0
- `specs/2026-12-03-phase1-fits-gui/` — Feature-Doku Phase 1
- `specs/2026-12-11-phase2-load-save/` — Feature-Doku Phase 2
- `specs/2026-12-12-phase3-display/` — Feature-Doku Phase 3
- `specs/2026-12-13-phase4-stretch-mtf/` — Feature-Doku Phase 4
- `specs/2026-12-13-phase5-histogram/` — Feature-Doku Phase 5
- `specs/2026-12-13-phase6-overlays/` — Feature-Doku Phase 6
- `specs/2026-12-18-phase7-pixelanzeige/` — Feature-Doku Phase 7 (Pixelanzeige/Messen)
- `specs/2026-12-19-phase8-toolbar/` — Feature-Doku Phase 8 (Werkzeugleiste)
- `specs/2026-12-19-phase9-menu-wiring/` — Feature-Doku Phase 9 (Menü-Verdrahtung)
