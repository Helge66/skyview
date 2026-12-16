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

QImage ImageView::extractChannel(const QImage &image, Channel channel)
{
    if (image.isNull() || channel == Channel::RGB)
        return image;
    // 16-Bit-Pipeline: Kanal als Grayscale16 extrahieren.
    QImage gray(image.size(), QImage::Format_Grayscale16);
    const QImage src = image.convertToFormat(QImage::Format_RGBX64);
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

void ImageView::setDocument(const ImageDocument *document)
{
    m_document = document;
    m_documentSize = document ? document->image().size() : QSize();
    m_userZoomed = false; // neues Bild: auf Fenstergröße einpassen (AG3)
    refitIfNeeded();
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
    emit channelChanged(channel); // Phase 6 AG2: Histogramm-Overlay aktualisieren
    update(); // reine Anzeigeoperation: kein Dirty-Flag (mission.md Kernprinzipien 1–2)
}

void ImageView::refitIfNeeded()
{
    if (!m_document || m_document->image().isNull())
        return;
    if (!m_userZoomed)
        m_scale = fitScale(m_document->image().size(), viewportSize(), m_fitMode);
    applyScale();
}

void ImageView::applyScale()
{
    if (!m_document || m_document->image().isNull())
        return;
    const QSize imageSize = m_document->image().size();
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
}

void ImageView::zoomAt(qreal factor, const QPointF &anchor)
{
    if (!m_document || m_document->image().isNull())
        return;
    QScrollArea *area = scrollArea();
    const qreal fit = fitScale(m_document->image().size(), viewportSize(), m_fitMode);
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
}

void ImageView::zoomToRect(const QRect &rect)
{
    if (!m_document || m_document->image().isNull() || rect.width() < kMinRectSize
        || rect.height() < kMinRectSize)
        return;
    QScrollArea *area = scrollArea();
    const QSize viewport = viewportSize();
    // Rechteck (Widget-Koordinaten) auf die Fenstergröße zoomen.
    const qreal oldScale = m_scale;
    const qreal newScale = qMin(qreal(viewport.width()) / rect.width(),
                                qreal(viewport.height()) / rect.height());
    const qreal fit = fitScale(m_document->image().size(), viewport, m_fitMode);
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
}

void ImageView::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), Qt::black);

    if (!m_document || m_document->image().isNull())
        return;

    const QImage display = extractChannel(m_document->image(), m_channel);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.drawImage(rect(), display); // Widgetgröße = Bildgröße * m_scale (AG1)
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
    if (event->button() == Qt::LeftButton) { // Auswahlfenster-Zoom/Reset: linke Maustaste
        m_dragging = true;
        m_dragStart = event->pos();
        m_rubberBand->setGeometry(QRect(m_dragStart, QSize()));
        m_rubberBand->show();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void ImageView::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging) {
        m_rubberBand->setGeometry(QRect(m_dragStart, event->pos()).normalized());
        event->accept();
        return;
    }
    QWidget::mouseMoveEvent(event);
}

void ImageView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && m_dragging) {
        m_dragging = false;
        const QRect rect = m_rubberBand->geometry().normalized();
        m_rubberBand->hide();
        // AG5: linke Maustaste, Zug von links nach rechts = Auswahlfenster
        // hineinzoomen; Zug von rechts nach links = Reset auf die Gesamtansicht.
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
