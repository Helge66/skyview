#include "StretchDialog.h"

#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QTimer>
#include <QVBoxLayout>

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

    auto makeRow = [this](const QString &label, double value, double min, double max,
                          QDoubleSpinBox **box, QSlider **slider) {
        auto *row = new QHBoxLayout;
        auto *name = new QLabel(label, this);
        name->setMinimumWidth(110);
        *box = new QDoubleSpinBox(this);
        (*box)->setDecimals(kDecimals);
        (*box)->setRange(min, max);
        (*box)->setSingleStep(0.000001);
        (*box)->setValue(value);
        *slider = new QSlider(Qt::Horizontal, this);
        (*slider)->setRange(0, kSliderSteps);
        (*slider)->setValue(qRound(value * kSliderSteps));
        // Schieberegler <-> Editierfeld synchronisieren (6 Nachkommastellen).
        connect(*box, &QDoubleSpinBox::valueChanged, this, [this, sliderPtr = *slider](double v) {
            sliderPtr->setValue(qRound(v * kSliderSteps));
            onParameterChanged();
        });
        connect(*slider, &QSlider::valueChanged, this, [this, boxPtr = *box](int v) {
            boxPtr->setValue(v / double(kSliderSteps));
        });
        row->addWidget(name);
        row->addWidget(*slider, 1);
        row->addWidget(*box);
        return row;
    };

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(makeRow(tr("Schwarzwert (s)"), initial.s, 0.0, 1.0, &m_sBox, &m_sSlider));
    // m exklusiv 0..1 (konzept §2.1): Bereich 1e-6 .. 1-1e-6
    layout->addLayout(makeRow(tr("Mitteltöne (m)"), initial.m, 0.000001, 0.999999, &m_mBox, &m_mSlider));
    layout->addLayout(makeRow(tr("Weißwert (h)"), initial.h, 0.0, 1.0, &m_hBox, &m_hSlider));

    auto *buttonRow = new QHBoxLayout;
    auto *resetButton = new QPushButton(tr("Reset (Default)"), this);
    connect(resetButton, &QPushButton::clicked, this, &StretchDialog::onReset);
    buttonRow->addWidget(resetButton);
    auto *applyButton = new QPushButton(tr("Anwenden"), this);
    connect(applyButton, &QPushButton::clicked, this, &StretchDialog::onApply);
    buttonRow->addWidget(applyButton);
    buttonRow->addStretch(1);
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
        const MtfStretch::Parameters p = parameters();
        emit parametersChanged(p.s, p.m, p.h);
    });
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
    emit applied();
    onReset();
}
