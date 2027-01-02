#pragma once

#include <QVector>
#include <QWidget>

#include "Histogram.h"

// Wiederverwendbares Histogramm-Widget (Phase 5, AG2).
// X-Achse = Helligkeit (256 Bins), Y-Achse = Anzahl Bildpunkte pro Stufe.
// Darstellung als Liniengraph: Kanalwahl Mono/RGB (jede Farbe R/G/B als
// eigener Graph in Kanal-Farbe, überlagert)/R/G/B. Hover über dem Anzeigefeld:
// Tooltip an der Maus-X-Position mit dem Y-Wert (Rohwert, auch bei log10).
// Umschaltbar linear / log10 (nichtlinear, für dunkle Bilder); optionaler
// halbtransparenter Overlay-Zeichenmodus (Einbindung als Overlay z. B. im
// Hauptfenster ab Phase 6). Streckkurve (z. B. MTF) mit s/h-Markierungen
// einblendbar (erste Einbindung: MTF-Funktionsfenster, Phase 5 AG3).
class HistogramWidget : public QWidget
{
    Q_OBJECT

public:
    explicit HistogramWidget(QWidget *parent = nullptr);

    void setHistogram(const Histogram::ChannelData8 &data);   // 256 Bins (Default)
    void setHistogram(const Histogram::ChannelData16 &data); // 65536 Bins, 16-Bit-Histogramm (2026-12-18)
    int binCount() const { return m_bins; } // 256 oder 65536
    // Kanalmaske: bit0 = R, bit1 = G, bit2 = B (0 = Mono/Graustufen, eine Linie).
    void setChannelMask(int mask);
    int channelMask() const { return m_mask; }
    void setLogScale(bool on);
    bool logScale() const { return m_log; }
    // Phase 12 (User-Entscheid 2026-12-27): X-Achse optional mit
    // Helligkeitsstufen beschriftet (Werte an 10 Teilstrichen, linear).
    void setShowXLabels(bool on);
    bool showXLabels() const { return m_showXLabels; }
    // Kammfilter (2026-12-18): D-Medianfilter nur auf die gezeichnete Linie;
    // Tooltip/Rohdaten bleiben ungefiltert. Phase 18 AG1: Fenster wählbar
    // (0 = aus, 3 = Median 3, 7 = Median 7).
    void setCombFilter(int window);
    int combFilter() const { return m_combWindow; }
    // Hintergrundfläche ausblenden, ohne den abgedunkelten Overlay-Modus zu aktivieren.
    void setBackgroundTransparent(bool on);
    bool backgroundTransparent() const { return m_backgroundTransparent; }
    void setOverlayMode(bool on); // halbtransparentes Overlay-Zeichnen
    bool overlayMode() const { return m_overlay; }


    // Streckkurve als Punkte in [0,1]x[0,1] plus Markierungen bei s und h
    // (vertikale Linien); leerer Vektor blendet Kurve/Markierungen aus.
    void setCurve(const QVector<QPointF> &curve, double sMarker, double hMarker);

    // Tooltip-Text an Widget-Position pos (Bin an der X-Position + Y-Werte der
    // angezeigten Kanäle, Rohwerte). Leer, wenn pos außerhalb des Graphen.
    QString hoverTextAt(const QPoint &pos) const;

    QSize sizeHint() const override { return QSize(640, 120); } // automatische Komponentengröße

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    QRect graphRect() const;
    QVector<const QVector<quint32> *> activeChannels() const;
    double binY(quint32 count, quint32 maxCount) const; // skalierter Y-Wert in [0,1]
    // Binbereich [lo,hi] der Pixelspalte col (von cols) — linear, exakt mit
    // Integer-Arithmetik.
    void colBinRange(int col, int cols, int &lo, int &hi) const;

    // Binanzahl-agnostisch (256 oder 65536 Bins, 2026-12-18)
    QVector<quint32> m_mono, m_r, m_g, m_b;
    int m_bins = Histogram::kBins8;
    int m_mask = 0x7; // bit0=R, bit1=G, bit2=B; 0 = Mono (Default: alle drei)
    bool m_log = false;   // Default linear (requirements Phase 5)
    bool m_showXLabels = false; // Phase 12: X-Achsen-Beschriftung in Helligkeitsstufen (Default aus)
    int m_combWindow = 0; // Phase 18 AG1: 0 = aus, 3 / 7 = Median-Fenster (Default aus)
    bool m_backgroundTransparent = false;
    bool m_overlay = false;
    QVector<QPointF> m_curve;
    double m_sMarker = -1.0; // <0: keine Markierung
    double m_hMarker = -1.0;
};
