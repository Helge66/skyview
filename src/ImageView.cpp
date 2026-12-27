#include "ImageView.h"

#include <cmath>

#include <QMouseEvent>
#include <QPainter>
#include <QRubberBand>
#include <QScrollArea>
#include <QScrollBar>
#include <QWheelEvent>

#include "ImageDocument.h"

namespace {
constexpr qreal kMinZoomFactor = 0.05;  // Untergrenze relativ zum Einpassen
constexpr qreal kMaxScale = 64.0;       // maximale absolute Vergrößerung
constexpr int kMinRectSize = 5;         // Mindestgröße der Rechteckauswahl (px)

qreal clampScale(qreal scale, qreal fit)
{
    return qBound(qMax(fit * kMinZoomFactor, 0.01), scale, kMaxScale);
}
} // namespace

ImageView::ImageView(QWidget *parent)
    : QWidget(parent)
{
    setAutoFillBackground(true);
    QPalette pal = palette();
    pal.setColor(QPalette::Window, Qt::black);
    setPalette(pal);
    setMouseTracking(true);
    m_rubberBand = new QRubberBand(QRubberBand::Rectangle, this);
}

QScrollArea *ImageView::scrollArea() const
{
    // QScrollArea::setWidget() reparentt das Widget in den Viewport —
    // die QScrollArea ist daher das Parent des Parent-Widgets.
    QWidget *p = parentWidget();
    if (!p)
        return nullptr;
    if (auto *area = qobject_cast<QScrollArea *>(p))
        return area;
    return qobject_cast<QScrollArea *>(p->parentWidget());
}

QSize ImageView::viewportSize() const
{
    if (QScrollArea *area = scrollArea())
        return area->viewport()->size();
    return size();
}

QSize ImageView::fittedSize(const QSize &imageSize, const QSize &viewportSize, FitMode mode)
{
    if (imageSize.isEmpty() || viewportSize.isEmpty())
        return QSize();
    if (mode == FitMode::Pillarbox) {
        // Volle Höhe ausnutzen; die Breite darf überragen (Scrollbalken, AG2).
        const qreal s = qreal(viewportSize.height()) / imageSize.height();
        return QSize(qRound(imageSize.width() * s), viewportSize.height());
    }
    // Letterbox (Default): vollständig hineinpassen, freie Flächen mit Balken.
    return imageSize.scaled(viewportSize, Qt::KeepAspectRatio);
}

qreal ImageView::fitScale(const QSize &imageSize, const QSize &viewportSize, FitMode mode)
{
    const QSize fitted = fittedSize(imageSize, viewportSize, mode);
    if (imageSize.isEmpty() || fitted.isEmpty())
        return 1.0;
    return qreal(fitted.width()) / imageSize.width();
}
// HGI : Analyse !
QImage ImageView::extractChannel(const QImage &image, Channel channel)
{
    if (image.isNull())
        return image;
    // Phase 10 HQ Mode: FPx4 (Float, normiert auf [0,1]) nur für die Anzeige auf
    // 8 Bit mappen — die Bilddaten im Dokument bleiben Float.
    QImage src8 = image;
    if (image.format() == QImage::Format_RGBX32FPx4 || image.format() == QImage::Format_RGBA32FPx4) {
        src8 = QImage(image.size(), QImage::Format_RGB888);
        for (int y = 0; y < image.height(); ++y) {
            const float *in = reinterpret_cast<const float *>(image.constScanLine(y));
            uchar *out = src8.scanLine(y);
            for (int x = 0; x < image.width(); ++x) {
                for (int c = 0; c < 3; ++c) {
                    float v = in[x * 4 + c];
                    v = v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
                    out[x * 3 + c] = static_cast<uchar>(v * 255.0f + 0.5f);
                }
            }
        }
    }
    if (channel == Channel::RGB)
        return src8;
    // 16-Bit-Pipeline: Kanal als Grayscale16 extrahieren.
    QImage gray(src8.size(), QImage::Format_Grayscale16);
    const QImage src = src8.convertToFormat(QImage::Format_RGBX64);
    for (int y = 0; y < src.height(); ++y) {
        const quint16 *line = reinterpret_cast<const quint16 *>(src.constScanLine(y));
        quint16 *out = reinterpret_cast<quint16 *>(gray.scanLine(y));
        for (int x = 0; x < src.width(); ++x) {
            switch (channel) {
            case Channel::R: out[x] = line[x * 4 + 0]; break;
            case Channel::G: out[x] = line[x * 4 + 1]; break;
            case Channel::B: out[x] = line[x * 4 + 2]; break;
            default: out[x] = 0; break;
            }
        }
    }
    return gray;
}

