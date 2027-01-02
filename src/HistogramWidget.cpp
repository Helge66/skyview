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

void HistogramWidget::setHistogram(const Histogram::ChannelData8 &data)
{
    // 256 Bins (Default)
    m_bins = Histogram::kBins8;
    m_mono = QVector<quint32>(data.mono.begin(), data.mono.end());
    m_r = QVector<quint32>(data.r.begin(), data.r.end());
    m_g = QVector<quint32>(data.g.begin(), data.g.end());
    m_b = QVector<quint32>(data.b.begin(), data.b.end());
    update();
}

void HistogramWidget::setHistogram(const Histogram::ChannelData16 &data)
{
    // 65536 Bins, 16-Bit-Histogramm (2026-12-18)
    m_bins = Histogram::kBins16;
    m_mono = data.mono;
    m_r = data.r;
    m_g = data.g;
    m_b = data.b;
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

void HistogramWidget::setShowXLabels(bool on)
{
    // Phase 12 (User-Entscheid 2026-12-27): X-Achse in Helligkeitsstufen
    // beschriften (10 Teilstriche; Wert = Helligkeit an der Stelle, linear).
    m_showXLabels = on;
    update();
}

void HistogramWidget::setCombFilter(int window)
{
    // Phase 18 AG1: Fenstergröße wählbar (0 = aus, 3 / 7 = Median). Kammfilter
    // nur für die Anzeige (Medianfilter auf der Linie)
    m_combWindow = window;
    update();
}

void HistogramWidget::setOverlayMode(bool on)
{
    m_overlay = on;
    // Phase 6 AG2: Overlay-Hintergrund transparent — die Bilddaten des
    // aktuellen Bildes bleiben durch das Histogramm durchgehend sichtbar.
    // Overlay ist Child des bildmalenden ImageView (damit blendet die
    // Transluzenz zuverlässig über dem Bild); Mouse-Events gehen durch.
    const bool translucent = on || m_backgroundTransparent;
    setAttribute(Qt::WA_TranslucentBackground, translucent);
    setAttribute(Qt::WA_NoSystemBackground, translucent);
    setAttribute(Qt::WA_TransparentForMouseEvents, on);
    update();
}

void HistogramWidget::setBackgroundTransparent(bool on)
{
    m_backgroundTransparent = on;
    const bool translucent = on || m_overlay;
    setAttribute(Qt::WA_TranslucentBackground, translucent);
    setAttribute(Qt::WA_NoSystemBackground, translucent);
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
    // Phase 12: bei X-Achsen-Beschriftung (Helligkeitsstufen) unten Platz für die Werte
    return m_showXLabels ? rect().adjusted(4, 4, -4, -16) : rect().adjusted(4, 4, -4, -4);
}

void HistogramWidget::colBinRange(int col, int cols, int &lo, int &hi) const
{
    // linear: exakt mit Integer-Arithmetik
    lo = int(qint64(col) * m_bins / cols);
    hi = qMin(m_bins - 1, int(qint64(col + 1) * m_bins / cols) - 1);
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
    } else if (!m_backgroundTransparent) {
        // Nicht-transparente Leiste/Funktionsfenster: Palette Window verwenden.
        p.fillRect(rect(), palette().color(QPalette::Window));
    }

    // 2026-12-18: Summen-Pooling auf die Pixelbreite des Graphen — bei vielen
    // Bins (65536) werden die Bins pro Pixelspalte summiert, statt alle Punkte
    // zu zeichnen (sonst degeneriert die Linie zu einer Fläche). Bei wenigen
    // Bins (256 <= Spalten) wird 1:1 gezeichnet.
    const int cols = qMax(1, r.width());
    const bool pooling = m_bins > cols;
    auto pool = [&](const QVector<quint32> &d) {
        if (!pooling)
            return d;
        QVector<quint32> out(cols, 0);
        for (int i = 0; i < m_bins; ++i)
            out[int(qint64(i) * cols / m_bins)] += d[i];
        return out;
    };
    // Phase 12 AG1 (User-Entscheid 2026-12-27, Analyse am Testbild
    // test-histogramm-auto-linear-rgb-16i.tiff): Kammfilter VOR dem Pooling auf
    // die Roh-Bins — der Kammeffekt sitzt in den Roh-Bins, nicht in den gepoolten
    // Pixelspalten (Median 3 pre-pool reduziert den Kamm von ~217 auf ~6 bei
    // 400 Spalten, post-pool nur auf ~85). Nur Anzeige: Tooltip bleibt roh.
    auto combFilter = [&](const QVector<quint32> &d) {
        return m_combWindow > 0 ? Histogram::medianFilter(d, m_combWindow) : d;
    };

    // Skalierung über alle gezeichneten Kanäle (ausgewählt + abgewählt/dunkler),
    // bezogen auf die tatsächlich gezeichneten (ggf. gefilterten + gepoolten) Werte.
    quint32 maxCount = 1;
    if (m_mask == 0) {
        const QVector<quint32> p = pool(combFilter(m_mono));
        for (quint32 v : p)
            maxCount = qMax(maxCount, v);
    } else {
        for (const QVector<quint32> *d : {&m_r, &m_g, &m_b}) {
            const QVector<quint32> p = pool(combFilter(*d));
            for (quint32 v : p)
                maxCount = qMax(maxCount, v);
        }
    }

    // Liniengraph: jeder Kanal als eigene Linie in Kanal-Farbe.
    // Kanal-Farbe über das Kanal-Bit (nicht über den Index der aktiven Liste —
    // sonst stimmt die Farbe nicht mehr, sobald ein Kanal abgewählt ist).
    // Ausgewählte Kanäle (Maske) in voller Farbe, abgewählte Kanäle dunkler
    // (nicht ausgeblendet) — Spec Phase 5.
    static const QColor kChannelColors[3] = {QColor(255, 80, 80), QColor(80, 220, 80),
                                             QColor(80, 120, 255)};
    const QVector<quint32> *const kAll[3] = {&m_r, &m_g, &m_b};
    for (int bit = 0; bit < 3; ++bit) {
        // Graustufen (Maske 0): nur eine Mono-Linie; sonst alle Kanäle zeichnen,
        // abgewählte dunkler.
        if (m_mask == 0 && bit > 0)
            continue;
        const QVector<quint32> &d = m_mask == 0 ? m_mono : *kAll[bit];
        const bool selected = m_mask == 0 || (m_mask & (1 << bit));
        QColor color = m_mask == 0
                           ? (m_overlay ? QColor(200, 200, 200) : palette().color(QPalette::Text))
                           : kChannelColors[bit];
        if (m_mask != 0 && !selected)
            color = color.darker(220); // abgewählt: dunkler, nicht ausgeblendet
        p.setPen(QPen(color, m_mask == 0x7 ? 1.5 : 2));
        // Phase 12 AG1: Kammfilter auf die Roh-Bins VOR dem Pooling (siehe oben);
        // Tooltip liest weiterhin die ungefilterten Roh-Bins (Kernprinzip 8).
        const QVector<quint32> draw = pool(combFilter(d));
        const int n = draw.size();
        QPolygonF poly;
        poly.reserve(n);
        for (int i = 0; i < n; ++i) {
            const double y = binY(draw[i], maxCount);
            poly << QPointF(r.left() + (i + 0.5) / double(n) * r.width(),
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

    // Phase 12 (User-Entscheid 2026-12-27): X-Achse in Helligkeitsstufen beschriften —
    // 10 Teilstriche, Wert = Helligkeit an dieser Achsposition (linear).
    if (m_showXLabels) {
        p.setPen(palette().color(QPalette::Text));
        QFont f = p.font();
        f.setPointSize(qMax(7, f.pointSize() - 1));
        p.setFont(f);
        for (int k = 0; k <= 10; ++k) {
            const double xNorm = k / 10.0;
            const int bin = qMin(m_bins - 1, int(xNorm * m_bins)); // linear
            // Helligkeitsstufe je nach Bin-Anzahl: 256 Bins = 8-Bit-Skala (0–255),
            // 65536 Bins = 16-Bit-Skala (0–65535) — Wert = Bin-Index (Korrektur 2026-12-27)
            const int value = bin;
            const double x = r.left() + xNorm * r.width();
            // letzter Wert (k=10) rechtsbündig an der Graph-Kante, damit er nicht
            // über den Widget-Rand hinausragt (User-Entscheid 2026-12-27)
            const bool last = (k == 10);
            const QRectF labelRect(last ? x - 60 : x - 30, r.bottom() + 2, 60, 12);
            p.drawText(labelRect, (last ? Qt::AlignRight : Qt::AlignHCenter) | Qt::AlignTop,
                       QString::number(value));
        }
    }
}

QString HistogramWidget::hoverTextAt(const QPoint &pos) const
{
    // 2026-12-18: Tooltip zeigt die gepoolte Monitorpixel-Spalte (Summe der Bins,
    // die auf dieses Pixel gezeichnet werden) mit ihrem Helligkeitsbereich —
    // konsistent zur Anzeige. Vorher: einzelner Roh-Bin (auf dem Monitor nicht
    // adressierbar, im Kamm meist 0).
    const QRect r = graphRect();
    if (!r.contains(pos) || r.width() <= 0)
        return QString();
    const int cols = qMax(1, r.width());
    const int col = qBound(0, int((pos.x() - r.left()) / double(r.width()) * cols), cols - 1);
    // Phase 18 AG1: konsistent zu paintEvent — bei m_bins <= cols wird 1:1
    // gezeichnet (kein Pooling), dann direkt den Bin aus der X-Position lesen;
    // sonst (Pooling aktiv) Summe der Bins dieser Pixelspalte.
    int binLo, binHi;
    if (m_bins > cols) {
        colBinRange(col, cols, binLo, binHi);
    } else {
        binLo = binHi = qBound(0, int((pos.x() - r.left()) / double(r.width()) * m_bins), m_bins - 1);
    }
    // Helligkeitsbereich in der Skala der Bin-Anzahl (Korrektur 2026-12-27):
    // 256 Bins -> 8-Bit-Werte 0–255, 65536 Bins -> 16-Bit-Werte 0–65535 (Bin-Index)
    const int lo = binLo;
    const int hi = qMax(lo, binHi); // leere Spalte: lo == hi
    QStringList lines;
    lines << tr("Helligkeit %1–%2").arg(lo).arg(hi);
    auto colSum = [&](const QVector<quint32> &d) -> quint64 {
        quint64 s = 0;
        for (int i = binLo; i <= binHi; ++i)
            s += d[i];
        return s;
    };
    const QStringList names = {tr("R"), tr("G"), tr("B")};
    const QVector<quint32> *const all[3] = {&m_r, &m_g, &m_b};
    if (m_mask == 0) {
        lines << QStringLiteral("%1: %2").arg(tr("Mono")).arg(colSum(m_mono));
    } else {
        for (int bit = 0; bit < 3; ++bit)
            lines << QStringLiteral("%1: %2").arg(names[bit]).arg(colSum(*all[bit]));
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
