# skyview — Tech Stack

## Leitregel

Der Stack soll so schlank wie möglich sein: nach Möglichkeit
Standardbibliotheken, plattformübergreifend, leicht zu starten und zu bauen.

## Sprache und Build

- **C/C++** als Umsetzungssprache.
- Start und Debuggen direkt aus **VS Code**.
- Auslieferung als **ausführbare Datei**.
- Plattformübergreifend kompilierbar: **Linux, Windows und macOS**.

## Test und Validierung

- **Unit-Tests** werden zur Validierung eingesetzt. Framework: **Qt Test**
  (`Qt6::Test`) — Standardbibliothek der Qt6-Installation, passt zur
  Leitregel (schlanker Stack, keine Zusatzabhängigkeit).
- Ablage der Tests in `tests/`; Build und Ausführung über **CMake/CTest**
  (`enable_testing()` + `add_test`) — lokal sowie in der CI (GitHub Actions)
  auf allen drei Plattformen zusätzlich zum Build.
- Der CI-Workflow führt die Unit-Tests bei jedem Push/PR aus; rot = Build
  fehlgeschlagen.
- GUI-nahe Aspekte (Fenstergröße, Dialoge, Anzeige) werden soweit
  automatisiert testbar geprüft; die manuelle Endprüfung pro Phase bleibt
  über die jeweilige `validation.md` dokumentiert.
- Reales Testbild für die Stretch-Phase 4 (manuelle Endprüfung und große
  Stretch-Tests): `testdata/linear-rgb-32f.fit`.

## Grafische Oberfläche

- **Native integrierte GUI** — kein Web-Service.
- Nach Möglichkeit **Standardbibliotheken** verwenden.
- **Busy-Cursor:** Während automatischer Aktivitäten (Lesen, Schreiben,
  Prozessieren), in denen der Anwender das Programm nicht bedienen kann, wird
  ein Warte-Cursor angezeigt (`QGuiApplication::setOverrideCursor` /
  `restoreOverrideCursor`).
- **Plattform-Theme & Color Scheme:** Die GUI übernimmt Themes/Stil und
  Color Scheme des Users (Linux (Ubuntu etc.), Windows, macOS) über das
  Qt-Standardverhalten — kein `setStyle`/eigenes Stylesheet; **keine
  Farbvorgabe, Systemvorgabe** (User-Entscheid 2026-12-26). Einzige
  Ausnahme: die Bildfläche selbst (`ImageView`) ist schwarz; die Letterbox-/
  Pillarbox-Balken folgen der System-Palette (Window).
- **Programm-Icon:** eigenes Icon (`resources/icon.svg`, Motiv: Nachthimmel
  mit Sternen und Teleskop), eingebettet als Qt-Ressource; plattformspezifisch
  `icon.ico` (Windows, in die exe via .rc) und `icon.icns` (macOS).
- UI-Sprachen: **Deutsch** und **Englisch**; Default = **Systemspracheinstellung**
  (Fallback Deutsch, User-Entscheid 2026-12-19); Wahl über
  Einstellungen → Allgemein → Sektion „Sprache" (Phase 9).
- Alle Dialogfenster werden in der gewählten UI-Sprache ausgegeben —
  einschließlich **Text, Buttons und Fehlermeldungen**. Auch die
  Qt-Standard-Buttons (OK, Abbrechen, Ja, Nein …) werden über die
  Qt-eigenen Übersetzungen (`qtbase_de.qm` / `qtbase_en.qm`) lokalisiert,
  nicht hartkodiert.

## Bedienung und Shortcuts

- Jede Funktion (Menüpunkt) und jedes Ein-/Ausschalten ist über einen
  Shortcutkey aufrufbar (roadmap.md Querschnitt): Strg/Alt/Shift + Buchstabe
  oder Zahl, oder F1–F12 (falls frei). Neue Shortcutkeys nur mit Zustimmung des
  Users. **Individuelle Belegung gibt es nicht** — Shortcutkeys sind fest im
  Programm vorgegeben (User-Entscheid 2026-12-19, Phase 9 AG5 gestrichen).

### Belegung

Die gepflegte Belegung aller Shortcutkeys steht in der **Shortcut-Tabelle**
(ab Phase 14 in `manual.md`, bis dahin `README.md` Abschnitt Kurzanleitung —
siehe roadmap.md Phase 14) — dort werden Belegung und Änderungen
eingetragen. Änderungen nur mit User-Zustimmung (globale Shortcut-Regel).