void ImageView::setOriginalImage(const QImage &image)
{
    // Originalbild für die Clipping-Auswertung (2026-12-17): Clipping soll das
    // Original aussagen, nicht das angezeigte (ggf. gestreckte) Bild.
    m_original = image;
    m_clipDirty = true;
    update();
}

void ImageView::setDocument(const ImageDocument *document)
{
    m_current = document;
    m_documentSize = document ? document->image().size() : QSize();
    m_userZoomed = false; // neues Bild: auf Fenstergröße einpassen (AG3)
    m_clipDirty = true;  // Phase 6 AG5: Clipping-Cache invalidieren
    refitIfNeeded();
    update();
}

void ImageView::replaceDocument(const ImageDocument *document)
{
    // Phase 11 AG4: wie setDocument, aber Zoom bleibt bei gleicher Bildgröße.
    const bool sameSize = m_current && document && m_documentSize == document->image().size();
    m_current = document;
    m_documentSize = document ? document->image().size() : QSize();
    m_clipDirty = true;
    if (!sameSize) {
        m_userZoomed = false;
        refitIfNeeded();
    }
    update();
}

void ImageView::setFitMode(FitMode mode)
{
    if (m_fitMode == mode)
        return;
    m_fitMode = mode;
    m_userZoomed = false; // Moduswechsel: neu einpassen
    refitIfNeeded();
    update();
}

void ImageView::setChannel(Channel channel)
{
    if (m_channel == channel)
        return;
    m_channel = channel;
    m_clipDirty = true; // Phase 6 AG5: Clipping gilt für den angezeigten Kanal
    emit channelChanged(channel); // Phase 6 AG2: Histogramm-Overlay aktualisieren
    update(); // reine Anzeigeoperation: kein Dirty-Flag (mission.md Kernprinzipien 1–2)
}

void ImageView::setClipping(bool on, double blackFrac, double whiteFrac)
{
    // Phase 6 AG5: Clipping-Overlay an/aus + Schwellen (Anteil von 65535).
    // Reine Anzeige — kein Dirty-Flag.
    if (m_clippingOn == on && qFuzzyCompare(m_blackFrac, blackFrac) && qFuzzyCompare(m_whiteFrac, whiteFrac))
        return;
    m_clippingOn = on;
    m_blackFrac = blackFrac;
    m_whiteFrac = whiteFrac;
    m_clipDirty = true;
    update();
}

