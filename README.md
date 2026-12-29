# skyview

Bilddatei-Viewer zur vorwiegend Darstellung von Astronomiebilddateien
(siehe `specs/mission.md`). Umsetzung in C/C++ mit nativer Qt6-GUI,
plattformübergreifend für Linux, Windows und macOS (siehe `specs/tech-stack.md`).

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

Bedienung von skyview. **Regel (mission.md Kernprinzip 6):** Diese Kurzanleitung
ist die kurze, für Menschen lesbare Bedienungsbeschreibung — jede Änderung,
die eine neue Bedienung durch den Anwender erfährt (neue Features, Menüs,
Shortcuts, sichtbares UI-Verhalten), wird hier sofort dokumentiert.

**Ablauf im Überblick:** Bild öffnen (Datei → Öffnen… oder per Dateizuordnung)
→ Bild wird linear angezeigt, zoomen/verschieben mit der Maus → optional
Stretch (Autostretch oder Histogrammtransformation), Overlays und Messungen
zuschalten → Ergebnis **erst auf ausdrücklichen Wunsch speichern**
(Datei → Speichern / Speichern unter…); nichts wird ohne Rückfrage
überschrieben. Alle Details und Shortcuts siehe Liste unten.

- **Bild öffnen:** Datei → Öffnen… (Filter auf Bildformate, im Dialog auf
  „Alle Dateien (*)" umstellbar) oder Datei direkt über die Dateizuordnung
  öffnen.
- **Sprache:** Einstellungen → Allgemein → Sektion „Sprache":
  Deutsch/Englisch wählbar; Default = Systemsprache (Fallback Deutsch); nach
  der Auswahl werden alle Dialoge sofort live in der neuen Sprache ausgegeben,
  die Wahl wird persistiert. Menüreihenfolge in Einstellungen: Allgemein,
  Stretch, Overlay.
- **Speichern:** Datei → Speichern bzw. Speichern unter…
- **Bildwechsel im Arbeitsverzeichnis:** Buttons **<** **>** in der Werkzeugleiste
  (zentriert) oder die Shortcuts **←** (Pfeiltaste links) / **→** (Pfeiltaste
  rechts), mit Wrap-Around; siehe Shortcut-Tabelle unten.
- **Zoom:** stufenlos über das Mausrad; Hineinzoomen durch Ziehen eines
  Auswahlfensters mit **Strg + linker Maustaste** (links nach rechts); Reset
  mit **Strg + linker Maustaste** von rechts nach links. Nach dem Zoom wird die
  Zoomstufe 1 s zentral als Prozent-Label angezeigt (100 % = 1 Bildpixel auf
  1 Monitorpixel).
- **Pan:** Bei gezoomtem Bild verschiebt die **linke Maustaste allein**
  den Ausschnitt (Bild folgt der Maus; Loslassen = Ausschnitt bleibt).
- **Einpassen:** Letterbox (Default) / Pillarbox umschalten — siehe
  Shortcut-Tabelle unten.
- **Farbkanäle:** RGB / Rot / Grün / Blau — siehe Shortcut-Tabelle unten.
- **Stretch:** Funktionen → Transformation → Histogrammtransformation
  öffnet das MTF-Funktionsfenster (nicht-modal — Anzeigefenster bleibt bedienbar;
  Parameter Schwarzpunkt/Mitteltöne/Weißpunkt mit 6 Nachkommastellen, Live-Vorschau,
  Reset-Button auf Default links, **„Anwenden"-Button direkt links neben OK**;
  OK übernimmt, Abbrechen verwirft); Autostretch
  schaltet die automatische Histogramm-Transformation an/aus (keine
  Manipulation, wird nicht gespeichert) — Shortcut **Strg+A**, Toolbar-Button
  **A**, Einstellung **auto/Link** unter Einstellungen → Stretch.
- **Historie (Phase 11):** Funktionen → **Historie…** (erster Eintrag im Menü
  Funktionen) zeigt die Liste aller bestätigten Manipulationen des aktuellen
  Bildes (z. B. MTF-Streckung mit s/m/h und Kanälen), **neueste Änderung oben**
  (max. 10 Zeilen sichtbar, danach Rollbalken). Auswahl eines Stands +
  **Anwenden** stellt das Bild bis zu diesem Stand wieder her, löscht die jüngere
  Historie und schließt den Dialog; **Schließen** schließt ohne Änderung. Beim Laden
  eines neuen Bildes wird die Historie gelöscht. Autostretch allein erscheint nicht in
  der Historie (keine Manipulation); wird bei aktivem Autostretch eine Transformation
  auf dem gestreckten Bild angewendet, wird Autostretch als eigener erster Eintrag
  in die Historie aufgenommen. Während der MTF-Bearbeitung zeigt die
  Bildanzeige die Live-Vorschau.
- **Histogramm:** Im MTF-Funktionsfenster wird oberhalb der Schieberegler
  das Histogramm des aktuell dargestellten Bildes als Liniengraph angezeigt
  (256 Bins, Kanal wählbar RGB oder einzeln R/G/B — bei Monobildern keine
  Kanalwahl; linear oder log10-Skala, Hover-Tooltip mit Y-Wert an der
  Maus-X-Position) plus
  die MTF-Streckkurve mit Markierungen bei Schwarzpunkt/Weißpunkt; aktualisiert
  sich live mit den Schiebereglern.
- **Histogramm-Leiste:** eigene Leiste zwischen Bildanzeige und
  Werkzeugleiste mit transparentem Hintergrund (der Fensterhintergrund scheint
  durch; das Bild liegt nicht dahinter) —
  **Einstellungen → Overlay → Sektion „Histogramm"**: an/aus (Default **aus**),
  **Log10** (Default **linear**, Y-Achse), **Helligkeitsstufen (X-Achse)**
  (Default **aus**, X-Achse linear mit 10 Teilstrichen in Helligkeitsstufen
  beschriftet — Skala je nach 16Bit: 0–255 bei 256 Bins, 0–65535 bei 65536 Bins;
  letzter Wert rechtsbündig; Phase 13), **16Bit** (Default **aus** =
  256 Bins; an = 65536 Bins, 1 Bin pro 16-Bit-Wert), **Kammfilter** (Default
  **aus**; an =
  D-Medianfilter Fenster 3 gegen Kammeffekt, nur Anzeige; 16Bit und Kammfilter gelten auch für das Histogramm im
  MTF-Funktionsfenster, Änderung 2026-12-18), Höhe 40–480 px (Default **120 px**).
- **Clipping-Overlay:** markiert Pixel am Helligkeitsrand des
  **angezeigten (ggf. gestreckten) Bilds** (blau = Schwarzpunkt, rot =
  Weißpunkt; User-Entscheid 2026-12-18) — **Einstellungen → Overlay → Sektion
  „Clipping"**: an/aus (Default **aus**), Schwarzpunkt < 0,05 %, Weißpunkt >
  99 % (bezogen auf 16-Bit-Max 65535). Reine Anzeige, kein Dirty-Flag.
- **Pixelanzeige / Messen:** Fährt der Mauszeiger über das Bild, werden
  rechts in der Werkzeugleiste die Farbwerte des Bildpunkts relativ angezeigt
  (R/G/B 0,000–1,000, 3 Nachkommastellen, **übereinander in drei Zeilen, 8 pt**;
  Graustufen R=G=B) — an/aus per **Strg+P** oder Checkbox „Pixel“ in
  Einstellungen → Overlay → Sektion „Messen“ (Default **an**).
- **Bilddatei-Fenster (Phase 13 AG6):** optionales Panel **rechts** mit den
  Bilddateien des Arbeitsverzeichnisses (nur von skyview lesbare Formate),
  sortierbar nach **Name** und **Dateityp** (Klick auf die Spaltenköpfe),
  Rollbalken rechts; der **aktuell angezeigte Eintrag ist markiert** (synchron
  zu **<**/**>**), **Klick auf einen Eintrag lädt die Datei**. Das Panel ist
  **in X (Breite) über den Splitter änderbar**; die Breite wird als Vorgabe
  für das nächste Öffnen persistiert. **Einstellungen → Allgemein → Sektion
  „Bilddateien"** (liegt über „Werkzeugleiste") enthält beide persistierten
  Parameter: Checkbox **„Bilddatei-Fenster anzeigen"** (an/aus, Default **aus**,
  persistiert `filepanel/visible`) und **„Breite"** (120–480 px, Default 200 px,
  persistiert `filepanel/width`). An/aus außerdem über den Toolbar-Toggle **📁**
  oder **Strg+F** — beide wirken **nur für die aktuelle Sitzung** (nicht
  persistiert). Ob der 📁-Toggle in der Werkzeugleiste **angezeigt** wird,
  steuert die persistierte Checkbox **„Bilddatei-Fenster (📁)"** unter
  **Einstellungen → Allgemein → Sektion „Werkzeugleiste"** (Default sichtbar).
  **Markieren/Löschen/Verschieben (Phase 12, User-Entscheid 2026-12-28):** Das
  Panel hat eine **eigene Menüleiste** mit drei Icon-Buttons in der Reihenfolge
  **Arbeitsverzeichnis wählen** (Ordner-Icon — wechselt das Arbeitsverzeichnis
  des Panels nach Ordnerwahl; alle Markierungen werden dabei demarkiert, das
  angezeigte Bild bleibt geladen), **Verschieben** (Verschiebe-Icon) und
  **Löschen** (Lösch-Icon). Solange **keine** Bilddatei markiert ist, sind der
  **Verschiebe- und der Lösch-Button ausgegraut**. **Strg + linke Maustaste**
  auf einen Dateinamen toggelt die **Markierung** dieser Datei (markierte
  Einträge sind in der Liste **fett mit eigenem Hintergrund hervorgehoben und
  damit deutlich von der Markierung des angezeigten Bildes unterschieden**;
  die Markierung bleibt
  über Bildwechsel hinaus erhalten, wird aber nicht persistiert; **beim Wechsel
  des Arbeitsverzeichnisses werden alle Markierungen demarkiert**). Der **Marker**
  (Cursor) in der Liste steht auf dem aktuell angezeigten Bild (bei **<**/**>**),
  lässt sich aber per **Mausklick** oder **Pfeiltasten ↑/↓** unabhängig vom
  angezeigten Bild auf einen anderen Dateinamen bewegen; **Strg+M** toggelt die
  Markierung des **Dateinamens unter dem Marker** (Korrektur 2026-12-29). **Strg +
  linke Maustaste + Ziehen** über Dateinamen markiert alle überfahrenen Einträge
  (Ergänzung 2026-12-29). **Rechte Maustaste** über der Liste öffnet ein
  **Kontextmenü**: **Alle markieren**, **Alle entmarkieren**, **Löschen…**
  (Einzeldatei unter dem Cursor, nach Rückfrage) und **Verschieben…**
  (Einzeldatei unter dem Cursor, mit Zielordner-Dialog). **Entf**
  (Löschtaste) oder der Lösch-Button löscht die markierten Dateien nach einer
  **Rückfrage** (Anzahl und Namen, positive Bestätigung erforderlich; Busy-Cursor
  während des Löschens); sind keine Dateien markiert, erscheint nur der Hinweis
  **„Keine Datei markiert"**. **Strg+V** oder der Verschiebe-Button öffnet einen
  **Zielordner-Dialog** (Directory-Modus; im Dialog kann per rechter Maustaste
  ein neues Verzeichnis angelegt werden) und **verschiebt** die markierten
  Dateien dorthin (nicht kopieren; Busy-Cursor während des Verschiebens); ohne
  Markierung ebenfalls nur kurzer Hinweis.
- **Werkzeugleiste:** unten im Hauptfenster — links Toggle-Buttons
  **A** (Autostretch), **H** (Histogramm), **●** (Clipping, rot), **★**
  (Sterne-Detection, noch ohne Funktion); zentriert **<** **>**
  (vorheriges/nächstes Bild im Arbeitsverzeichnis, Wrap-Around); rechts daneben
  **🖌** (Werkzeugmenü, vorläufig ohne Funktion); dann die **Anzeige-Kurzinfo**
  (HQ-Status-Badge, darunter Auflösung und Pixelformat der
  **Quelldatei** — z. B. „8 Bit Int" für ein 8-Bit-JPEG, auch wenn intern mit
  16 Bit gearbeitet wird); ganz rechts die Pixelanzeige.
- **HQ Mode:** Einstellungen → Allgemein → Sektion „HQ Mode"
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
- **Menü-Verdrahtung:** Jeder Menüpunkt mit Shortcut zeigt die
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
  Werkzeugmenü, Bilddatei-Fenster (📁) — eine persistierte Checkbox zum
  Ein-/Ausblenden des Toolbar-Toggles, Default sichtbar;
  die Pixelanzeige steuerst du wie bisher über Overlay → Messen → „Pixel“).
  Datei-Menü: Öffnen **Strg+O**, Speichern **Strg+S**, Speichern unter
  **Strg+Alt+S**.

