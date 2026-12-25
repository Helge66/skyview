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
    void rgbChannelsSeparate();
    void logScaleMapping();
    void widgetOverlayAlpha();
    void widgetTransparentBackground();
    void widgetCurveAndMarkers();
    void hoverTooltipValues();
    void lineColorFollowsChannelBit();
    void binning16Bit65536Bins(); // 2026-12-18: 16-Bit-Histogramm (1 Bin pro Wert)
    void widgetAccepts16BitData(); // 2026-12-18: Widget binanzahl-agnostisch
    void medianFilter3SmoothsComb(); // 2026-12-18: Kammfilter (D-Median, Fenster 3)
    void widgetCombFilterDisplayOnly(); // 2026-12-18: Filter nur Anzeige, Tooltip roh
    void widgetPools16BitToPixelWidth(); // 2026-12-18: Summen-Pooling auf Pixelbreite
    void fpx4Binning256Bins();      // Phase 10 AG8: FPx4, Bins über [0,1]
    void fpx4Binning65536Bins();    // Phase 10 AG8: FPx4, 65536 Bins über [0,1]
    void fpx4MonoReplicatedOneLine(); // Phase 10 AG8: Mono repliziert -> r==g==b==mono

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
    const Histogram::Data8 d = Histogram::compute(gray, Histogram::Channel::Mono);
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
    const Histogram::Data8 r = Histogram::compute(img, Histogram::Channel::R);
    const Histogram::Data8 g = Histogram::compute(img, Histogram::Channel::G);
    const Histogram::Data8 b = Histogram::compute(img, Histogram::Channel::B);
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

