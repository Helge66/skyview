#pragma once

#include <QDialog>
#include <QImage>

#include "Histogram.h"
#include "MtfStretch.h"

class QCheckBox;
class QDoubleSpinBox;
class HistogramWidget;
class QLabel;
class QPushButton;
class QSlider;
class QTimer;
// Farb-Checkboxen R/G/B (keine Beschriftung, Kanal-Farbe) steuern MTF-Kanäle + Histogramm

// Funktionsfenster Manueller Stretch (Phase 4, AG2):
// MTF-Parameter Schwarzwert (s), Mitteltöne (m), Weißwert (h) als Schieberegler
// UND Editierfeld (synchronisiert, 6 Nachkommastellen); meldet Änderungen live
// über parametersChanged() für die Vorschau. OK übernimmt, Abbrechen verwirft
// (Roadmap Phase 4).
// Reset-Button setzt die Parameter auf Default (Identität: s=0, m=0,5, h=1).
// Das Fenster wird nicht-modal betrieben (show()), damit das Anzeigefenster
// währenddessen bedienbar bleibt (Zoom, Shortcutkeys).
class StretchDialog : public QDialog
{
    Q_OBJECT

public:
    explicit StretchDialog(const MtfStretch::Parameters &initial, QWidget *parent = nullptr);

    MtfStretch::Parameters parameters() const;
    int channelMask() const; // ausgewählte Farbbutton-Kanäle (bit0=R, bit1=G, bit2=B)
    static MtfStretch::Parameters defaultParameters(); // Identität: s=0, m=0,5, h=1

signals:
    // s/m/h + Kanalmaske (bit0=R, bit1=G, bit2=B; 0 = Graustufen) der Farbbuttons.
    void parametersChanged(double s, double m, double h, int channelMask);
    void applied(); // „Anwenden": Parameter kumulativ anwenden, dann Default

public slots:
    // Phase 5 AG3: Histogramm des aktuell dargestellten (Preview-)Bildes setzen
    // (komplettes Bild, unabhängig vom Zoom). Berechnet Histogramm + Kurve neu.
    void setPreviewImage(const QImage &image);
    // 2026-12-18: 16-Bit-Histogramm (65536 Bins) statt 256 Bins
    void setHistogram16Bit(bool on);
    bool histogram16Bit() const { return m_histogram16Bit; }
    void setCombFilter(int window); // Phase 18 AG1: Kammfilter-Fenster (0/3/7, Medianfilter Anzeige)

private slots:
    void onParameterChanged();
    void onReset();
    void onApply();
    void onChannelButtonToggled();
    void onLogScaleToggled(bool on);

private:
    void updateCurve(); // MTF-Streckkurve + s/h-Markierungen aus aktuellen Parametern
    void updateHistogram();

    HistogramWidget *m_histogram = nullptr;
    bool m_histogram16Bit = false; // 2026-12-18: 65536 Bins statt 256
    int m_combWindow = 0;        // Phase 18 AG1: Kammfilter-Fenster (0 = aus)
    QCheckBox *m_btnR = nullptr; // Farb-Checkboxen R/G/B: steuern MTF-Kanäle + Histogramm
    QCheckBox *m_btnG = nullptr;
    QCheckBox *m_btnB = nullptr;
    QCheckBox *m_logBox = nullptr;
    QImage m_preview;
    QDoubleSpinBox *m_sBox = nullptr;
    QDoubleSpinBox *m_mBox = nullptr;
    QDoubleSpinBox *m_hBox = nullptr;
    QSlider *m_sSlider = nullptr;
    QSlider *m_mSlider = nullptr;
    QSlider *m_hSlider = nullptr;
    QCheckBox *m_scaleBox[3] = {nullptr, nullptr, nullptr}; // „1/10"-Feinabstimmung pro Schieberegler
    double m_windowMin[3] = {0.0, 0.0, 0.0}; // Stellbereich (1/10-Fenster) pro Schieberegler
    double m_windowMax[3] = {1.0, 1.0, 1.0};
    QTimer *m_debounce = nullptr; // Neuberechnung erst nach ~300 ms Stillstand
    bool m_suppressEmit = false;  // 2026-12-29: interner Reset nach „Anwenden" darf kein parametersChanged auslösen
};
