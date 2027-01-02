#pragma once

#include <QImage>
#include <QPointer>
#include <QWidget>

class ImageDocument;
class QRubberBand;
class QScrollArea;

// Bildanzeigebereich des Hauptfensters (Phase 3, specs/roadmap.md):
// gleichachsige Skalierung an die Fenstergröße (AG1), Zentrierung und
// Scrollbalken bei nicht passendem Bild über den QScrollArea-Container in
// MainWindow (AG2), Letterbox/Pillarbox (AG4), stufenloser Zoom per Mausrad
// sowie Auswahlfenster-Zoom/Reset per linker Maustaste (AG5),
// Kanalwahl RGB/R/G/B (AG6).
//
// Das Widget wird in einer QScrollArea mit widgetResizable=false geführt;
// die Widgetgröße ist die Anzeigegröße des Bildes (Originalgröße * m_scale).
// Dadurch zentriert die ScrollArea das Bild und zeigt Scrollbalken nur an
// den Achsen mit Überstand (AG2).
class ImageView : public QWidget
{
    Q_OBJECT

public:
    // Einpass-Modus (AG4): Letterbox (Default) skaliert vollständig hinein,
    // Pillarbox skaliert auf die volle Höhe (Breite darf überragen -> AG2).
    enum class FitMode { Letterbox, Pillarbox };
    Q_ENUM(FitMode)

    // Anzeige-Kanal (AG6): RGB (Default) oder Einzelkanal.
    enum class Channel { RGB, R, G, B };
    Q_ENUM(Channel)

signals:
    void channelChanged(Channel channel); // Phase 6 AG2: Histogramm-Leiste folgt der Anzeige
    void zoomChanged(qreal scale);      // Phase 6 AG4: Zoom-Prozentanzeige (Debounce/Label im MainWindow)
    // Phase 7: Pixelanzeige — relative Farbwerte (0,0–1,0) des Bildpunkts unter
    // dem Mauszeiger; imagePos = (-1,-1) außerhalb des Bildes.
    void pixelHovered(QPoint imagePos, double r, double g, double b);

public:
    explicit ImageView(QWidget *parent = nullptr);

    void setDocument(ImageDocument *document); // nullptr: leerer Bildbereich
    // Phase 11 AG4: Dokument austauschen (z. B. m_Process während MTF-Manipulation);
    // bei gleicher Bildgröße bleibt der Zoom erhalten (kein refit).
    void replaceDocument(ImageDocument *document);
    const ImageDocument *document() const { return m_current; } // für Tests
    // Unverändertes Originalbild (optional, 2026-12-17/18): bleibt verfügbar,
    // wird aber seit Revidierung 2026-12-18 NICHT mehr vom Clipping-Overlay
    // verwendet — Clipping wertet das angezeigte Bild aus.
    void setOriginalImage(const QImage &image);
    const QImage &originalImage() const { return m_original; } // für Tests
    // Nur Inhalt neu zeichnen (z. B. MTF-Vorschau): Zoom/Ansicht bleiben erhalten.
    void refreshContent() { m_clipDirty = true; update(); }
    QSize documentSize() const { return m_documentSize; } // Größe bei setDocument

    void setFitMode(FitMode mode);
    FitMode fitMode() const { return m_fitMode; }

    void setChannel(Channel channel);
    Channel channel() const { return m_channel; }

    void invalidateClipCache() { m_clipDirty = true; }

    // Zoom-Zustand: m_scale = Anzeige-Pixel pro Bild-Pixel.
    qreal scale() const { return m_scale; }
    bool isUserZoomed() const { return m_userZoomed; }
    void resetZoom();                            // zurück auf Einpassen (AG5 Reset)
    void zoomAt(qreal factor, const QPointF &anchor); // AG5: zentriert auf Ankerpunkt
    void zoomToRect(const QRect &imageRect);     // AG5: Rechteckauswahl hineinzoomen

    // Reine Berechnungsfunktionen (AG7, per Unit-Test prüfbar).
    static QSize fittedSize(const QSize &imageSize, const QSize &viewportSize, FitMode mode);
    static qreal fitScale(const QSize &imageSize, const QSize &viewportSize, FitMode mode);
    static QImage extractChannel(const QImage &image, Channel channel);

    // Phase 6 AG5: Clipping-Overlay (reine Anzeige, kein Dirty-Flag).
    // Schwellen als Anteil der 16-Bit-Max (65535): Schwarzpunkt < blackFrac,
    // Weißpunkt > whiteFrac. Markierung: blau = Schwarzpunkt, rot = Weißpunkt.
    // Auswertung am ANGEZEIGTEN Bild (Revidierung 2026-12-18: unterstützt
    // manuelles MTF-Stretching und Autostretch gleichermaßen).
    // Phase 10 AG10: FPx4 — Schwellen als Anteil von 1.0 (Float [0,1]).
    void setClipping(bool on, double blackFrac, double whiteFrac);
    bool clipping() const { return m_clippingOn; }
    static QImage applyClipping(const QImage &src, double blackFrac, double whiteFrac);

    QSize viewportSize() const; // Größe des Anzeigefensters (ScrollArea-Viewport)
    // Phase 7: relativer Pixelwert (0,0–1,0) an Widget-Position; false außerhalb des Bildes.
    bool pixelValueAt(const QPoint &widgetPos, double &r, double &g, double &b) const;

protected:
    void paintEvent(QPaintEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void refitIfNeeded();   // ohne User-Zoom: an Fenstergröße neu einpassen (AG1/AG3)
    void applyScale();      // Widgetgröße setzen + neu zeichnen
    QScrollArea *scrollArea() const;

    // 2027-01-02: QPointer statt rohem Zeiger — wird automatisch null, wenn das
    // Dokument (MainWindow::m_current) zerstört wird; verhindert SEGV in
    // paintEvent während modaler Dialoge in MainWindow::loadFileUnchecked.
    QPointer<ImageDocument> m_current;
    QImage m_original;    // unverändertes Originalbild (Clipping-Referenz, 2026-12-17)
    QSize m_documentSize; // Bildgröße beim letzten setDocument (für Zoom-Erhalt)
    FitMode m_fitMode = FitMode::Letterbox;
    Channel m_channel = Channel::RGB;
    qreal m_scale = 1.0;      // Anzeige-Pixel pro Bild-Pixel
    bool m_userZoomed = false; // true nach manuellem Zoom, false nach Reset/Neuladen

    QRubberBand *m_rubberBand = nullptr;
    QPoint m_dragStart;       // Start der Rechteckauswahl (Strg + linke Maustaste)
    bool m_dragging = false;

    // Phase 6 AG3: Pan per linker Maustaste allein (nur bei gezoomtem Bild).
    // Delta wird in GLOBALEN Koordinaten berechnet (scroll-unabhängig —
    // widget-lokale pos() würde beim Scrollen des Widgets eine Rückkopplung
    // erzeugen und das Bild ruckeln lassen).
    bool m_panning = false;
    QPointF m_panStartGlobal;    // globale Mausposition beim Pan-Beginn
    int m_hScrollStart = 0;   // Scrollbalken-Werte beim Pan-Beginn
    int m_vScrollStart = 0;

    // Phase 6 AG5: Clipping-Overlay
    bool m_clippingOn = false;
    double m_blackFrac = 0.0005; // Default < 0,05 % von 65535
    double m_whiteFrac = 0.99;     // Default > 99 % von 65535
    QImage m_clipCache;
    bool m_clipDirty = true;
};