### Shortcut-Tabelle

Zentrale gepflegte Liste aller Shortcutkeys (globale Shortcut-Regel siehe
`specs/roadmap.md` Querschnitt — Änderungen nur mit User-Zustimmung):

| Funktion | Taste | Hinweis |
|---|---|---|
| Farbkanal RGB | Strg+1 | zuvor `1` |
| Farbkanal Rot | Strg+2 | zuvor `2` |
| Farbkanal Grün | Strg+3 | zuvor `3` |
| Farbkanal Blau | Strg+4 | zuvor `4` |
| Letterbox/Pillarbox umschalten | Strg+L | zuvor `P`, dann Strg+P; seit 2026-12-18 Strg+L, da Strg+P an Pixelanzeige |
| Datei → Öffnen | Strg+O | |
| Datei → Speichern | Strg+S | |
| Datei → Speichern unter | Strg+Alt+S | zuvor Strg+Shift+S; seit 2026-12-18 an Sterne-Detection |
| Autostretch an/aus | Strg+A | Menü-Hinweis unter Einstellungen → Stretch |
| Histogramm an/aus | Strg+H | zuvor F2; Änderung 2026-12-18 |
| Clipping-Overlay an/aus | Strg+C | zuvor F3; Änderung 2026-12-18 |
| Sterne-Detection an/aus | Strg+Shift+S | User-Entscheid 2026-12-18: zuvor Strg+S — Kollision mit Speichern |
| Pixelanzeige (Messen) an/aus | Strg+P | zuvor Strg+M; Änderung 2026-12-18 |
| Bilddatei-Fenster an/aus | Strg+F | Phase 13 AG6; Menü-Hinweis unter Einstellungen → Allgemein → „Bilddateien" |
| Vorheriges Bild im Arbeitsverzeichnis | ← (Pfeiltaste links) | Phase 13, User-Entscheid 2026-12-27: genehmigte Ausnahme von der globalen Shortcut-Regel; Hinweis im Tooltip des < -Buttons |
| Nächstes Bild im Arbeitsverzeichnis | → (Pfeiltaste rechts) | Phase 13, User-Entscheid 2026-12-27: genehmigte Ausnahme von der globalen Shortcut-Regel; Hinweis im Tooltip des > -Buttons |
| Bilddatei in Liste markieren/demarkieren | Strg + linke Maustaste | Phase 12, User-Entscheid 2026-12-28: Toggle auf Dateinamen in der Bilddateiliste |
| Dateiname unter dem Marker markieren/demarkieren | Strg+M | Phase 12, User-Entscheid 2026-12-28; Korrektur 2026-12-29: Marker (↑/↓, Maus) statt angezeigtes Bild |
| Markierte Bilddateien löschen | Entf (Löschtaste) | Phase 12, User-Entscheid 2026-12-28: mit Rückfrage |
| Markierte Bilddateien verschieben | Strg+V | Phase 12, User-Entscheid 2026-12-28: Zielordner-Dialog |

Hinweis (User-Entscheid 2026-12-19): Unter **Einstellungen** tragen nur die
Sektions-Zeilen einen Shortcut (Strg+A/H/C/P, Strg+Shift+S, Strg+F) — als grauer Hinweis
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
- `konzepte/MTF-Transformation.md` — Konzept (Mathematik, Randbedingungen) der MTF-/Histogramm-Transformation
- `specs/mission.md` — Zweck und Kernprinzipien
- `specs/tech-stack.md` — Tech Stack
- `specs/` — ergänzende Projekt- und Feature-Dokumentation
