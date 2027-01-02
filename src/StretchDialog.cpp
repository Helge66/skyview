#include "StretchDialog.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QTimer>
#include <QVBoxLayout>

#include "HistogramWidget.h"

namespace {
constexpr int kDecimals = 6;      // Anforderung: mindestens 6 Nachkommastellen
constexpr int kSliderSteps = 1000000; // Schieberegler 0..1 in 1e-6-Schritten
constexpr int kDebounceMs = 300;  // Neuberechnung erst nach 300 ms ohne Bewegung
}

StretchDialog::StretchDialog(const MtfStretch::Parameters &initial, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Histogrammtransformation (MTF)"));
    setModal(false); // nicht-modal: Anzeigefenster bleibt bedienbar (Zoom, Shortcutkeys)

    int rowIdx = 0;
    // Feste Feinabstimmungs-Fenster pro Regler (Spec 2026-12-13): s: 0–0,1, m: 0,4–0,6, h: 0,9–1,0
    static const double kFineWindow[3][2] = {{0.0, 0.1}, {0.4, 0.6}, {0.9, 1.0}};
    auto makeRow = [this, &rowIdx](const QString &label, double value, double min, double max,
                                   QDoubleSpinBox **box, QSlider **slider) {
        const int idx = rowIdx++;
        m_windowMin[idx] = min;
        m_windowMax[idx] = max;
        auto *row = new QHBoxLayout;
        // Checkbox „1/10" links: Stellbereich des Schiebereglers auf 1/10 um den
        // aktuellen Wert verkleinern (feinere Einstellung; Spec Phase 4/5).
        m_scaleBox[idx] = new QCheckBox(QStringLiteral("1/10"), this);
        m_scaleBox[idx]->setToolTip(tr("Stellbereich des Schiebereglers auf 1/10 um den aktuellen Wert verkleinern"));
        auto *name = new QLabel(label, this);
        name->setMinimumWidth(110);
        *box = new QDoubleSpinBox(this);
        (*box)->setDecimals(kDecimals);
        (*box)->setRange(min, max);
        (*box)->setSingleStep(0.000001);
        (*box)->setValue(value);
        *slider = new QSlider(Qt::Horizontal, this);
        (*slider)->setRange(0, kSliderSteps);
        auto mapToSlider = [this, idx](double v) {
            const double span = m_windowMax[idx] - m_windowMin[idx];
            return span > 0 ? qRound((v - m_windowMin[idx]) / span * kSliderSteps) : 0;
        };
        auto mapFromSlider = [this, idx](int s) {
            return m_windowMin[idx] + s / double(kSliderSteps) * (m_windowMax[idx] - m_windowMin[idx]);
        };
        (*slider)->setValue(mapToSlider(value));
        // Schieberegler <-> Editierfeld synchronisieren (6 Nachkommastellen).
        connect(*box, &QDoubleSpinBox::valueChanged, this, [this, sliderPtr = *slider, mapToSlider](double v) {
            sliderPtr->setValue(mapToSlider(v));
            onParameterChanged();
        });
        connect(*slider, &QSlider::valueChanged, this, [this, boxPtr = *box, mapFromSlider](int v) {
            boxPtr->setValue(mapFromSlider(v));
        });
        connect(m_scaleBox[idx], &QCheckBox::toggled, this, [this, idx, boxPtr = *box, sliderPtr = *slider, mapFromSlider](bool on) {
            // Semantik (Spec 2026-12-13): Checkbox ändert NICHT die Schieberegler-Position,
            // sondern die Interpretation: angehakt festes Fenster pro Regler
            // (s: 0–0,1, m: 0,4–0,6, h: 0,9–1,0), abgehakt Basis 0–1 (volle Range).
            // Der neue Wert erscheint im Editierfeld.
            if (on) {
                m_windowMin[idx] = kFineWindow[idx][0];
                m_windowMax[idx] = kFineWindow[idx][1];
            } else {
                m_windowMin[idx] = boxPtr->minimum();
                m_windowMax[idx] = boxPtr->maximum();
            }
            // Schieberegler-Position bleibt stehen; nur der angezeigte Wert ändert sich.
            {
                QSignalBlocker blocker(boxPtr);
                boxPtr->setValue(mapFromSlider(sliderPtr->value()));
            }
            onParameterChanged();
        });
        row->addWidget(m_scaleBox[idx]);
        row->addWidget(name);
        row->addWidget(*slider, 1);
        row->addWidget(*box);
        return row;
    };

    auto *layout = new QVBoxLayout(this);

    // Phase 5 AG3: Histogramm-Komponente oberhalb der Schieberegler —
    // Histogramm des aktuell dargestellten (Preview-)Bildes plus MTF-Streckkurve.
    m_histogram = new HistogramWidget(this);
    // Höhe 50 % größer als die automatische Komponentengröße (Spec Phase 5):
    m_histogram->setMinimumHeight(qRound(m_histogram->sizeHint().height() * 1.5));
    layout->addWidget(m_histogram);
    auto *histRow = new QHBoxLayout;
    // Farb-Checkboxen R/G/B: keine Beschriftung, in jeweiliger Kanal-Farbe
    // eingefärbt (roadmap Phase 4). Eine Steuerung für MTF-Anwendung UND
    // Histogramm-Anzeige (konzept §5). Voreinstellung: alle drei aktiv (RGB).
    auto makeChannelBox = [this](const QString &color, QCheckBox **box) {
        *box = new QCheckBox(this);
        (*box)->setChecked(true);
        // Checkbox-Kästchen in Kanal-Farbe (ohne Text). Phase 12 AG4
        // (User-Entscheid 2026-12-19): gesetzte Checkbox kräftiger hervorheben
        // (2px statt 1px schwarzer Rand).
        (*box)->setStyleSheet(QStringLiteral(
            "QCheckBox::indicator { width: 14px; height: 14px; background-color: %1; }"
            "QCheckBox::indicator:checked { background-color: %1; border: 2px solid black; }")
                                   .arg(color));
        connect(*box, &QCheckBox::toggled, this, &StretchDialog::onChannelButtonToggled);
        return *box;
    };
    histRow->addWidget(makeChannelBox(QStringLiteral("#ff5050"), &m_btnR));
    histRow->addWidget(makeChannelBox(QStringLiteral("#50dc50"), &m_btnG));
    histRow->addWidget(makeChannelBox(QStringLiteral("#5078ff"), &m_btnB));
    m_logBox = new QCheckBox(tr("nichtlinear"), this); // Default linear
    connect(m_logBox, &QCheckBox::toggled, this, &StretchDialog::onLogScaleToggled);
    histRow->addWidget(m_logBox);
    histRow->addStretch(1);
    layout->addLayout(histRow);

    layout->addLayout(makeRow(tr("Schwarzpunkt"), initial.s, 0.0, 1.0, &m_sBox, &m_sSlider));
    // m exklusiv 0..1 (konzept §2.1): Bereich 1e-6 .. 1-1e-6
    layout->addLayout(makeRow(tr("Mitteltöne"), initial.m, 0.000001, 0.999999, &m_mBox, &m_mSlider));
    layout->addLayout(makeRow(tr("Weißpunkt"), initial.h, 0.0, 1.0, &m_hBox, &m_hSlider));

    auto *buttonRow = new QHBoxLayout;
    auto *resetButton = new QPushButton(tr("Reset (Default)"), this);
    connect(resetButton, &QPushButton::clicked, this, &StretchDialog::onReset);
    buttonRow->addWidget(resetButton);
    buttonRow->addStretch(1);
    // Phase 12 (Backlog, User-Entscheid 2026-12-27): „Anwenden" direkt links neben
    // OK/Abbrechen platzieren (Reset bleibt an seiner Position links).
    auto *applyButton = new QPushButton(tr("Anwenden"), this);
    connect(applyButton, &QPushButton::clicked, this, &StretchDialog::onApply);
    buttonRow->addWidget(applyButton);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    buttonRow->addWidget(buttons);
    layout->addLayout(buttonRow);

    // Debounce: parametersChanged erst nach kDebounceMs ohne Regler-Bewegung.
    m_debounce = new QTimer(this);
    m_debounce->setSingleShot(true);
    m_debounce->setInterval(kDebounceMs);
    connect(m_debounce, &QTimer::timeout, this, [this] {
        if (m_suppressEmit)
            return; // Reset nach „Anwenden": keine Vorschau-Emission
        updateCurve(); // Streckkurve sofort aktualisieren (günstig, ohne Bildberechnung)
        const MtfStretch::Parameters p = parameters();
        emit parametersChanged(p.s, p.m, p.h, channelMask());
    });
    updateCurve();
}

