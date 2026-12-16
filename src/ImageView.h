#pragma once

#include <QImage>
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
    void channelChanged(Channel channel); // Phase 6 AG2: Histogramm-Overlay folgt der Anzeige

public:
    explicit ImageView(QWidget *parent = nullptr);

    void setDocument(const ImageDocument *document); // nullptr: leerer Bildbereich
    const ImageDocument *document() const { return m_document; } // für Tests
    // Nur Inhalt neu zeichnen (z. B. MTF-Vorschau): Zoom/Ansicht bleiben erhalten.
    void refreshContent() { update(); }
    QSize documentSize() const { return m_documentSize; } // Größe bei setDocument

    void setFitMode(FitMode mode);
    FitMode fitMode() const { return m_fitMode; }

    void setChannel(Channel channel);
    Channel channel() const { return m_channel; }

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

    QSize viewportSize() const; // Größe des Anzeigefensters (ScrollArea-Viewport)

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

    const ImageDocument *m_document = nullptr;
    QSize m_documentSize; // Bildgröße beim letzten setDocument (für Zoom-Erhalt)
    FitMode m_fitMode = FitMode::Letterbox;
    Channel m_channel = Channel::RGB;
    qreal m_scale = 1.0;      // Anzeige-Pixel pro Bild-Pixel
    bool m_userZoomed = false; // true nach manuellem Zoom, false nach Reset/Neuladen

    QRubberBand *m_rubberBand = nullptr;
    QPoint m_dragStart;       // Start der Rechteckauswahl (linke Maustaste)
    bool m_dragging = false;
};