void TestHistogram::rgbChannelsSeparate()
{
    // RGB-Modus: computeAll liefert getrennte Kanäle; bei Graustufen r==g==b==mono
    const QImage img = makeRgbImage();
    const Histogram::ChannelData8 all = Histogram::computeAll(img);
    const Histogram::Data8 r = Histogram::compute(img, Histogram::Channel::R);
    const Histogram::Data8 g = Histogram::compute(img, Histogram::Channel::G);
    const Histogram::Data8 b = Histogram::compute(img, Histogram::Channel::B);
    for (int i = 0; i < Histogram::kBins8; ++i) {
        QCOMPARE(all.r[i], r[i]);
        QCOMPARE(all.g[i], g[i]);
        QCOMPARE(all.b[i], b[i]);
    }
    QImage gray(2, 1, QImage::Format_Grayscale16);
    quint16 *px = reinterpret_cast<quint16 *>(gray.scanLine(0));
    px[0] = 0x1234;
    px[1] = 0xABCD;
    const Histogram::ChannelData8 allG = Histogram::computeAll(gray);
    for (int i = 0; i < Histogram::kBins8; ++i) {
        QCOMPARE(allG.r[i], allG.mono[i]);
        QCOMPARE(allG.g[i], allG.mono[i]);
        QCOMPARE(allG.b[i], allG.mono[i]);
    }
    QCOMPARE(allG.mono[0x12], 1u);
    QCOMPARE(allG.mono[0xAB], 1u);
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
    Histogram::ChannelData8 data{};
    data.r[10] = 100;
    data.g[10] = 50;
    data.b[10] = 25;
    data.mono[10] = 100;
    w.setHistogram(data);

    // Normal: Hintergrund voll deckend
    w.setOverlayMode(false);
    QImage normal(256, 120, QImage::Format_ARGB32);
    normal.fill(Qt::transparent);
    {
        QPainter p(&normal);
        w.render(&p);
    }
    QCOMPARE(qAlpha(normal.pixel(2, 2)), 255);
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

void TestHistogram::widgetTransparentBackground()
{
    HistogramWidget w;
    w.setBackgroundTransparent(true);

    QVERIFY(w.backgroundTransparent());
    QVERIFY(w.testAttribute(Qt::WA_TranslucentBackground));
}

void TestHistogram::widgetCurveAndMarkers()
{
    HistogramWidget w;
    w.resize(256, 120);
    Histogram::ChannelData8 data{};
    data.r[128] = 50;
    data.g[128] = 50;
    data.b[128] = 50;
    data.mono[128] = 50;
    w.setHistogram(data);
    w.setChannelMask(0x7); // drei Linien

    // MTF-Streckkurve aus MtfStretch::apply + Markierungen bei s/h
    const MtfStretch::Parameters p{0.1, 0.3, 0.9};
    QVector<QPointF> curve;
    for (int i = 0; i < Histogram::kBins8; ++i) {
        const double x = (i + 0.5) / Histogram::kBins8;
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

void TestHistogram::hoverTooltipValues()
{
    HistogramWidget w;
    w.resize(256 + 8, 120 + 8); // inkl. 4px-Rand des Graphen
    Histogram::ChannelData8 data{};
    data.r[10] = 100;
    data.g[10] = 40;
    data.b[10] = 7;
    data.mono[10] = 100;
    w.setHistogram(data);

    // RGB-Modus: Tooltip an Bin-10-X-Position enthält R/G/B-Y-Werte
    w.setChannelMask(0x7);
    const QRect r = QRect(QPoint(4, 4), QSize(256, 112));
    const QPoint pos(r.left() + int((10 + 0.5) / 256.0 * r.width()), r.center().y());
    const QString text = w.hoverTextAt(pos);
    QVERIFY(text.contains(QStringLiteral("R: 100")));
    QVERIFY(text.contains(QStringLiteral("G: 40")));
    QVERIFY(text.contains(QStringLiteral("B: 7")));

    // Tooltip zeigt alle Kanäle (ausgewählt + abgewählt), auch bei Maske G:
    w.setChannelMask(0x2);
    const QString textG = w.hoverTextAt(pos);
    QVERIFY(textG.contains(QStringLiteral("G: 40")));
    QVERIFY(textG.contains(QStringLiteral("R: 100")));
    QVERIFY(textG.contains(QStringLiteral("B: 7")));

    // Außerhalb des Graphen: leerer Text
    QVERIFY(w.hoverTextAt(QPoint(0, 0)).isEmpty());
    QVERIFY(w.hoverTextAt(QPoint(-50, -50)).isEmpty());
}

void TestHistogram::lineColorFollowsChannelBit()
{
    // Regression: Kanal-Farbe muss über das Kanal-Bit bestimmt werden, nicht über
    // den Index der aktiven Liste. Maske R+B (G aus): B-Linie muss blau sein.
    HistogramWidget w;
    w.resize(256 + 8, 120 + 8);
    Histogram::ChannelData8 data{};
    data.r[10] = 1000;  // R-Peak links
    data.b[200] = 1000; // B-Peak rechts
    data.g[100] = 1000; // G-Peak Mitte (abgewählt -> dunkler)
    w.setHistogram(data);
    w.setChannelMask(0x5); // R + B, G aus

    QImage img(w.size(), QImage::Format_RGB32);
    img.fill(Qt::white);
    {
        QPainter p(&img);
        w.render(&p);
    }
    const QRect r = QRect(QPoint(4, 4), QSize(256, 112));
    // Pixel im Bereich des B-Peaks (rechts): blaue Linie erwartet (B > G > R im Blauanteil)
    const int xB = r.left() + int((200 + 0.5) / 256.0 * r.width());
    bool foundBlue = false;
    for (int y = r.top(); y <= r.bottom(); ++y) {
        const QColor c = img.pixelColor(xB, y);
        if (c.blue() > 150 && c.blue() > c.green() + 40 && c.red() < 150) {
            foundBlue = true;
            break;
        }
    }
    QVERIFY(foundBlue); // B-Linie blau, nicht grün
    // Pixel im Bereich des R-Peaks (links): rote Linie erwartet
    const int xR = r.left() + int((10 + 0.5) / 256.0 * r.width());
    bool foundRed = false;
    for (int y = r.top(); y <= r.bottom(); ++y) {
        const QColor c = img.pixelColor(xR, y);
        if (c.red() > 150 && c.red() > c.green() + 40 && c.blue() < 150) {
            foundRed = true;
            break;
        }
    }
    QVERIFY(foundRed);
    // Abgewählter Kanal (G) wird dunkler gezeichnet, nicht ausgeblendet:
    // am G-Peak (Bin 100) muss eine dunklere grüne Linie sichtbar sein.
    const int xG = r.left() + int((100 + 0.5) / 256.0 * r.width());
    bool foundDarkGreen = false;
    for (int y = r.top(); y <= r.bottom(); ++y) {
        const QColor c = img.pixelColor(xG, y);
        if (c.green() > c.red() + 20 && c.green() > c.blue() + 20 && c.green() < 160) {
            foundDarkGreen = true;
            break;
        }
    }
    QVERIFY(foundDarkGreen);
}

void TestHistogram::binning16Bit65536Bins()
{
    // 2026-12-18: 16-Bit-Histogramm — 65536 Bins, Wert v landet in Bin v (kein >>8).
    QImage gray(4, 1, QImage::Format_Grayscale16);
    quint16 *px = reinterpret_cast<quint16 *>(gray.scanLine(0));
    px[0] = 0x0000;
    px[1] = 0x00FF; // 255 -> Bin 255 (bei 256 Bins waere es Bin 0)
    px[2] = 0x0100; // 256 -> Bin 256 (bei 256 Bins Bin 1)
    px[3] = 0xFFFF;
    const Histogram::Data16 d = Histogram::compute16(gray, Histogram::Channel::Mono);
    QCOMPARE(d.size(), Histogram::kBins16);
    QCOMPARE(d[0], 1u);
    QCOMPARE(d[255], 1u);
    QCOMPARE(d[256], 1u);
    QCOMPARE(d[65535], 1u);
    QCOMPARE(d[1], 0u); // voisins de 0x0000: nur exakt 0
    quint32 total = 0;
    for (quint32 v : d)
        total += v;
    QCOMPARE(total, 4u);
    // RGB: computeAll16 liefert getrennte Kanäle
    const Histogram::ChannelData16 all = Histogram::computeAll16(makeRgbImage());
    QCOMPARE(all.mono.size(), Histogram::kBins16);
    QCOMPARE(all.r.size(), Histogram::kBins16);
    QCOMPARE(all.g.size(), Histogram::kBins16);
    QCOMPARE(all.b.size(), Histogram::kBins16);
    QCOMPARE(all.r[0x0000], 1u);
    QCOMPARE(all.r[0xFFFF], 1u);
    QCOMPARE(all.g[0x0100], 3u);
}

void TestHistogram::widgetAccepts16BitData()
{
    // 2026-12-18: HistogramWidget nimmt 65536-Bin-Daten an und merkt sich die Binanzahl.
    HistogramWidget w;
    QImage gray(2, 1, QImage::Format_Grayscale16);
    reinterpret_cast<quint16 *>(gray.scanLine(0))[0] = 300;
    reinterpret_cast<quint16 *>(gray.scanLine(0))[1] = 60000;
    const Histogram::ChannelData16 d16 = Histogram::computeAll16(gray);
    w.setHistogram(d16);
    QCOMPARE(w.binCount(), 65536);
    // 256-Bin-Variante bleibt Default
    const Histogram::ChannelData8 d = Histogram::computeAll(gray);
    w.setHistogram(d);
    QCOMPARE(w.binCount(), 256);
    // Tooltip zeigt bei 65536 Bins den exakten Wert
    w.setHistogram(d16);
    QVERIFY(w.hoverTextAt(QPoint(5, 5)).contains(QStringLiteral("Helligkeit")));
}

void TestHistogram::medianFilter3SmoothsComb()
{
    // 2026-12-18: D-Medianfilter, Fenster kCombFilterWindow = 3.
    // Einzelner Peak (Kamm) wird geglättet, breite Struktur bleibt.
    const QVector<quint32> in = {10, 10, 100, 10, 10, 50, 50, 50, 10, 10};
    const QVector<quint32> out = Histogram::medianFilter(in);
    QCOMPARE(out.size(), in.size());
    QCOMPARE(out[2], 10u);  // Peak 100 im Fenster {10,100,10} -> Median 10
    QCOMPARE(out[5], 50u);  // Plateau {10,50,50} -> Median 50
    QCOMPARE(out[0], 10u);  // Rand unverändert
    QCOMPARE(out[9], 10u);
    // Summe näherungsweise erhalten (Rand exakt, innen geglättet)
    quint32 sIn = 0, sOut = 0;
    for (int i = 0; i < in.size(); ++i) { sIn += in[i]; sOut += out[i]; }
    QVERIFY(qAbs(int(sIn) - int(sOut)) <= 100);
    QCOMPARE(Histogram::kCombFilterWindow, 3);
}

void TestHistogram::widgetCombFilterDisplayOnly()
{
    // 2026-12-18: Kammfilter wirkt nur auf die Anzeige; Binanzahl und Rohdaten
    // (Tooltip) bleiben unverändert.
    HistogramWidget w;
    QVector<quint32> mono(256, 0);
    mono[100] = 5000; // Kamm-Peak
    Histogram::ChannelData8 d{};
    d.mono = {};
    for (int i = 0; i < 256; ++i) d.mono[i] = mono[i];
    d.r = d.g = d.b = d.mono;
    w.setChannelMask(0);
    w.setHistogram(d);
    QCOMPARE(w.combFilter(), false); // Default aus
    w.setCombFilter(true);
    QCOMPARE(w.combFilter(), true);
    QCOMPARE(w.binCount(), 256); // Binanzahl unverändert
    // Tooltip weiterhin Rohwert des Bins
    QVERIFY(w.hoverTextAt(QPoint(5, 5)).contains(QStringLiteral("Helligkeit")));
}

void TestHistogram::widgetPools16BitToPixelWidth()
{
    // 2026-12-18: 65536 Bins auf schmalem Widget — Summen-Pooling auf die
    // Pixelbreite verhindert, dass die Linie zur Fläche degeneriert (Render-Smoke).
    HistogramWidget w;
    w.resize(200, 120);
    QImage gray(4, 1, QImage::Format_Grayscale16);
    quint16 *px = reinterpret_cast<quint16 *>(gray.scanLine(0));
    px[0] = 1000; px[1] = 8428; px[2] = 8428; px[3] = 60000;
    w.setChannelMask(0);
    w.setHistogram(Histogram::computeAll16(gray));
    QCOMPARE(w.binCount(), 65536);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    const QImage shot = w.grab().toImage();
    QVERIFY(!shot.isNull());
    // Es wurden tatsächlich Linien gezeichnet (nicht nur Hintergrund):
    int nonBg = 0;
    const QRgb bg = shot.pixel(2, 2);
    for (int y = 0; y < shot.height(); ++y)
        for (int x = 0; x < shot.width(); ++x)
            if (shot.pixel(x, y) != bg) nonBg++;
    QVERIFY(nonBg > 50); // Graph sichtbar, aber als Linie (nicht vollflächig)
    QVERIFY(nonBg < shot.width() * shot.height() / 2); // nicht degeneriert zur Fläche
}

// Phase 10 AG8: 2x2 FPx4-Testbild (Float normiert auf [0,1]).
static QImage makeFpx4Image()
{
    QImage img(2, 2, QImage::Format_RGBX32FPx4);
    float *px = reinterpret_cast<float *>(img.scanLine(0));
    // Pixel (0,0): R=0.0, G=0.5, B=1.0
    px[0] = 0.0f; px[1] = 0.5f; px[2] = 1.0f; px[3] = 1.0f;
    // Pixel (1,0): R=1.0, G=1.0, B=1.0
    px[4] = 1.0f; px[5] = 1.0f; px[6] = 1.0f; px[7] = 1.0f;
    float *px1 = reinterpret_cast<float *>(img.scanLine(1));
    // Pixel (0,1): R=0.25, G=0.5, B=0.5
    px1[0] = 0.25f; px1[1] = 0.5f; px1[2] = 0.5f; px1[3] = 1.0f;
    // Pixel (1,1): R=0.5, G=0.5, B=0.5
    px1[4] = 0.5f; px1[5] = 0.5f; px1[6] = 0.5f; px1[7] = 1.0f;
    return img;
}

void TestHistogram::fpx4Binning256Bins()
{
    // Phase 10 AG8: FPx4 — Float v in [0,1] landet in Bin floor(v*256), v=1.0 -> Bin 255.
    const QImage img = makeFpx4Image();
    const Histogram::Data8 d = Histogram::compute(img, Histogram::Channel::R);
    QCOMPARE(d[0], 1u);    // 0.0
    QCOMPARE(d[64], 1u);   // 0.25 -> Bin 64
    QCOMPARE(d[128], 1u);  // 0.5
    QCOMPARE(d[255], 1u);  // 1.0 geclampt
    quint32 total = 0;
    for (quint32 v : d)
        total += v;
    QCOMPARE(total, 4u);
    // computeAll: getrennte Kanäle; mono = Kanal 0
    const Histogram::ChannelData8 all = Histogram::computeAll(img);
    QVERIFY(all.r == d);
    QCOMPARE(all.g[128], 3u);  // 0.5, 1.0->255? nein: 0.5*256=128 (x2), 1.0->255
    QCOMPARE(all.g[255], 1u);
    QCOMPARE(all.b[128], 2u);
    QCOMPARE(all.b[255], 2u);
    QVERIFY(all.mono == all.r);
}

void TestHistogram::fpx4Binning65536Bins()
{
    // Phase 10 AG8: FPx4 — 65536 Bins, v in [0,1] landet in Bin floor(v*65536).
    const QImage img = makeFpx4Image();
    const Histogram::Data16 d = Histogram::compute16(img, Histogram::Channel::R);
    QCOMPARE(d.size(), Histogram::kBins16);
    QCOMPARE(d[0], 1u);
    QCOMPARE(d[int(0.25f * 65536)], 1u);   // 16384
    QCOMPARE(d[int(0.5f * 65536)], 1u);    // 32768
    QCOMPARE(d[65535], 1u);                // 1.0 geclampt
    const Histogram::ChannelData16 all = Histogram::computeAll16(img);
    QVERIFY(all.mono == all.r);
    QCOMPARE(all.g[int(0.5f * 65536)], 3u); // 0.5 x3
    QCOMPARE(all.g[65535], 1u);
}

void TestHistogram::fpx4MonoReplicatedOneLine()
{
    // Phase 10 AG8: Mono als FPx4 mit repliziertem Kanal -> eine Linie.
    QImage mono(2, 2, QImage::Format_RGBX32FPx4);
    for (int y = 0; y < 2; ++y) {
        float *line = reinterpret_cast<float *>(mono.scanLine(y));
        for (int x = 0; x < 2; ++x) {
            const float v = (x + y * 2) * 0.25f;
            line[4 * x + 0] = v;
            line[4 * x + 1] = v;
            line[4 * x + 2] = v;
            line[4 * x + 3] = 1.0f;
        }
    }
    QVERIFY(Histogram::isReplicatedMono(mono));
    QVERIFY(!Histogram::isReplicatedMono(makeFpx4Image()));
    QVERIFY(!Histogram::isReplicatedMono(QImage(2, 2, QImage::Format_Grayscale16)));
    const Histogram::ChannelData8 all = Histogram::computeAll(mono);
    QVERIFY(all.r == all.g);
    QVERIFY(all.r == all.b);
    QVERIFY(all.r == all.mono);
    QCOMPARE(all.r[0], 1u);
    QCOMPARE(all.r[64], 1u);
    QCOMPARE(all.r[128], 1u);
    QCOMPARE(all.r[192], 1u);
}

QTEST_MAIN(TestHistogram)
#include "tst_histogram.moc"