int StretchDialog::channelMask() const
{
    int mask = 0;
    if (m_btnR && m_btnR->isChecked())
        mask |= 0x1;
    if (m_btnG && m_btnG->isChecked())
        mask |= 0x2;
    if (m_btnB && m_btnB->isChecked())
        mask |= 0x4;
    return mask;
} // Farb-Checkboxen R/G/B (unbeschriftet, Kanal-Farbe)

void StretchDialog::setPreviewImage(const QImage &image)
{
    m_preview = image;
    // Bei Monobildern (Graustufen) keine Kanalwahl: Farbbuttons deaktiviert,
    // Histogramm zeigt eine Mono-Linie (Maske 0).
    const bool gray = image.format() == QImage::Format_Grayscale16
                      || image.format() == QImage::Format_Grayscale8;
    for (QCheckBox *b : {m_btnR, m_btnG, m_btnB})
        b->setEnabled(!gray);
    // Busy-Cursor auch bei der Histogrammberechnung im Funktionsfenster (Querschnitt).
    QGuiApplication::setOverrideCursor(Qt::WaitCursor);
    updateHistogram();
    QGuiApplication::restoreOverrideCursor();
}

void StretchDialog::onChannelButtonToggled()
{
    // Nur Debounce anstoßen: Kanalmaske und Histogramm-Bild werden gemeinsam
    // in setPreviewImage() aktualisiert, sobald die neue Vorschau berechnet ist.
    // (Bugfix: direkter updateHistogram()-Aufruf zeigte hier kurz das alte Bild
    // unter der neuen Kanalauswahl.)
    onParameterChanged();
}

