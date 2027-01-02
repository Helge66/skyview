# skyview — Klassen-/Strukturdiagramm

Stand: Phase 16 (MCP Server integration, Branch `feature/2026-12-30-phase16-mcp-server`; davor Phase 15: Debayer beim Einlesen auf m_original, keine History).
Quelle: `src/`, Schnittstellen gemäß `specs/tech-stack.md` § Architektur.

Gerendertes Bild: ![Klassendiagramm](class-diagram.svg)

```mermaid

```mermaid
classDiagram
    class MainWindow {
        -ImageView* m_view
        -unique_ptr~ImageDocument~ m_current (Phase 10 AG6: ehem. m_document; Phase 11: bestätigte Manipulationen landen hier)
        -unique_ptr~OriginalDocument~ m_original (Phase 11 AG1: ehem. unique_ptr~ImageDocument~, + Manipulationshistorie)
        -unique_ptr~ImageDocument~ m_Process (Phase 11 AG4: Bild während Manipulation, wird im Bild-Fenster angezeigt)
        -QImage m_mtfBase (Phase 11 AG4: Basis der MTF-Sitzung für die Vorschau)
        -QString m_workingDir
        -HistogramWidget* m_histogramBar (Phase 6 AG2: Leiste zw. Bild u. Werkzeugleiste)
        -QLabel* m_zoomLabel (Phase 6 AG4: Zoom-%-Overlay-Label im Viewport)
        -QLabel* m_pixelLabel (Phase 7: Pixelanzeige rechts in der Werkzeugleiste)
        -QToolBar* m_toolBar (Phase 8 AG1: Werkzeugleiste unten)
        -QPushButton* m_autoStretchBtn/m_histogramBtn/m_clippingBtn/m_starsBtn (Phase 8 AG2: Toggles A/H/●/★)
        -QPushButton* m_debayerBtn (Phase 15 AG4: Toggle B, Strg+B, nicht persistiert, ausgegraut wenn nicht möglich)
        -QPushButton* m_prevBtn/m_nextBtn (Phase 8 AG3: Bildwechsel < / >, Wrap-Around)
        -QPushButton* m_toolsMenuBtn (Phase 8 AG4: Werkzeugmenü, Platzhalter)
        +imageFilesInWorkingDir() QStringList (Phase 8 AG3)
        +loadAdjacentImage(direction) (Phase 8 AG3: < / > mit Wrap-Around)
        +setStarsVisible(on) (Phase 8 AG2: Sterne-Detection Toggle, UI only bis Phase 10)
        +setDebayerEnabled(on,persist) / debayerEnabled() (Phase 15 AG3: Menü-Checkbox, persistiert)
        +setDebayerPattern(idx,persist) / debayerPattern() (Phase 15 AG3: Dropdown, persistiert)
        +setDebayerAlgorithm(idx,persist) / debayerAlgorithm() (Phase 15 AG3: Dropdown, persistiert)
        +setDebayerActive(on) / debayerActive() (Phase 15: Toolbar-Toggle, nicht persistiert; lädt Datei mit neuer Debayer-Vorgabe neu, bei Dirty Rückfrage Verwerfen, gesperrt während Manipulation)
        +setDebayerAsk(on,persist) / debayerAsk() (Phase 15: Rückfrage-Checkbox, persistiert debayer/ask)
        +updateDebayerButtonState() (Phase 15: ausgrauen wenn kein Debayering möglich oder Manipulation läuft)
        +effectiveDebayerPattern() (Phase 15: Auto→Metadaten, manuell überschreibt)
        +loadFileUnchecked(path) (Phase 15: Laden ohne Dirty-Rückfrage, intern für Debayer-Neuladen)
        +openFile(path) bool
        +save() / saveAs() / saveTo(path) bool
        +workingDirectory() QString
        +openFileFilter() QString
        +versionString() / aboutText() QString
        +showManual() / +manualFilePath() / +licenseFileUrl() (Phase 14: Hilfe → Handbuch, manual.md gerendert; Lizenz-Link in Über skyview)
        +initLanguage(lang) / applyLanguage(lang,persist) / language() QString (Phase 9 AG3: statische Sprachverwaltung, Translatoren + Live-Wechsel; Default Systemsprache, persistiert QSettings)
        -QMenu* m_viewMenu (Phase 9 AG2: Menü „Anzeige“: Farbkanäle Strg+1–4, Einpassen Strg+L)
        -QAction* m_channelRgbAction…m_channelBAction/m_fitModeAction (Phase 9 AG2)
        -QAction* m_langDeAction/m_langEnAction (Phase 9 AG3: Allgemein → Sprache)
        -QHash~QString,QCheckBox*~ m_toolVisChecks / -QHash~QString,QList~QAction*~~ m_toolVisActions (Phase 9 AG4: Allgemein → Werkzeugleiste, persistierte Button-Sichtbarkeit)
        +setHistogramBarVisible(on) / setHistogramLogScale(on) / setHistogramHeight(px)
        +setPixelValuesVisible(on) (Phase 7: Pixelanzeige an/aus, Strg+P seit 2026-12-18, zuvor Strg+M)
        +showZoomPercent() (Phase 6 AG4, nach Debounce 300 ms, 1 s sichtbar)
    }
    class ImageView {
        -const ImageDocument* m_current (Phase 10 AG6: umbenannt)
        -QImage m_original (Phase 10 AG6: umbenannt, Clipping-Referenz)
        -FitMode m_fitMode
        -Channel m_channel
        -qreal m_scale
        -bool m_userZoomed
        -bool m_panning / m_dragging (Phase 6 AG3 Pan / Phase 3 Zoom-Auswahl)
        +setDocument(doc)
        +setFitMode(mode) / setChannel(channel)
        +zoomAt(factor, anchor) / zoomToRect(rect) / resetZoom()
        +fittedSize() / fitScale() / extractChannel() static
        +setClipping(on, blackFrac, whiteFrac) / applyClipping() static (Phase 6 AG5)
        +pixelValueAt(widgetPos, r, g, b) bool (Phase 7: Widget→Bildpixel, /m_scale)
        <<signal>> zoomChanged(scale) (Phase 6 AG4)
        <<signal>> channelChanged(channel) (Phase 6 AG2)
        <<signal>> pixelHovered(imagePos, r, g, b) (Phase 7: relative RGB-Werte unter dem Cursor)
    }
    class ImageDocument {
        -QImage m_image
        -QMap~QString,QString~ m_metadata
        -QString m_sourcePath / m_format
        -bool m_dirty
        -DebayerInfo m_debayerInfo (Phase 15 AG1)
        +image() / metadata() / sourcePath() / format()
        +isDirty() / setDirty(bool)
        +debayerInfo() / setDebayerInfo(info) (Phase 15 AG1)
    }
    class DebayerInfo {
        <<struct>>
        +bool possible (debayer-fähig erkannt)
        +BayerPattern pattern (None/RGGB/BGGR/GBRG/GRBG)
    }
    class BayerPattern {
        <<enumeration>>
        None / RGGB / BGGR / GBRG / GRBG
    }
    class Debayer {
        <<namespace>>
        +enum Algorithm { RCD, VNG4, AMAZE, AHD, DCB, HPHD, IGV, LMMSE, FastDebayer }
        +algorithms() QList~Algorithm~
        +algorithmName(a) QString
        +apply(mono, algo, pattern) QImage (Phase 15 AG2: Mono→RGB, 16-Bit + FPx4)
    }
    class OriginalDocument {
        -QList~Manipulation~ m_history (Phase 11: chronologische Manipulationen)
        +append(m) / history() / clearHistory() / truncateHistory(count)
        +replay() QImage (deterministisch: Original + History)
    }
    class Manipulation {
        +Type type (MtfStretch / Autostretch — Phase 15: Debayer ist KEIN History-Eintrag, Umsetzung beim Einlesen auf m_original)
        +MtfStretch::Parameters params + int channelMask
        +apply(img) QImage +description() QString
    }
    class HistoryDialog {
        +setHistory(list) +selectedIndex() <<signal>> applyRequested(index)
    }
    class MetadataDialog {
        +setDocument(doc, workingDir) +headerRowCount() (Phase 18 AG3: Information → Metadaten, Strg+M, nicht-modal)
    }
    OriginalDocument --|> ImageDocument : Phase 11 AG1
    Manipulation ..> MtfStretch : apply via applyToImage
    MainWindow ..> HistoryDialog : Funktionen → Historie (Phase 11 AG5)
    MainWindow ..> MetadataDialog : Information → Metadaten (Phase 18 AG3, QPointer, nicht-modal)
    MainWindow ..> colorModelOf : Phase 18 AG4 Farbmodell (MONO/RGB/RGBA/CMYK) in der Werkzeugleiste
    class ImageIO {
        <<static>>
        +load(path, hqMode) unique_ptr~ImageDocument~ (Phase 10: HQ Mode)
        +save(doc, path, pixelFormat) void (Phase 10 AG11)
        +supportedPixelFormats(format) / sourcePixelFormat(doc) (Phase 10 AG11)
        +supportedPatterns() / loadFilter() QString
    }
    class IImageLoader {
        <<interface>>
        +load(path, hqMode) unique_ptr~ImageDocument~ (Phase 10: HQ Mode)
    }
    class IImageWriter {
        <<interface>>
        +save(document, path) void
        +save(document, path, PixelFormat) void (Phase 10 AG11, Default ignoriert pf)
    }
    class PixelFormat {
        <<enumeration>>
        Source / Int8 / Int16 / Int32 / Float32 / Float64 (Phase 10 AG11)
    }
    class MtfStretch {
        <<namespace>>
        +isValid(p) bool
        +apply(x, p) double
        +applyInverse(y, p) double
        +applyToImage(image, p, channelMask) QImage
        +estimateAuto(image) AutoParameters
    }
    class StretchDialog {
        <<QDialog>>
        +parameters() Parameters
        +channelMask() int
        +parametersChanged(s,m,h,mask) signal
        +setPreviewImage(image) slot
    }
    class Histogram {
        <<namespace>>
        +compute(image, channel) Data
        +computeAll(image) ChannelData
        +logScale(count, max) double
    }
    class HistogramWidget {
        <<QWidget>>
        +setHistogram(ChannelData) void
        +setChannelMask(mask) void
        +setLogScale(on) void
        +setOverlayMode(on) void
        +setCurve(curve, s, h) void
        +hoverTextAt(pos) QString
    }
    class FilePanelWidget {
        <<QWidget>>
        +refresh(fileNames, currentFile) void
        +tree() QTreeWidget*
        +toolBar() QToolBar*
        +toggleFileSelected(name) void
        +isFileSelected(name) bool
        +selectedFiles() QStringList
        +deselectFile(name) void
        +clearSelection() void
        +selectAllFiles() void
        +buildContextMenu(pos) QMenu*
        +toggleCurrentFileSelected() void
        +removeFiles(dir, names) int <<static>>
        +moveFiles(dir, target, names) int <<static>>
        +fileSelected(fileName) signal
        +chooseWorkingDirRequested() signal
        +deleteSelectedRequested() signal
        +moveSelectedRequested() signal
        +deleteFileRequested(name) signal
        +moveFileRequested(name) signal
        -m_selectedFiles QSet<QString>
        -m_currentFile QString
    }
    class SkyviewError {
        +function() QString
        +message() QString
    }
    class ErrorDialog {
        <<static>>
        +show(parent, error) void
    }
    class FitsLoader / FitsWriter
    class QtImageLoader / QtImageWriter
    class TiffLoader / TiffWriter
    class HeifLoader / HeifWriter
    class ArwLoader / ArwWriter
    class XisfLoader / XisfWriter
    class McpServer {
        <<Phase 16 AG2/AG9, src/mcp/>>
        +start(window) / +stop() (stdio-QThread + HTTP 127.0.0.1 `/mcp`, Endpoint-Datei $XDG_RUNTIME_DIR/skyview-mcp.json)
        +isRunning() / +localPort() / +endpointFilePath()
        +createServer(bridge) unique_ptr~mcp::Server~
    }
    class McpBridge {
        <<Phase 16 AG3-AG5 + Phase 17 AG1-AG5, src/mcp/, QObject im GUI-Thread>>
        +handleToolJson(name,argsJson) QString (Q_INVOKABLE, queued aus MCP-Thread; 21 Tools)
    }
    class McpTools {
        <<Phase 16 AG2 + Phase 17, src/mcp/>>
        +toolDefinitions() / +toolDefinitionsJson(german)
    }
    class McpPathGuard {
        <<Phase 16 AG5, src/mcp/>>
        +resolveWithin(workingDir,relPath,absOut) bool (nur relativ, innerhalb Arbeitsverzeichnis)
    }
    class DirGuard {
        <<Phase 17 AG9, src/ (zentrale Prüffunktion, Nachfolger von McpPathGuard)>>
        Actor { User, Mcp }
        +checkSetRoot(actor, newRoot) DirCheck (nur User darf Root setzen)
        +checkSetWorkingDir(actor, root, relPath) DirCheck (User+MCP, Ziel innerhalb Root)
        +checkPathAccess(actor, root, workingDir, relPath) DirCheck (MCP: stumpf innerhalb Root; User: GUI frei)
    }

    MainWindow --> ImageView : zentraler Bildbereich (in QScrollArea, QFrame::NoFrame)
    MainWindow --> HistogramWidget : Histogramm-Leiste zw. Bild u. Werkzeugleiste (Phase 6 AG2)
    MainWindow --> FilePanelWidget : Bilddatei-Fenster rechts (Phase 12 AG6, Kernprinzip 9; Markieren/Löschen/Verschieben Phase 12, Kernprinzip 10)
    MainWindow --> QLabel : Zoom-Prozentanzeige im Viewport (Phase 6 AG4)
    MainWindow --> QLabel : Pixelanzeige rechts in der Werkzeugleiste (Phase 7)
    MainWindow --> ImageDocument : hält temporäres Bild
    MainWindow ..> ImageIO : openFile/saveTo
    ImageView --> ImageDocument : zeigt Bild (const)
    ImageIO ..> IImageLoader : Dispatch per Format
    MainWindow --> McpServer : startMcpServer/stopMcpServer (Phase 16 AG2; Checkbox Einstellungen→MCP / CLI --mcp)
    McpServer --> McpBridge : Tool-Aufrufe per BlockingQueuedConnection in den GUI-Thread
    McpBridge --> MainWindow : nur nicht-persistierende Setter + Lesezugriffe (nie QSettings schreiben, Kernprinzip 13); Phase 17: applyMtfMcp/mtfParametersMcp, filePanelSelectedMcp/setFilePanelSelectionMcp
    McpBridge --> McpPathGuard : Pfad-Validierung aller dateibezogenen Tools (nur innerhalb Arbeitsverzeichnis, Symlink-Ziele inkl.)
    MainWindow --> DirGuard : alle Datei-/Verzeichniszugriffe (Phase 17 AG9, Actor User/Mcp)
    McpBridge --> DirGuard : MCP-Zugriffe mit Actor::Mcp (nur innerhalb Root-Arbeitsverzeichnis; 2027-01-01: ohne Root isError „root_not_set" → Unterdrückung aller Datei-/Verzeichnisaktionen)
    main --> MainWindow : promptStandardDirAtStartup(mcpActive) nach MCP-Start (2027-01-01: leeres Standard-Verzeichnis + MCP aktiv → User-Prompt + Dialog zum Setzen des Standard-Verzeichnisses)
    ImageIO ..> IImageWriter : Dispatch per Format
    FitsLoader ..|> IImageLoader
    QtImageLoader ..|> IImageLoader
    TiffLoader ..|> IImageLoader
    HeifLoader ..|> IImageLoader
    ArwLoader ..|> IImageLoader
    XisfLoader ..|> IImageLoader
    FitsWriter ..|> IImageWriter
    QtImageWriter ..|> IImageWriter
    TiffWriter ..|> IImageWriter
    HeifWriter ..|> IImageWriter
    ArwWriter ..|> IImageWriter
    XisfWriter ..|> IImageWriter
    ImageIO ..> SkyviewError : wirft bei Fehlern
    MainWindow ..> ErrorDialog : zeigt SkyviewError als Klartext-Dialog
    MainWindow ..> MtfStretch : manueller Stretch / Autostretch (MTF)
    MainWindow ..> StretchDialog : Funktionsfenster Histogrammtransformation
    StretchDialog ..> MtfStretch : Parameter-Typ
    StretchDialog ..> HistogramWidget : Histogramm + MTF-Kurve (Phase 5)
    StretchDialog ..> Histogram : Histogramm-Berechnung
    HistogramWidget ..> Histogram : Bins/Kanal/Skalierung
```

## Kurze Beschreibung der Klassen

- **`MainWindow`** (`src/MainWindow.*`) — Hauptfenster: Menüleiste oben,
  Werkzeugleiste unten, `ImageView` zentral in einer `QScrollArea`
  (rahmenlos, nahtlos zur Histogramm-Leiste). Verbindet GUI mit `ImageIO`
  (`openFile`/`saveTo`), fängt `SkyviewError` ab, verwaltet
  Arbeitsverzeichnis, Rückfragen (ungespeicherte Änderungen, Überschreiben),
  Shortcuts Strg+1–4/Strg+L/Strg+A (Phase 6 AG1; Strg+L seit 2026-12-18, zuvor
  Strg+P — Strg+P ist Pixelanzeige Phase 7), Histogramm-Leiste
  (Phase 6 AG2, Einstellungen → Overlay → Histogramm, persistiert) und
  Zoom-Prozentanzeige (Phase 6 AG4, Debounce 300 ms, 1 s zentral) und
  Pixelanzeige (Phase 7: R/G/B relativ 0,000–1,000 rechts in der
  Werkzeugleiste, übereinander 3 Zeilen 8 pt seit 2026-12-18,
  Einstellungen → Overlay → Messen, Strg+P seit 2026-12-18, persistiert).
- **`ImageView`** (`src/ImageView.*`) — Bildanzeigebereich: gleichachsige
  Skalierung (Letterbox/Pillarbox), Zoom (Mausrad; Auswahl/Reset per
  Strg + linke Maustaste, Änderung 2026-12-16), Pan per linker Maustaste
  allein bei gezoomtem Bild (Phase 6 AG3, globale Maus-Koordinaten gegen
  Ruckeln), Kanalwahl RGB/R/G/B, Pixelanzeige per Maus-Hover
  (`pixelValueAt` + Signal `pixelHovered`, Phase 7). Reine
  Anzeigeoperationen, setzt kein Dirty-Flag.
- **`ImageDocument`** (`src/ImageDocument.h`) — Datenmodell: `QImage` +
  Metadaten + Quellpfad/Format + Dirty-Flag-Schnittstelle (Tracking aktiv
  ab Phase 4) + Debayer-Info (Phase 15 AG1: `DebayerInfo` mit
  `possible`/`pattern`, erkannt in `ImageIO::load` aus Dateityp + Metadaten).
  Definierte Schnittstelle zwischen GUI und Dateizugriff.
- **`Debayer`** (`src/Debayer.*`, Phase 15 AG2) — Namespace mit 9 Demosaic-
  Algorithmen (RCD Default, VNG4, AMAZE, AHD, DCB, HPHD, IGV, LMMSE, Fast
  Debayer). Intern float-Puffer [0,1], Ausgabe RGBX64 (16-Bit) oder
  RGBX32FPx4 (HQ-Float); gemeinsamer Rahmen für Bayer-Maske + Randbehandlung.
- **Debayer auf `m_original` beim Einlesen** (Phase 15, Grundsatzentscheidung
  2026-12-29): `MainWindow::loadFileUnchecked` wendet Debayer beim Einlesen auf
  das Original an (aktiv → debayered in `m_original`, inaktiv → Rohbild);
  **kein History-Eintrag**, **kein Dirty-Flag** (Kernprinzip 12). Toggle
  (Strg+B) lädt die Datei neu; bei Manipulationen Rückfrage auf Verwerfen.
- **`ImageIO`** (`src/ImageIO.*`) — Format-Dispatcher: erkennt das Format
  per Magic/Endung und delegiert `load`/`save` an die Loader/Writer.
- **`IImageLoader` / `IImageWriter`** (`src/IImageLoader.h`,
  `src/IImageWriter.h`) — Schnittstellen für alle Format-Loader/Writer
  (FITS via cfitsio, JPG/PNG/BMP via Qt, TIFF via libtiff, HEIF via
  libheif, ARW via libraw, XISF eigener Parser).
- **`MtfStretch`** (`src/MtfStretch.*`) — MTF-Histogramm-Transformation
  (Phase 4) nach `konzepte/MTF-Transformation.md`: Forward/Inverse in
  `double`, Parameter-Validierung, Auto-Parameter (perzentil-basiert).
- **`StretchDialog`** (`src/StretchDialog.*`) — Funktionsfenster Manueller
  Stretch (Schwarzpunkt/Mitteltöne/Weißpunkt, Live-Vorschau, OK/Abbrechen).
- **`Histogram`** (`src/Histogram.*`) — Histogramm-Berechnung (Phase 5):
  256 Bins (16-Bit per >>8), Kanäle Mono/RGB/R/G/B, log10-Skalierung.
- **`HistogramWidget`** (`src/HistogramWidget.*`) — wiederverwendbares
  Histogramm-Widget (Phase 5): Liniengraph (RGB = drei Linien in
  Kanal-Farbe), linear/log10, Hover-Tooltip mit Y-Wert an der Maus-X-Position,
  halbtransparenter Overlay-Modus, Streckkurve mit s/h-Markierungen;
  Einbindung im MTF-Funktionsfenster (Phase 5) und als Histogramm-Leiste im
  Hauptfenster (Phase 6 AG2: eigene Leiste zwischen Bildanzeige und
  Werkzeugleiste, Hintergrund = Viewport-Balkenfarbe, Höhe 40–480 px
  einstellbar).
- **`SkyviewError`** (`src/SkyviewError.h`) — Fehler mit
  `function()` (fehlerliefernde Funktion) + `message()`.
- **`ErrorDialog`** (`src/ErrorDialog.*`) — bestätigungspflichtiger
  Klartext-Fehlerdialog (Querschnitt).
- **`main.cpp`** — Einstieg: QApplication, Icon, i18n (de/en inkl.
  Qt-Standard-Buttons), CLI (`--lang`, Datei als Argument), Start von
  `MainWindow`.
