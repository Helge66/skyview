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

void HistogramWidget::setChannelMask(int mask)
{
    m_mask = mask;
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
    // Phase 6 AG2: Overlay-Hintergrund transparent — die Bilddaten des
    // aktuellen Bildes bleiben durch das Histogramm durchgehend sichtbar.
    // Overlay ist Child des bildmalenden ImageView (damit blendet die
    // Transluzenz zuverlässig über dem Bild); Mouse-Events gehen durch.
    setAttribute(Qt::WA_TranslucentBackground, on);
    setAttribute(Qt::WA_NoSystemBackground, on);
    setAttribute(Qt::WA_TransparentForMouseEvents, on);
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
    // Maske 0 (Graustufen): eine Mono-Linie; sonst die ausgewählten Kanäle.
    if (m_mask == 0)
        return {&m_data.mono};
    QVector<const Histogram::Data *> out;
    if (m_mask & 0x1)
        out << &m_data.r;
    if (m_mask & 0x2)
        out << &m_data.g;
    if (m_mask & 0x4)
        out << &m_data.b;
    if (out.isEmpty())
        out << &m_data.mono;
    return out;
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
        // Halbtransparenter Overlay-Modus: Widget-Hintergrund transparent,
        // halbtransparentes Schwarz als Abdunklung.
        // CompositionMode_Source: ersetzt auch den Alpha-Kanal.
        p.setCompositionMode(QPainter::CompositionMode_Source);
        p.fillRect(rect(), QColor(0, 0, 0, 100));
        p.setCompositionMode(QPainter::CompositionMode_SourceOver);
    } else {
        // Leiste/Funktionsfenster: eigener Hintergrund (Palette Window).
        // Phase 6 AG2: MainWindow setzt die Palette der Leiste auf die Farbe
        // der Letterbox-/Pillarbox-Balken des Viewports.
        p.fillRect(rect(), palette().color(QPalette::Window));
    }

    // Skalierung über alle gezeichneten Kanäle (ausgewählt + abgewählt/dunkler).
    quint32 maxCount = 1;
    if (m_mask == 0) {
        for (quint32 v : m_data.mono)
            maxCount = qMax(maxCount, v);
    } else {
        for (const Histogram::Data *d : {&m_data.r, &m_data.g, &m_data.b})
            for (quint32 v : *d)
                maxCount = qMax(maxCount, v);
    }

    // Liniengraph: jeder Kanal als eigene Linie in Kanal-Farbe.
    // Kanal-Farbe über das Kanal-Bit (nicht über den Index der aktiven Liste —
    // sonst stimmt die Farbe nicht mehr, sobald ein Kanal abgewählt ist).
    // Ausgewählte Kanäle (Maske) in voller Farbe, abgewählte Kanäle dunkler
    // (nicht ausgeblendet) — Spec Phase 5.
    static const QColor kChannelColors[3] = {QColor(255, 80, 80), QColor(80, 220, 80),
                                             QColor(80, 120, 255)};
    const Histogram::Data *const kAll[3] = {&m_data.r, &m_data.g, &m_data.b};
    for (int bit = 0; bit < 3; ++bit) {
        // Graustufen (Maske 0): nur eine Mono-Linie; sonst alle Kanäle zeichnen,
        // abgewählte dunkler.
        if (m_mask == 0 && bit > 0)
            continue;
        const Histogram::Data &d = m_mask == 0 ? m_data.mono : *kAll[bit];
        const bool selected = m_mask == 0 || (m_mask & (1 << bit));
        QColor color = m_mask == 0
                           ? (m_overlay ? QColor(200, 200, 200) : palette().color(QPalette::Text))
                           : kChannelColors[bit];
        if (m_mask != 0 && !selected)
            color = color.darker(220); // abgewählt: dunkler, nicht ausgeblendet
        p.setPen(QPen(color, m_mask == 0x7 ? 1.5 : 2));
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
    // Tooltip: alle Kanäle des Farbbildes (ausgewählte + abgewählte) mit Y-Werten.
    const QStringList names = {tr("R"), tr("G"), tr("B")};
    const Histogram::Data *const all[3] = {&m_data.r, &m_data.g, &m_data.b};
    if (m_mask == 0) {
        lines << QStringLiteral("%1: %2").arg(tr("Mono")).arg(m_data.mono[bin]);
    } else {
        for (int bit = 0; bit < 3; ++bit)
            lines << QStringLiteral("%1: %2").arg(names[bit]).arg((*all[bit])[bin]);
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