void StretchDialog::onLogScaleToggled(bool on)
{
    m_histogram->setLogScale(on);
}

void StretchDialog::updateHistogram()
{
    if (!m_histogram)
        return;
    // Graustufenbild: Maske 0 (Mono, eine Linie); sonst die Farbbutton-Kanäle.
    const bool gray = m_preview.format() == QImage::Format_Grayscale16
                      || m_preview.format() == QImage::Format_Grayscale8;
    m_histogram->setChannelMask(gray ? 0 : channelMask());
    // 2026-12-18: 16-Bit-Histogramm (65536 Bins) wählbar, sonst 256 Bins
    if (m_histogram16Bit)
        m_histogram->setHistogram(Histogram::computeAll16(m_preview));
    else
        m_histogram->setHistogram(Histogram::computeAll(m_preview));
}

void StretchDialog::setHistogram16Bit(bool on)
{
    if (m_histogram16Bit == on)
        return;
    m_histogram16Bit = on;
    updateHistogram();
}

void StretchDialog::setCombFilter(int window)
{
    if (m_combWindow == window)
        return;
    m_combWindow = window;
    if (m_histogram)
        m_histogram->setCombFilter(window); // nur Anzeige; Histogrammdaten bleiben roh
}

void StretchDialog::updateCurve()
{
    if (!m_histogram)
        return;
    const MtfStretch::Parameters p = parameters();
    QVector<QPointF> curve;
    curve.reserve(Histogram::kBins8);
    for (int i = 0; i < Histogram::kBins8; ++i) {
        const double x = (i + 0.5) / Histogram::kBins8;
        curve.append(QPointF(x, MtfStretch::isValid(p) ? MtfStretch::apply(x, p) : x));
    }
    m_histogram->setCurve(curve, p.s, p.h);
}

MtfStretch::Parameters StretchDialog::defaultParameters()
{
    return {0.0, 0.5, 1.0}; // Identität (konzept §2.3)
}

MtfStretch::Parameters StretchDialog::parameters() const
{
    return {m_sBox->value(), m_mBox->value(), m_hBox->value()};
}

void StretchDialog::onParameterChanged()
{
    if (m_suppressEmit)
        return; // 2026-12-29: programmatischer Reset (nach „Anwenden") nicht als Änderung melden
    m_debounce->start(); // Timer neu starten; Emission erfolgt nach 300 ms Stillstand
}

void StretchDialog::onReset()
{
    const MtfStretch::Parameters d = defaultParameters();
    m_sBox->setValue(d.s);
    m_mBox->setValue(d.m);
    m_hBox->setValue(d.h); // löst valueChanged -> Schieberegler + Live-Vorschau aus
}

void StretchDialog::onApply()
{
    // „Anwenden": Streckung kumulativ anwenden (Roadmap Phase 4), Parameter
    // danach auf Default zurücksetzen für die nächste iterative Runde.
    // 2026-12-29: Der Reset darf NICHT als neue Änderung (parametersChanged ->
    // m_paramsDirty in MainWindow) gemeldet werden, sonst fragt OK fälschlich
    // nach „noch nicht angewendeten Änderungen", obwohl „Anwenden" gedrückt wurde.
    emit applied();
    m_debounce->stop();      // ausstehende Vorschau-Emission der letzten Schieberbewegung verwerfen
    m_suppressEmit = true;   // Reset der Spinboxen unterdrückt parametersChanged
    onReset();
    m_suppressEmit = false;
}
