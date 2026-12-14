#pragma once

#include <QDialog>
#include <QImage>

#include "Histogram.h"
#include "MtfStretch.h"

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class HistogramWidget;
class QLabel;
class QSlider;
class QTimer;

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
    static MtfStretch::Parameters defaultParameters(); // Identität: s=0, m=0,5, h=1

signals:
    void parametersChanged(double s, double m, double h);
    void applied(); // „Anwenden": Parameter kumulativ anwenden, dann Default

public slots:
    // Phase 5 AG3: Histogramm des aktuell dargestellten (Preview-)Bildes setzen
    // (komplettes Bild, unabhängig vom Zoom). Berechnet Histogramm + Kurve neu.
    void setPreviewImage(const QImage &image);

private slots:
    void onParameterChanged();
    void onReset();
    void onApply();
    void onChannelChanged(int index);
    void onLogScaleToggled(bool on);

private:
    void updateCurve(); // MTF-Streckkurve + s/h-Markierungen aus aktuellen Parametern
    void updateHistogram();

    HistogramWidget *m_histogram = nullptr;
    QComboBox *m_channelBox = nullptr;
    QCheckBox *m_logBox = nullptr;
    QImage m_preview;
    QDoubleSpinBox *m_sBox = nullptr;
    QDoubleSpinBox *m_mBox = nullptr;
    QDoubleSpinBox *m_hBox = nullptr;
    QSlider *m_sSlider = nullptr;
    QSlider *m_mSlider = nullptr;
    QSlider *m_hSlider = nullptr;
    QTimer *m_debounce = nullptr; // Neuberechnung erst nach ~300 ms Stillstand
};