Menü-Hinweise: Jeder Menüpunkt mit Shortcut zeigt diesen grau rechts im Menü
(Qt-Standard via `QAction::setShortcut`); Toolbar-Buttons zeigen ihn zusätzlich
im Tooltip. Gilt ab Phase 9 (Menü-Verdrahtung); Quelle der Belegung ist die
Shortcut-Tabelle (ab Phase 14 in `manual.md`, bis dahin `README.md` Abschnitt Kurzanleitung).

Entscheidungsregeln (Rückfrage-Regel, Globale Shortcut-Regel) siehe
`roadmap.md` Querschnitt — konstruktive Entscheidungen von Tragweite
(Spec-Abweichungen, Workarounds, sichtbares UI-Verhalten, Namen/Testdaten)
werden vor Umsetzung dem User zur Zustimmung vorgelegt.

## Architektur

- **Modular und übersichtlich** aufgebaut.
- Definierte Schnittstellen für den Datenaustausch zwischen **GUI,
  Dateizugriff, Bildmanipulationen und Funktionen**.
- Mehrere Programminstanzen sind möglich (Voraussetzung für den
  Synchronbetrieb).
- **Klassendiagramm:** `CLASS-DIAGRAM.md` im Projekt-Root dokumentiert die
  Klassen und Strukturen (inkl. der Schnittstellen aus § Architektur) mit
  Kurzbeschreibung und wird bei jeder Änderung aktuell gehalten.
- **MCP-Schnittstelle (Phase 16):** skyview ist selbst MCP-Server (stdio **und**
  bei aktivem MCP lokaler Socket: Unix-Domain-Socket/Named Pipe, optional TCP
  127.0.0.1 — User-Entscheid 2026-12-30; SDK Neumann-Labs/mcp-cpp, Source in
  `src/mcp/`) und definiert dafür eine
  eigene, menschenlesbare Schnittstelle (MCP-Tools: Toggles Autostretch/Debayer/
  Clipping, Lesen `m_current`/`m_Process`/`m_original` inkl. Historie/Metadaten,
  Kanalwahl RGB/R/G/B; nie persistierte Einstellungen ändern; dateibezogene
  Zugriffe nur innerhalb/unterhalb des Arbeitsverzeichnisses, nie Arbeitsverzeichnis
  wählen) — Konzept `konzepte/MCP-Server.md`, Spec roadmap.md Phase 16,
  mission.md Kernprinzip 13.
- **Histogramm:** eigenes wiederverwendbares Widget `HistogramWidget`
  (256 Bins, 16-Bit-Werte per >>8 aggregiert, Darstellung als Liniengraph,
  Kanalwahl über Farb-Checkboxen RGB (Linien in Kanal-Farbe; abgewählte Kanäle
  dunkler, nicht ausgeblendet)/R/G/B — bei Monobildern keine Kanalwahl
  (Checkboxen deaktiviert), Hover-Tooltip mit
  Y-Wert an der Maus-X-Position, linear oder Y-Achse log10-skaliert, optional
  halbtransparent für Overlays), einbindbar in Funktionsfenster und Overlays
  (ab Phase 5, siehe roadmap.md). **In der Phase-6-Hauptfenster-Leiste**
  (zwischen Bildanzeige und Werkzeugleiste, kein Overlay im Bild) wird die
  Komponente ohne Kanalauswahl (Histogramm folgt der Anzeige inkl. Strg+1–4)
  und ohne eigene linear/log10-Umschaltung verwendet — Skalierung und Höhe
  (40–480 px, Default 120 px) gemäß **Einstellungen → Overlay → Sektion
  „Histogramm“** (Default **linear**), Hintergrund = Farbe der Letterbox-/
  Pillarbox-Balken des Viewports; siehe roadmap.md Phase 6.

### Interne Schnittstellen (Verträge)

| Schnittstelle | Datei | Vertrag |
|---|---|---|
| `IImageLoader` | `src/IImageLoader.h` | `load(path)` liefert `ImageDocument` inkl. Metadaten; Fehler als `SkyviewError` mit Funktionsname. GUI kennt nur diese Schnittstelle. |
| `IImageWriter` | `src/IImageWriter.h` | `save(document, path)` schreibt Bilddaten + Metadaten; wirft `SkyviewError`. |
| `ImageDocument` | `src/ImageDocument.h` | Bild (`QImage`) + Metadaten + Quellpfad + Formatkennung; Dirty-Flag-Schnittstelle `isDirty()/setDirty()` (Schnittstelle ab Phase 1, Manipulations-Tracking aktiv ab Phase 4). |
| `SkyviewError` | `src/SkyviewError.h` | Fehler mit `function()` (fehlerliefernde Funktion) + `message()`; wird von `ErrorDialog` als Klartext-Dialog angezeigt. |
| `ImageIO` | `src/ImageIO.*` | Format-Dispatcher: Erkennung per Magic/Endung, `load`/`save` delegieren an Loader/Writer. |
| `MainWindow::openFile` | `src/MainWindow.*` | Verbindet GUI mit `ImageIO`; fängt `SkyviewError` ab → `ErrorDialog`. |