QImage ImageView::applyClipping(const QImage &src, double blackFrac, double whiteFrac)
{
    // Phase 10 AG10: FPx4 — Schwellen als Anteil von 1.0 (Float-Wertebereich
    // [0,1] statt 65535); Prozentwerte aus den Einstellungen bleiben %, intern /1.0.
    if (src.format() == QImage::Format_RGBX32FPx4 || src.format() == QImage::Format_RGBA32FPx4) {
        QImage img(src.size(), QImage::Format_RGBX64);
        for (int y = 0; y < src.height(); ++y) {
            const float *in = reinterpret_cast<const float *>(src.constScanLine(y));
            QRgba64 *line = reinterpret_cast<QRgba64 *>(img.scanLine(y));
            for (int x = 0; x < src.width(); ++x) {
                const double r = in[x * 4 + 0], g = in[x * 4 + 1], b = in[x * 4 + 2];
                const double mx = qMax(r, qMax(g, b));
                const double mn = qMin(r, qMin(g, b));
                if (mx > whiteFrac)
                    line[x] = QRgba64::fromRgba64(65535, 0, 0, 65535);   // Weißpunkt: rot
                else if (mn < blackFrac)
                    line[x] = QRgba64::fromRgba64(0, 0, 65535, 65535);   // Schwarzpunkt: blau
                else {
                    auto to16 = [](double v) {
                        v = v < 0.0 ? 0.0 : (v > 1.0 ? 1.0 : v);
                        return quint16(qRound(v * 65535.0));
                    };
                    line[x] = QRgba64::fromRgba64(to16(r), to16(g), to16(b), 65535);
                }
            }
        }
        return img;
    }
    // Schwellen absolut bezogen auf 16-Bit-Max (65535), Defaults < 0,05 % / > 99 %.
    // Auswertung am angezeigten Bild (Revidierung 2026-12-18): Clipping soll das
    // manuelle und automatische Strecken unterstützen, nicht nur das Original.
    const double blackThr = blackFrac * 65535.0;
    const double whiteThr = whiteFrac * 65535.0;
    QImage img = src.convertToFormat(QImage::Format_RGBX64);
    for (int y = 0; y < img.height(); ++y) {
        QRgba64 *line = reinterpret_cast<QRgba64 *>(img.scanLine(y));
        for (int x = 0; x < img.width(); ++x) {
            const double r = line[x].red(), g = line[x].green(), b = line[x].blue();
            const double mx = qMax(r, qMax(g, b));
            const double mn = qMin(r, qMin(g, b));
            if (mx > whiteThr)
                line[x] = QRgba64::fromRgba64(65535, 0, 0, 65535);       // Weißpunkt-Clipping: rot
            else if (mn < blackThr)
                line[x] = QRgba64::fromRgba64(0, 0, 65535, 65535);       // Schwarzpunkt-Clipping: blau
        }
    }
    return img;
}

void ImageView::refitIfNeeded()
{
    if (!m_current || m_current->image().isNull())
        return;
    if (!m_userZoomed)
        m_scale = fitScale(m_current->image().size(), viewportSize(), m_fitMode);
    applyScale();
}

void ImageView::applyScale()
{
    if (!m_current || m_current->image().isNull())
        return;
    const QSize imageSize = m_current->image().size();
    const QSize target(qMax(1, qRound(imageSize.width() * m_scale)),
                       qMax(1, qRound(imageSize.height() * m_scale)));
    if (target != size())
        resize(target); // QScrollArea zeigt Scrollbalken an den Überstands-Achsen (AG2)
    update();
}

void ImageView::resetZoom()
{
    m_userZoomed = false;
    refitIfNeeded(); // zurück auf die an die Fenstergröße skalierte Gesamtansicht (AG5)
    emit zoomChanged(m_scale); // Phase 6 AG4
}

void ImageView::zoomAt(qreal factor, const QPointF &anchor)
{
    if (!m_current || m_current->image().isNull())
        return;
    QScrollArea *area = scrollArea();
    const qreal fit = fitScale(m_current->image().size(), viewportSize(), m_fitMode);
    const qreal oldScale = m_scale;
    const qreal newScale = clampScale(m_scale * factor, fit);
    if (qFuzzyCompare(newScale, oldScale))
        return;
    // Anker ist in Widget-Koordinaten -> Bildkoordinaten umrechnen.
    const QPointF imagePoint(anchor.x() / oldScale, anchor.y() / oldScale);
    m_scale = newScale;
    m_userZoomed = true;
    applyScale();
    if (area) {
        // AG5: Bildpunkt unter dem Mauszeiger bleibt an der Cursor-Position:
        // scroll' = scroll + bildpunkt * (newScale - oldScale)
        QScrollBar *h = area->horizontalScrollBar();
        QScrollBar *v = area->verticalScrollBar();
        h->setValue(qRound(h->value() + imagePoint.x() * (newScale - oldScale)));
        v->setValue(qRound(v->value() + imagePoint.y() * (newScale - oldScale)));
    }
    emit zoomChanged(m_scale); // Phase 6 AG4
}

