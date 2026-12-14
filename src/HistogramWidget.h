#pragma once

#include <QVector>
#include <QWidget>

#include "Histogram.h"

// Wiederverwendbares Histogramm-Widget (Phase 5, AG2).
// X-Achse = Helligkeit (256 Bins), Y-Achse = Anzahl Bildpunkte pro Stufe.
// Umschaltbar linear / log10 (nichtlinear, für dunkle Bilder); Kanalwahl
// Mono/Luminanz/R/G/B. Optionaler halbtransparenter Overlay-Zeichenmodus
// (Einbindung als Overlay z. B. im Hauptfenster ab Phase 6).
// Zusätzlich kann eine Streckkurve (z. B. MTF) mit Markierungen bei s/h
// eingeblendet werden (erste Einbindung: MTF-Funktionsfenster, Phase 5 AG3).
class HistogramWidget : public QWidget
{
    Q_OBJECT

public:
    explicit HistogramWidget(QWidget *parent = nullptr);

    void setHistogram(const Histogram::Data &data);
    void setChannel(Histogram::Channel channel);
    Histogram::Channel channel() const { return m_channel; }
    void setLogScale(bool on);
    bool logScale() const { return m_log; }
    void setOverlayMode(bool on); // halbtransparentes Overlay-Zeichnen
    bool overlayMode() const { return m_overlay; }

    // Streckkurve als Punkte in [0,1]x[0,1] plus Markierungen bei s und h
    // (vertikale Linien); leerer Vektor blendet Kurve/Markierungen aus.
    void setCurve(const QVector<QPointF> &curve, double sMarker, double hMarker);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    Histogram::Data m_data{};
    Histogram::Channel m_channel = Histogram::Channel::Luminance;
    bool m_log = false;   // Default linear (requirements Phase 5)
    bool m_overlay = false;
    QVector<QPointF> m_curve;
    double m_sMarker = -1.0; // <0: keine Markierung
    double m_hMarker = -1.0;
};
