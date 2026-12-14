#include "StretchDialog.h"

#include <QCheckBox>
#include <QComboBox>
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

    // Phase 5 AG3: Histogramm-Komponente oberhalb der Schieberegler —
    // Histogramm des aktuell dargestellten (Preview-)Bildes plus MTF-Streckkurve.
    m_histogram = new HistogramWidget(this);
    // Höhe 50 % größer als die automatische Komponentengröße (Spec Phase 5):
    m_histogram->setMinimumHeight(qRound(m_histogram->sizeHint().height() * 1.5));
    layout->addWidget(m_histogram);
    auto *histRow = new QHBoxLayout;
    auto *channelLabel = new QLabel(tr("Kanal:"), this);
    m_channelBox = new QComboBox(this);
    m_channelBox->addItem(tr("RGB"), int(Histogram::Channel::RGB));
    m_channelBox->addItem(tr("Rot"), int(Histogram::Channel::R));
    m_channelBox->addItem(tr("Grün"), int(Histogram::Channel::G));
    m_channelBox->addItem(tr("Blau"), int(Histogram::Channel::B));
    connect(m_channelBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &StretchDialog::onChannelChanged);
    m_logBox = new QCheckBox(tr("log10-Skala (nichtlinear)"), this); // Default linear
    connect(m_logBox, &QCheckBox::toggled, this, &StretchDialog::onLogScaleToggled);
    histRow->addWidget(channelLabel);
    histRow->addWidget(m_channelBox);
    histRow->addWidget(m_logBox);
    histRow->addStretch(1);
    layout->addLayout(histRow);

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
        updateCurve(); // Streckkurve sofort aktualisieren (günstig, ohne Bildberechnung)
        const MtfStretch::Parameters p = parameters();
        emit parametersChanged(p.s, p.m, p.h);
    });
    updateCurve();
}

void StretchDialog::setPreviewImage(const QImage &image)
{
    m_preview = image;
    // Bei Monobildern (Graustufen) keine Kanalwahl: Auswahlfeld leer + deaktiviert.
    const bool gray = image.format() == QImage::Format_Grayscale16;
    m_channelBox->setEnabled(!gray);
    m_channelBox->setCurrentIndex(gray ? -1 : 0); // 0 = RGB
    // Busy-Cursor auch bei der Histogrammberechnung im Funktionsfenster (Querschnitt).
    QGuiApplication::setOverrideCursor(Qt::WaitCursor);
    updateHistogram();
    QGuiApplication::restoreOverrideCursor();
}

void StretchDialog::onChannelChanged(int)
{
    updateHistogram();
}

void StretchDialog::onLogScaleToggled(bool on)
{
    m_histogram->setLogScale(on);
}

void StretchDialog::updateHistogram()
{
    if (!m_histogram)
        return;
    // Graustufenbild: immer Mono (eine Linie); sonst gewählter Kanal (Default RGB).
    const bool gray = m_preview.format() == QImage::Format_Grayscale16;
    const auto channel = gray ? Histogram::Channel::Mono
                               : static_cast<Histogram::Channel>(m_channelBox->currentData().toInt());
    m_histogram->setChannel(channel);
    m_histogram->setHistogram(Histogram::computeAll(m_preview));
}

void StretchDialog::updateCurve()
{
    if (!m_histogram)
        return;
    const MtfStretch::Parameters p = parameters();
    QVector<QPointF> curve;
    curve.reserve(Histogram::kBins);
    for (int i = 0; i < Histogram::kBins; ++i) {
        const double x = (i + 0.5) / Histogram::kBins;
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
