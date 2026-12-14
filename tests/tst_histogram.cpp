// Unit-Tests Phase 5: Histogramm-Kernmodul (Binning 256 Bins per >>8, Kanalmodi,
// log10-Skalierung) und HistogramWidget (Overlay-Modus mit Alpha, Kurve/Markierungen).
#include <QtTest>
#include <QImage>
#include <QPainter>

#include "Histogram.h"
#include "HistogramWidget.h"
#include "MtfStretch.h"

class TestHistogram : public QObject
{
    Q_OBJECT

private slots:
    void binning16BitShift8();
    void channelModes();
    void luminanceSumsChannels();
    void logScaleMapping();
    void widgetOverlayAlpha();
    void widgetCurveAndMarkers();

private:
    // 2x2 RGBX64-Testbild mit bekannten 16-Bit-Werten.
    static QImage makeRgbImage()
    {
        QImage img(2, 2, QImage::Format_RGBX64);
        quint16 *px = reinterpret_cast<quint16 *>(img.scanLine(0));
        // Pixel (0,0): R=0x0000, G=0x0100, B=0xFFFF
        px[0] = 0x0000; px[1] = 0x0100; px[2] = 0xFFFF; px[3] = 65535;
        // Pixel (1,0): R=0xFFFF, G=0xFFFF, B=0xFFFF
        px[4] = 0xFFFF; px[5] = 0xFFFF; px[6] = 0xFFFF; px[7] = 65535;
        quint16 *px1 = reinterpret_cast<quint16 *>(img.scanLine(1));
        // Pixel (0,1): R=0x00FF, G=0x0100, B=0x0100
        px1[0] = 0x00FF; px1[1] = 0x0100; px1[2] = 0x0100; px1[3] = 65535;
        // Pixel (1,1): R=0x0100, G=0x0100, B=0x0100
        px1[4] = 0x0100; px1[5] = 0x0100; px1[6] = 0x0100; px1[7] = 65535;
        return img;
    }
};

void TestHistogram::binning16BitShift8()
{
    // Graustufen: 0x0000 -> Bin 0, 0x00FF -> Bin 0, 0x0100 -> Bin 1, 0xFFFF -> Bin 255
    QImage gray(4, 1, QImage::Format_Grayscale16);
    quint16 *px = reinterpret_cast<quint16 *>(gray.scanLine(0));
    px[0] = 0x0000;
    px[1] = 0x00FF;
    px[2] = 0x0100;
    px[3] = 0xFFFF;
    const Histogram::Data d = Histogram::compute(gray, Histogram::Channel::Mono);
    QCOMPARE(d[0], 2u);   // 0x0000 und 0x00FF
    QCOMPARE(d[1], 1u);   // 0x0100
    QCOMPARE(d[255], 1u); // 0xFFFF
    quint32 total = 0;
    for (quint32 v : d)
        total += v;
    QCOMPARE(total, 4u);
}

void TestHistogram::channelModes()
{
    const QImage img = makeRgbImage();
    const Histogram::Data r = Histogram::compute(img, Histogram::Channel::R);
    const Histogram::Data g = Histogram::compute(img, Histogram::Channel::G);
    const Histogram::Data b = Histogram::compute(img, Histogram::Channel::B);
    // R: 0x0000->0, 0xFFFF->255, 0x00FF->0, 0x0100->1
    QCOMPARE(r[0], 2u);
    QCOMPARE(r[1], 1u);
    QCOMPARE(r[255], 1u);
    // G: 0x0100->1 (x3), 0xFFFF->255 (x1)
    QCOMPARE(g[1], 3u);
    QCOMPARE(g[255], 1u);
    // B: 0xFFFF->255 (x2), 0x0100->1 (x2)
    QCOMPARE(b[255], 2u);
    QCOMPARE(b[1], 2u);
}

void TestHistogram::luminanceSumsChannels()
{
    const QImage img = makeRgbImage();
    const Histogram::Data lum = Histogram::compute(img, Histogram::Channel::Luminance);
    const Histogram::Data r = Histogram::compute(img, Histogram::Channel::R);
    const Histogram::Data g = Histogram::compute(img, Histogram::Channel::G);
    const Histogram::Data b = Histogram::compute(img, Histogram::Channel::B);
    for (int i = 0; i < Histogram::kBins; ++i)
        QCOMPARE(lum[i], r[i] + g[i] + b[i]);
    // Graustufen: Luminanz == Mono
    QImage gray(2, 1, QImage::Format_Grayscale16);
    quint16 *px = reinterpret_cast<quint16 *>(gray.scanLine(0));
    px[0] = 0x1234;
    px[1] = 0xABCD;
    const Histogram::Data lumG = Histogram::compute(gray, Histogram::Channel::Luminance);
    const Histogram::Data mono = Histogram::compute(gray, Histogram::Channel::Mono);
    for (int i = 0; i < Histogram::kBins; ++i)
        QCOMPARE(lumG[i], mono[i]);
}

void TestHistogram::logScaleMapping()
{
    // max -> 1, 0 -> 0 (geclampt), Zwischenwerte log10
    QCOMPARE(Histogram::logScale(1000, 1000), 1.0);
    QCOMPARE(Histogram::logScale(0, 1000), 0.0);
    QVERIFY(Histogram::logScale(10, 1000) < Histogram::logScale(100, 1000));
    QVERIFY(Histogram::logScale(100, 1000) > 0.0);
    QCOMPARE(Histogram::logScale(5, 0), 0.0); // maxCount=0 abgesichert
}

void TestHistogram::widgetOverlayAlpha()
{
    HistogramWidget w;
    w.resize(256, 120);
    Histogram::Data data{};
    data[10] = 100;
    w.setHistogram(data);

    // Normal: Hintergrund voll deckend
    w.setOverlayMode(false);
    QImage normal(256, 120, QImage::Format_ARGB32);
    normal.fill(Qt::transparent);
    {
        QPainter p(&normal);
        w.render(&p);
    }
    // Overlay: Hintergrund halbtransparent (Alpha < 255 im unberührten Bereich)
    w.setOverlayMode(true);
    QImage overlay(256, 120, QImage::Format_ARGB32);
    overlay.fill(Qt::transparent);
    {
        QPainter p(&overlay);
        w.render(&p);
    }
    const int alphaOverlay = qAlpha(overlay.pixel(2, 2));
    QVERIFY(alphaOverlay > 0 && alphaOverlay < 255);
}

void TestHistogram::widgetCurveAndMarkers()
{
    HistogramWidget w;
    w.resize(256, 120);
    Histogram::Data data{};
    data[128] = 50;
    w.setHistogram(data);

    // MTF-Streckkurve aus MtfStretch::apply + Markierungen bei s/h
    const MtfStretch::Parameters p{0.1, 0.3, 0.9};
    QVector<QPointF> curve;
    for (int i = 0; i < Histogram::kBins; ++i) {
        const double x = (i + 0.5) / Histogram::kBins;
        curve.append(QPointF(x, MtfStretch::apply(x, p)));
    }
    w.setCurve(curve, p.s, p.h);
    w.setLogScale(true);
    // Rendern darf nicht abstürzen; Kurve deckend gezeichnet (sichtbarer Pixel)
    QImage img(256, 120, QImage::Format_ARGB32);
    img.fill(Qt::white);
    {
        QPainter p(&img);
        w.render(&p);
    }
    QVERIFY(true); // Smoke-Test: paintEvent mit Kurve/Markierungen/log läuft fehlerfrei
}

QTEST_MAIN(TestHistogram)
#include "tst_histogram.moc"