void ImageView::zoomToRect(const QRect &rect)
{
    if (!m_current || m_current->image().isNull() || rect.width() < kMinRectSize
        || rect.height() < kMinRectSize)
        return;
    QScrollArea *area = scrollArea();
    const QSize viewport = viewportSize();
    // Rechteck (Widget-Koordinaten) auf die Fenstergröße zoomen.
    const qreal oldScale = m_scale;
    const qreal newScale = qMin(qreal(viewport.width()) / rect.width(),
                                qreal(viewport.height()) / rect.height());
    const qreal fit = fitScale(m_current->image().size(), viewport, m_fitMode);
    m_scale = clampScale(qMax(newScale, fit), fit);
    m_userZoomed = true;
    applyScale();
    if (area) {
        // Rechteck zentriert im Anzeigefenster platzieren; die Rechteckmitte
        // liegt in Widget-Koordinaten vor dem Zoom -> in Bildkoordinaten umrechnen.
        const QPointF center = rect.center();
        const QPointF imageCenter(center.x() / oldScale, center.y() / oldScale);
        area->horizontalScrollBar()->setValue(
            qRound(imageCenter.x() * m_scale - viewport.width() / 2.0));
        area->verticalScrollBar()->setValue(
            qRound(imageCenter.y() * m_scale - viewport.height() / 2.0));
    }
    emit zoomChanged(m_scale); // Phase 6 AG4
}

void ImageView::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), Qt::black);

    if (!m_current || m_current->image().isNull())
        return;

    const QImage display = extractChannel(m_current->image(), m_channel);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    if (m_clippingOn) {
        // Phase 6 AG5: Clipping-Overlay (gecachter Markierungs-Layer), Auswertung
        // am angezeigten Bild (2026-12-18). Phase 10 AG10: Bei FPx4 und RGB-Ansicht
        // das Float-Original übergeben (volle Präzision, Schwellen /1.0) —
        // nicht das auf 8 Bit konvertierte Anzeigebild.
        if (m_clipDirty) {
            const QImage &srcImg = m_current->image();
            const bool fpx4 = srcImg.format() == QImage::Format_RGBX32FPx4
                              || srcImg.format() == QImage::Format_RGBA32FPx4;
            m_clipCache = applyClipping(fpx4 && m_channel == Channel::RGB ? srcImg : display,
                                        m_blackFrac, m_whiteFrac);
            m_clipDirty = false;
        }
        painter.drawImage(rect(), m_clipCache);
    } else {
        painter.drawImage(rect(), display); // Widgetgröße = Bildgröße * m_scale (AG1)
    }
}

void ImageView::wheelEvent(QWheelEvent *event)
{
    // AG5: stufenloses Zoomen, zentriert auf den Mauszeiger.
    const qreal factor = std::pow(1.0015, event->angleDelta().y());
    zoomAt(factor, event->position()); // Widget-Koordinaten des Mauszeigers
    event->accept();
}

void ImageView::mousePressEvent(QMouseEvent *event)
{
    // Zoom-Auswahl/Reset: linke Maustaste + Strg (Phase 3 AG5, Änderung 2026-12-16).
    if (event->button() == Qt::LeftButton && (event->modifiers() & Qt::ControlModifier)) {
        m_dragging = true;
        m_dragStart = event->pos();
        m_rubberBand->setGeometry(QRect(m_dragStart, QSize()));
        m_rubberBand->show();
        event->accept();
        return;
    }
    // Phase 6 AG3: Pan per linker Maustaste allein — nur bei gezoomtem Bild
    // (Ausschnitt sichtbar); Scrollbalken-Achsen werden mitgeführt.
    if (event->button() == Qt::LeftButton && m_userZoomed) {
        QScrollArea *area = scrollArea();
        if (area && (area->horizontalScrollBar()->maximum() > 0
                     || area->verticalScrollBar()->maximum() > 0)) {
            m_panning = true;
            m_panStartGlobal = event->globalPosition(); // global: scroll-unabhängig
            m_hScrollStart = area->horizontalScrollBar()->value();
            m_vScrollStart = area->verticalScrollBar()->value();
            setCursor(Qt::ClosedHandCursor);
            event->accept();
            return;
        }
    }
    QWidget::mousePressEvent(event);
}

