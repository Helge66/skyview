# skyview — Klassen-/Strukturdiagramm

Stand: Phase 5 (Release 0.5.0). Quelle: `src/`, Schnittstellen gemäß
`specs/tech-stack.md` § Architektur.

Gerendertes Bild: ![Klassendiagramm](class-diagram.svg)

```mermaid

```mermaid
classDiagram
    class MainWindow {
        -ImageView* m_view
        -unique_ptr~ImageDocument~ m_document
        -QString m_workingDir
        +openFile(path) bool
        +save() / saveAs() / saveTo(path) bool
        +workingDirectory() QString
        +openFileFilter() QString
        +versionString() / aboutText() QString
    }
    class ImageView {
        -const ImageDocument* m_document
        -FitMode m_fitMode
        -Channel m_channel
        -qreal m_scale
        -bool m_userZoomed
        +setDocument(doc)
        +setFitMode(mode) / setChannel(channel)
        +zoomAt(factor, anchor) / zoomToRect(rect) / resetZoom()
        +fittedSize() / fitScale() / extractChannel() static
    }
    class ImageDocument {
        -QImage m_image
        -QMap~QString,QString~ m_metadata
        -QString m_sourcePath / m_format
        -bool m_dirty
        +image() / metadata() / sourcePath() / format()
        +isDirty() / setDirty(bool)
    }
    class ImageIO {
        <<static>>
        +load(path) unique_ptr~ImageDocument~
        +save(doc, path) void
        +supportedPatterns() / loadFilter() QString
    }
    class IImageLoader {
        <<interface>>
        +load(path) unique_ptr~ImageDocument~
    }
    class IImageWriter {
        <<interface>>
        +save(document, path) void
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

    MainWindow --> ImageView : zentraler Bildbereich (in QScrollArea)
    MainWindow --> ImageDocument : hält temporäres Bild
    MainWindow ..> ImageIO : openFile/saveTo
    ImageView --> ImageDocument : zeigt Bild (const)
    ImageIO ..> IImageLoader : Dispatch per Format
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
  Werkzeugleiste unten, `ImageView` zentral in einer `QScrollArea`.
  Verbindet GUI mit `ImageIO` (`openFile`/`saveTo`), fängt `SkyviewError`
  ab, verwaltet Arbeitsverzeichnis, Rückfragen (ungespeicherte Änderungen,
  Überschreiben) und die provisorischen Shortcuts (Phase 3).
- **`ImageView`** (`src/ImageView.*`) — Bildanzeigebereich: gleichachsige
  Skalierung (Letterbox/Pillarbox), Zoom (Mausrad, Auswahlfenster, Reset),
  Kanalwahl RGB/R/G/B. Reine Anzeigeoperationen, setzt kein Dirty-Flag.
- **`ImageDocument`** (`src/ImageDocument.h`) — Datenmodell: `QImage` +
  Metadaten + Quellpfad/Format + Dirty-Flag-Schnittstelle (Tracking aktiv
  ab Phase 4). Definierte Schnittstelle zwischen GUI und Dateizugriff.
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
  halbtransparenter Overlay-Modus, Streckkurve mit s/h-Markierungen; erste
  Einbindung im MTF-Funktionsfenster.
- **`SkyviewError`** (`src/SkyviewError.h`) — Fehler mit
  `function()` (fehlerliefernde Funktion) + `message()`.
- **`ErrorDialog`** (`src/ErrorDialog.*`) — bestätigungspflichtiger
  Klartext-Fehlerdialog (Querschnitt).
- **`main.cpp`** — Einstieg: QApplication, Icon, i18n (de/en inkl.
  Qt-Standard-Buttons), CLI (`--lang`, Datei als Argument), Start von
  `MainWindow`.