### Modulzuordnung (aktueller Stand)

| Modul | Datei(en) | Phase |
|---|---|---|
| Einstieg, CLI, i18n-Setup | `src/main.cpp`, `translations/*.ts` | 1 |
| Hauptfenster, Menü, Werkzeugleiste, Dateidialog, Speichern | `src/MainWindow.*` | 1 (Grundgerüst) / 2 |
| Bildanzeigebereich | `src/ImageView.*` | 1 |
| Fehlerdialog (Querschnitt) | `src/ErrorDialog.*`, `src/SkyviewError.h` | 1 |
| Bildmodell inkl. Dirty-Flag | `src/ImageDocument.h` | 1 (aktiv ab Phase 4) |
| FITS-Loader/Writer (cfitsio) | `src/FitsLoader.*`, `src/FitsWriter.*` | 1 / 2 |
| Format-Dispatcher | `src/ImageIO.*` | 2 |
| Loader/Writer JPG/PNG/BMP (Qt `QImage`) | `src/QtImageLoader.*`, `src/QtImageWriter.*` | 2 |
| Loader/Writer TIFF (libtiff) | `src/TiffLoader.*`, `src/TiffWriter.*` | 2 |
| Loader/Writer HEIF (libheif, HEVC/x265) | `src/HeifLoader.*`, `src/HeifWriter.*` | 2 |
| Loader ARW (libraw) / Writer ARW (TIFF-Container, best effort) | `src/ArwLoader.*`, `src/ArwWriter.*` | 2 |
| Loader/Writer XISF (eigener Parser/Serializer) | `src/XisfLoader.*`, `src/XisfWriter.*` | 2 |
| Unit-Tests (Qt Test, CTest) | `tests/tst_*.cpp` | ab Phase 1 (Querschnitt) |
| Histogramm-Transformation (manuell + Autostretch) als MTF (Midtone Transfer Function), siehe `konzepte/MTF-Transformation.md` — Konzeptänderungen (mathematisch) werden dort gepflegt. Manueller Stretch: Funktionsfenster unter Funktionen → Transformation → Histogrammtransformation mit Parametern Schwarzpunkt/Mitteltöne/Weißpunkt (s/m/h), Live-Anwendung auf das aktuelle Bild, OK übernimmt / Abbrechen verwirft die Änderung | manipuliert `ImageDocument`, setzt Dirty-Flag (Autostretch nicht) | 4 |
| HQ Mode (High Quality Mode, >16-Bit-Quellen als Float) | liest/speichert `ImageDocument` verlustfrei als `Format_RGBX32FPx4` | 10 |
| Debayering (Bayer-Rohbilder entmosaikieren; fundamentaler Eingriff auf die Bilddaten — Umsetzung beim Einlesen auf `m_original`, kein History-Eintrag, kein Dirty-Flag, analog Autostretch; Toggle lädt Datei neu) | manipuliert `m_original` beim Einlesen, Erkennung über Dateityp/Metadaten | 15 |
| Sättigung | manipuliert `ImageDocument`, setzt Dirty-Flag | 19 |
| Curves Transformation | manipuliert `ImageDocument`, setzt Dirty-Flag | 21 |
| Generalised Hyperbolic Stretch (GHS) | manipuliert `ImageDocument`, setzt Dirty-Flag | 22 |
| Arc-Sinus-Transformation | manipuliert `ImageDocument`, setzt Dirty-Flag | 23 |
| Manipulationshistorie (OriginalDocument + History, deterministisches Replay, Menü Funktionen → Historie) | `m_original` ( abgeleitet von `ImageDocument`) + `m_current`/`m_Process`; setzt Dirty-Flag bei Manipulationen | 11 |
| Bilddateifenster: Markieren, Löschen, Verschieben | Dateiliste im Bilddatei-Fenster (Kernprinzip 9/10) | 12 |
| Histogramm-/MTF-Verbesserungen (Kammfilter, MTF-Details, Sprachauswahl-Dropdown) | Anzeige/Dialog-Verbesserungen; Kammfilter nur Anzeige | 13 |
| Sternenerkennung (Peak-Detection, FWHM/HFR/Elongation) | Analyse auf `ImageDocument` (angezeigtes Bild) | 17 |
| Tilt | Analyse-Overlay auf `ImageDocument` (nutzt Sternenerkennung Phase 17) | 18 |
| Platesolve | Analyse-Overlay auf `ImageDocument` | 24 |
| Synchronbetrieb (ViewSync/ProcSync) | mehrere Instanzen | 20 |
| MCP Server integration (skyview als MCP-Server, stdio, SDK Neumann-Labs/mcp-cpp; Konzept `konzepte/MCP-Server.md`, roadmap.md Phase 16) | MCP-Server-Modul in skyview (geplant im Unterverzeichnis `src/mcp/`): liest `m_original`/`m_current`/`m_Process` inkl. Historie/Metadaten, bedient nicht-persistierende Toggles (Autostretch/Debayer/Clipping) und Kanalwahl, Einlesen/„Speichern unter“ von Bilddateien; **nie** QSettings ändern; dateibezogene Zugriffe nur relative Pfade innerhalb/unterhalb des Arbeitsverzeichnisses, nie Quelldatei überschreiben, nie Arbeitsverzeichnis wählen | 16 |