bool ImageView::pixelValueAt(const QPoint &widgetPos, double &r, double &g, double &b) const
{
    // Phase 7: Widget-Koordinaten / m_scale = Bildkoordinaten (Zoom berücksichtigt;
    // Scroll-Offset steckt bereits in den Widget-Koordinaten des Events).
    if (!m_current || m_current->image().isNull() || m_scale <= 0.0)
        return false;
    const QImage img = m_current->image();
    const int ix = int(widgetPos.x() / m_scale);
    const int iy = int(widgetPos.y() / m_scale);
    if (ix < 0 || iy < 0 || ix >= img.width() || iy >= img.height())
        return false;
    if (img.format() == QImage::Format_RGBX32FPx4 || img.format() == QImage::Format_RGBA32FPx4) {
        // Phase 10 HQ Mode: Float-Werte liegen bereits normiert in [0,1] vor.
        const float *px = reinterpret_cast<const float *>(img.constScanLine(iy)) + 4 * ix;
        auto clamp01f = [](float v) { return v < 0.0f ? 0.0 : (v > 1.0f ? 1.0 : v); };
        r = clamp01f(px[0]);
        g = clamp01f(px[1]);
        b = clamp01f(px[2]);
    } else if (img.format() == QImage::Format_Grayscale16) {
        const quint16 v = reinterpret_cast<const quint16 *>(img.constScanLine(iy))[ix];
        r = g = b = v / 65535.0;
    } else {
        const QImage rgb = img.format() == QImage::Format_RGBX64
                               ? img : img.convertToFormat(QImage::Format_RGBX64);
        const QRgba64 px = reinterpret_cast<const QRgba64 *>(rgb.constScanLine(iy))[ix];
        r = px.red() / 65535.0;
        g = px.green() / 65535.0;
        b = px.blue() / 65535.0;
    }
    return true;
}

void ImageView::mouseMoveEvent(QMouseEvent *event)
{
    // Phase 7: Pixelanzeige — relative RGB-Werte des Bildpunkts unter dem Cursor.
    if (!m_dragging && !m_panning) {
        double r = 0.0, g = 0.0, b = 0.0;
        if (pixelValueAt(event->pos(), r, g, b))
            emit pixelHovered(QPoint(int(event->pos().x() / m_scale),
                                     int(event->pos().y() / m_scale)), r, g, b);
        else
            emit pixelHovered(QPoint(-1, -1), 0.0, 0.0, 0.0);
    }
    if (m_dragging) {
        m_rubberBand->setGeometry(QRect(m_dragStart, event->pos()).normalized());
        event->accept();
        return;
    }
    if (m_panning) {
        // Phase 6 AG3: Bild heftet am Mauszeiger — der Ausschnitt folgt der
        // Maus. Delta in globalen Koordinaten: widget-lokale pos() würde beim
        // Scrollen des Widgets springen und das Bild ruckeln lassen.
        const QPointF delta = event->globalPosition() - m_panStartGlobal;
        QScrollArea *area = scrollArea();
        if (area) {
            area->horizontalScrollBar()->setValue(m_hScrollStart - qRound(delta.x()));
            area->verticalScrollBar()->setValue(m_vScrollStart - qRound(delta.y()));
        }
        event->accept();
        return;
    }
    QWidget::mouseMoveEvent(event);
}

void ImageView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && m_panning) {
        // Loslassen: aktuell sichtbarer Ausschnitt bleibt (Phase 6 AG3).
        m_panning = false;
        unsetCursor();
        event->accept();
        return;
    }
    if (event->button() == Qt::LeftButton && m_dragging) {
        m_dragging = false;
        const QRect rect = m_rubberBand->geometry().normalized();
        m_rubberBand->hide();
        // AG5 (geändert 2026-12-16): Strg + linke Maustaste, Zug von links nach
        // rechts = Auswahlfenster hineinzoomen; Zug von rechts nach links = Reset.
        if (event->pos().x() > m_dragStart.x())
            zoomToRect(rect);
        else
            resetZoom();
        event->accept();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void ImageView::resizeEvent(QResizeEvent *event)
{
    // AG1/AG3: Fenstergrößenänderung skaliert das Bild neu (ohne User-Zoom).
    refitIfNeeded();
    QWidget::resizeEvent(event);
}
