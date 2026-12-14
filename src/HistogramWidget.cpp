#include "HistogramWidget.h"

#include <QPainter>
#include <QtMath>

HistogramWidget::HistogramWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(120);
}

void HistogramWidget::setHistogram(const Histogram::Data &data)
{
    m_data = data;
    update();
}

void HistogramWidget::setChannel(Histogram::Channel channel)
{
    m_channel = channel;
    update();
}

void HistogramWidget::setLogScale(bool on)
{
    m_log = on;
    update();
}

void HistogramWidget::setOverlayMode(bool on)
{
    m_overlay = on;
    update();
}

void HistogramWidget::setCurve(const QVector<QPointF> &curve, double sMarker, double hMarker)
{
    m_curve = curve;
    m_sMarker = sMarker;
    m_hMarker = hMarker;
    update();
}

void HistogramWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    const QRect r = rect().adjusted(4, 4, -4, -4);

    if (m_overlay) {
        // Halbtransparenter Overlay-Modus (Phase 6: Anzeige im Hauptfenster).
        // CompositionMode_Source: ersetzt auch den Alpha-Kanal (sonst bliebe
        // der deckende Widget-Hintergrund erhalten).
        p.setCompositionMode(QPainter::CompositionMode_Source);
        p.fillRect(rect(), QColor(0, 0, 0, 128));
        p.setCompositionMode(QPainter::CompositionMode_SourceOver);
    } else {
        p.fillRect(rect(), palette().color(QPalette::Window));
    }

    quint32 maxCount = 1;
    for (quint32 v : m_data)
        maxCount = qMax(maxCount, v);

    const double barW = double(r.width()) / Histogram::kBins;
    p.setPen(Qt::NoPen);
    p.setBrush(m_overlay ? QColor(80, 160, 255, 200) : palette().color(QPalette::Highlight));
    for (int i = 0; i < Histogram::kBins; ++i) {
        const double y = m_log ? Histogram::logScale(m_data[i], maxCount)
                              : double(m_data[i]) / double(maxCount);
        const double h = y * r.height();
        if (h <= 0.0)
            continue;
        p.drawRect(QRectF(r.left() + i * barW, r.bottom() - h, qMax(barW, 1.0), h));
    }

    // Streckkurve (z. B. MTF) über [0,1]x[0,1].
    if (!m_curve.isEmpty()) {
        p.setPen(QPen(m_overlay ? QColor(255, 200, 60, 230) : QColor(255, 160, 0), 2));
        QPolygonF poly;
        for (const QPointF &pt : m_curve)
            poly << QPointF(r.left() + pt.x() * r.width(), r.bottom() - pt.y() * r.height());
        p.drawPolyline(poly);
    }
    // Markierungen bei s und h (vertikale Linien).
    p.setPen(QPen(m_overlay ? QColor(255, 255, 255, 160) : QColor(0, 0, 0, 160), 1, Qt::DashLine));
    for (double marker : {m_sMarker, m_hMarker}) {
        if (marker < 0.0)
            continue;
        const double x = r.left() + marker * r.width();
        p.drawLine(QPointF(x, r.top()), QPointF(x, r.bottom()));
    }
}
