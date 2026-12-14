#include "HistogramWidget.h"

#include <QMouseEvent>
#include <QPainter>
#include <QToolTip>

HistogramWidget::HistogramWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(120);
    setMouseTracking(true); // Hover-Tooltip auch ohne gedrückte Taste
}

void HistogramWidget::setHistogram(const Histogram::ChannelData &data)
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

QRect HistogramWidget::graphRect() const
{
    return rect().adjusted(4, 4, -4, -4);
}

QVector<const Histogram::Data *> HistogramWidget::activeChannels() const
{
    switch (m_channel) {
    case Histogram::Channel::Mono:
        return {&m_data.mono};
    case Histogram::Channel::R:
        return {&m_data.r};
    case Histogram::Channel::G:
        return {&m_data.g};
    case Histogram::Channel::B:
        return {&m_data.b};
    case Histogram::Channel::RGB:
        return {&m_data.r, &m_data.g, &m_data.b};
    }
    return {&m_data.mono};
}

double HistogramWidget::binY(quint32 count, quint32 maxCount) const
{
    if (m_log)
        return Histogram::logScale(count, maxCount);
    return maxCount == 0 ? 0.0 : double(count) / double(maxCount);
}

void HistogramWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    const QRect r = graphRect();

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
    for (const Histogram::Data *d : activeChannels())
        for (quint32 v : *d)
            maxCount = qMax(maxCount, v);

    // Liniengraph: jeder aktive Kanal als eigene Linie in Kanal-Farbe.
    static const QColor kChannelColors[3] = {QColor(255, 80, 80), QColor(80, 220, 80),
                                             QColor(80, 120, 255)};
    const QVector<const Histogram::Data *> channels = activeChannels();
    for (int ch = 0; ch < channels.size(); ++ch) {
        const Histogram::Data &d = *channels[ch];
        // RGB-Modus: drei Linien in Kanal-Farbe; Einzelkanal: seine Kanal-Farbe;
        // Mono: Text-Farbe.
        QColor color;
        if (m_channel == Histogram::Channel::Mono)
            color = m_overlay ? QColor(200, 200, 200) : palette().color(QPalette::Text);
        else if (m_channel == Histogram::Channel::RGB)
            color = kChannelColors[ch];
        else
            color = kChannelColors[m_channel == Histogram::Channel::R ? 0
                                   : m_channel == Histogram::Channel::G ? 1
                                                                        : 2];
        p.setPen(QPen(color, m_channel == Histogram::Channel::RGB ? 1.5 : 2));
        QPolygonF poly;
        poly.reserve(Histogram::kBins);
        for (int i = 0; i < Histogram::kBins; ++i) {
            const double y = binY(d[i], maxCount);
            poly << QPointF(r.left() + (i + 0.5) / Histogram::kBins * r.width(),
                            r.bottom() - y * r.height());
        }
        p.drawPolyline(poly);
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

QString HistogramWidget::hoverTextAt(const QPoint &pos) const
{
    const QRect r = graphRect();
    if (!r.contains(pos) || r.width() <= 0)
        return QString();
    const int bin = qBound(0, int((pos.x() - r.left()) / double(r.width()) * Histogram::kBins),
                           Histogram::kBins - 1);
    const int lo = bin * 256, hi = bin * 256 + 255; // 16-Bit-Werte des Bins
    QStringList lines;
    lines << tr("Helligkeit %1–%2 (Bin %3)").arg(lo).arg(hi).arg(bin);
    const QVector<const Histogram::Data *> channels = activeChannels();
    const QStringList names = {tr("R"), tr("G"), tr("B")};
    if (m_channel == Histogram::Channel::RGB) {
        for (int i = 0; i < channels.size(); ++i)
            lines << QStringLiteral("%1: %2").arg(names[i]).arg((*channels[i])[bin]);
    } else {
        const QString name = m_channel == Histogram::Channel::Mono ? tr("Mono")
                             : m_channel == Histogram::Channel::R  ? names[0]
                             : m_channel == Histogram::Channel::G  ? names[1]
                                                                    : names[2];
        lines << QStringLiteral("%1: %2").arg(name).arg((*channels.first())[bin]);
    }
    return lines.join(QLatin1Char('\n'));
}

void HistogramWidget::mouseMoveEvent(QMouseEvent *event)
{
    const QString text = hoverTextAt(event->pos());
    if (!text.isEmpty())
        QToolTip::showText(mapToGlobal(event->pos()), text, this);
    else
        QToolTip::hideText();
    QWidget::mouseMoveEvent(event);
}

void HistogramWidget::leaveEvent(QEvent *event)
{
    QToolTip::hideText();
    QWidget::leaveEvent(event);
}