## Datenformate und Persistenz

- Einlesen und Speichern von **FIT, XISF, HEIF, TIFF, JPG, PNG, BMP, ARW**.
- Bildformat-Bibliotheken (Systempakete, plattformübergreifend): **cfitsio**
  (FIT), **libtiff** (TIFF), **libheif** (HEIF), **libraw** (ARW); JPG/PNG/BMP
  über Qt `QImage`; XISF mit eigenem Parser/Writer (offenes Format).
- HEIF-Dekodierung bevorzugt das **ffmpeg-Decoder-Plugin** (`libheif-plugin-ffmpegdec`),
  fällt sonst auf libde265 zurück — deutlich schneller bei großen Bildern.
- Bilddaten und **Metadaten** werden gemeinsam gespeichert.
- **16-Bit-Pipeline (2026-12-13):** `ImageDocument` hält 16 Bit pro Kanal
  (`Format_RGBX64`/`Format_Grayscale16`). Verbindlich für alle Formate mit
  >8 Bit Quelldaten: **FIT, XISF (UInt16/Float32), TIFF (16/32 Bit), ARW**
  (volle Quell-Range linear, kein Crush). Reine 8-Bit-Formate (**JPG, PNG,
  BMP, HEIF**) genügen verlustfreie Hochskalierung ×257 — echte 16-Bit-
  Verarbeitung dort nicht erforderlich. Nur Monitor-Anzeige und
  8-Bit-Zielformate quantisieren (Ausnahme Kernprinzip 5, siehe
  konzepte/MTF-Transformation.md §2.4.2).
- **Verlustfreiheit (mission.md Kernprinzip 5):** Loader/Writer dürfen weder
  die Auflösung skalieren noch die Qualität reduzieren; losslose Formate
  (FIT, XISF, TIFF, PNG, BMP) verlustfrei schreiben. Nur die Monitor-Anzeige
  darf durch die Hardware verlustbehaftet sein.
- Bei der Auswahl einer Bilddatei wird ein Filter der möglichen Bildformate
  (Extension) verwendet; während der Auswahl ist auf alle Formate (*)
  umstellbar.

## Versionierung und Repository

- Versionierung nach **SemVer**: Hauptversionsnummer.Nebenversionsnummer.Korrekturversionsnummer.
  Gilt **ab Phase 1** (erstes auslieferbares Release 0.1.0); Phase 0 ist reine
  Entwicklungsumgebung ohne Version.
- **Hochzähl-Regeln:**
  - **Major** (Hauptversionsnummer): Änderungen explizit durch Entwickler.
  - **Minor** (Nebenversionsnummer): neue Features, abwärtskompatibel.
  **Regel (User-Entscheid 2026-12-29, hebt das Bündel von 2026-12-16 auf):**
  Beim **Abschluss einer Phase** wird die Minor-Nummer auf die **Phasennummer**
  gesetzt (Phase 1 → 0.1.0, …, Phase 8 → 0.8.0, Phase 9 → 0.9.0, Phase 14 →
  **0.14.0**). Die alte Bündelung der Phasen 9–18 in ein gemeinsames Release
  0.9.0 ist aufgehoben.
  - **Patch** (Korrekturversionsnummer): Bugfixes, abwärtskompatibel — nach
    neuem Git-Commit.
- **Anzeige der Versionsnummer:** Die aktuelle SemVer-Version wird in der GUI
  unter dem Menüpunkt **„Hilfe → Über skyview"** zusammen mit den
  Programminformationen angezeigt.
- Langfristige Verwaltung auf **GitHub**, Projektstruktur entsprechend vorbereitet.

## Rahmenbedingungen

- Standardmonitore **12–50 Zoll**.
- Auflösungen **Full HD, WQHD, 4K UHD, 8K UHD**.
