// Unit-Tests Phase 15 AG2: Debayer-Algorithmen.
// Synthetische Bayer-Bilder (2×2 und größer), alle 9 Algorithmen,
// Kantenfälle (2×2, 1×N, N×1), R/G/B-Konsistenz.
#include <QtTest>

#include "Debayer.h"
#include "SkyviewError.h"

// Synthetisches Bayer-Mono-Bild: konstanter Wert pro Farbe.
// Erzeugt ein Grayscale16-Bild, bei dem jedes Pixel den konstanten Wert hat
// (für Konsistenz-Tests) oder einen Farbverlauf (für Interpolations-Tests).
static QImage makeBayerMono(int w, int h, float value = 0.5f)
{
    QImage img(w, h, QImage::Format_Grayscale16);
    for (int y = 0; y < h; ++y) {
        quint16 *line = reinterpret_cast<quint16 *>(img.scanLine(y));
        for (int x = 0; x < w; ++x)
            line[x] = static_cast<quint16>(value * 65535.0f + 0.5f);
    }
    return img;
}

// Synthetisches Bayer-Mono mit Farbverlauf (für Kanten-/Interpolations-Tests).
static QImage makeBayerGradient(int w, int h)
{
    QImage img(w, h, QImage::Format_Grayscale16);
    for (int y = 0; y < h; ++y) {
        quint16 *line = reinterpret_cast<quint16 *>(img.scanLine(y));
        for (int x = 0; x < w; ++x)
            line[x] = static_cast<quint16>((x + y) / float(w + h) * 65535.0f);
    }
    return img;
}

class TestDebayer : public QObject
{
    Q_OBJECT

private slots:
    void allAlgorithmsProduceRgb();
    void constantImageStaysConstant();
    void edgeCase2x2();
    void edgeCase1xN();
    void edgeCaseNx1();
    void rgbConsistencyAtBayerSites();
    void emptyImageThrows();
    void invalidPatternThrows();
    void fpx4InputProducesFpx4();
    void allPatternsWork();
};

void TestDebayer::allAlgorithmsProduceRgb()
{
    const QImage mono = makeBayerGradient(16, 16);
    for (Debayer::Algorithm algo : Debayer::algorithms()) {
        QImage out = Debayer::apply(mono, algo, BayerPattern::RGGB);
        QVERIFY2(!out.isNull(), qPrintable(Debayer::algorithmName(algo)));
        QCOMPARE(out.format(), QImage::Format_RGBX64);
        QCOMPARE(out.size(), mono.size());
    }
}

void TestDebayer::constantImageStaysConstant()
{
    // Konstantes Mono-Bild: nach Debayer müssen alle Kanäle überall ~gleich sein.
    const QImage mono = makeBayerMono(8, 8, 0.5f);
    for (Debayer::Algorithm algo : Debayer::algorithms()) {
        QImage out = Debayer::apply(mono, algo, BayerPattern::RGGB);
        for (int y = 0; y < out.height(); ++y) {
            const quint16 *line = reinterpret_cast<const quint16 *>(out.constScanLine(y));
            for (int x = 0; x < out.width(); ++x) {
                const quint16 r = line[x*4], g = line[x*4+1], b = line[x*4+2];
                QVERIFY2(qAbs(int(r) - 32768) < 600,
                         qPrintable(QStringLiteral("%1 R(%2,%3)=%4").arg(Debayer::algorithmName(algo)).arg(x).arg(y).arg(r)));
                QVERIFY2(qAbs(int(g) - 32768) < 600,
                         qPrintable(QStringLiteral("%1 G(%2,%3)=%4").arg(Debayer::algorithmName(algo)).arg(x).arg(y).arg(g)));
                QVERIFY2(qAbs(int(b) - 32768) < 600,
                         qPrintable(QStringLiteral("%1 B(%2,%3)=%4").arg(Debayer::algorithmName(algo)).arg(x).arg(y).arg(b)));
            }
        }
    }
}

void TestDebayer::edgeCase2x2()
{
    // Kleinstmögliches Bayer-Bild (2×2) — darf nicht abstürzen, muss RGB liefern.
    const QImage mono = makeBayerGradient(2, 2);
    for (Debayer::Algorithm algo : Debayer::algorithms()) {
        QImage out = Debayer::apply(mono, algo, BayerPattern::RGGB);
        QVERIFY2(!out.isNull(), qPrintable(Debayer::algorithmName(algo)));
        QCOMPARE(out.width(), 2);
        QCOMPARE(out.height(), 2);
    }
}

void TestDebayer::edgeCase1xN()
{
    const QImage mono = makeBayerGradient(1, 8);
    for (Debayer::Algorithm algo : Debayer::algorithms()) {
        QImage out = Debayer::apply(mono, algo, BayerPattern::RGGB);
        QVERIFY(!out.isNull());
        QCOMPARE(out.width(), 1);
        QCOMPARE(out.height(), 8);
    }
}

void TestDebayer::edgeCaseNx1()
{
    const QImage mono = makeBayerGradient(8, 1);
    for (Debayer::Algorithm algo : Debayer::algorithms()) {
        QImage out = Debayer::apply(mono, algo, BayerPattern::RGGB);
        QVERIFY(!out.isNull());
        QCOMPARE(out.width(), 8);
        QCOMPARE(out.height(), 1);
    }
}

void TestDebayer::rgbConsistencyAtBayerSites()
{
    // An jedem Bayer-Site muss der native Kanal exakt dem Mono-Wert entsprechen.
    const QImage mono = makeBayerGradient(10, 10);
    for (Debayer::Algorithm algo : Debayer::algorithms()) {
        QImage out = Debayer::apply(mono, algo, BayerPattern::RGGB);
        for (int y = 0; y < 10; ++y) {
            const quint16 *inLine = reinterpret_cast<const quint16 *>(mono.constScanLine(y));
            const quint16 *outLine = reinterpret_cast<const quint16 *>(out.constScanLine(y));
            for (int x = 0; x < 10; ++x) {
                const int c = (y % 2 == 0) ? ((x % 2 == 0) ? 0 : 1) : ((x % 2 == 0) ? 1 : 2);
                const quint16 native = outLine[x*4 + c];
                // Toleranz: 1 LSB (Rundung)
                QVERIFY2(qAbs(int(native) - int(inLine[x])) <= 1,
                         qPrintable(QStringLiteral("%1 site(%2,%3) color=%4 native=%5 mono=%6")
                                    .arg(Debayer::algorithmName(algo)).arg(x).arg(y).arg(c).arg(native).arg(inLine[x])));
            }
        }
    }
}

void TestDebayer::emptyImageThrows()
{
    QImage null;
    QVERIFY_EXCEPTION_THROWN(Debayer::apply(null, Debayer::Algorithm::RCD, BayerPattern::RGGB), SkyviewError);
}

void TestDebayer::invalidPatternThrows()
{
    const QImage mono = makeBayerMono(4, 4);
    QVERIFY_EXCEPTION_THROWN(Debayer::apply(mono, Debayer::Algorithm::RCD, BayerPattern::None), SkyviewError);
}

void TestDebayer::fpx4InputProducesFpx4()
{
    // HQ-Float-Pfad: FPx4-Eingabe → FPx4-Ausgabe.
    QImage mono(6, 6, QImage::Format_RGBX32FPx4);
    for (int y = 0; y < 6; ++y) {
        float *line = reinterpret_cast<float *>(mono.scanLine(y));
        for (int x = 0; x < 6; ++x) {
            const float v = (x + y) / 10.0f;
            line[x*4+0] = v; line[x*4+1] = v; line[x*4+2] = v; line[x*4+3] = 1.0f;
        }
    }
    for (Debayer::Algorithm algo : Debayer::algorithms()) {
        QImage out = Debayer::apply(mono, algo, BayerPattern::BGGR);
        QCOMPARE(out.format(), QImage::Format_RGBX32FPx4);
        QCOMPARE(out.size(), mono.size());
    }
}

void TestDebayer::allPatternsWork()
{
    const QImage mono = makeBayerGradient(8, 8);
    const QList<BayerPattern> pats = {BayerPattern::RGGB, BayerPattern::BGGR,
                                        BayerPattern::GBRG, BayerPattern::GRBG};
    for (BayerPattern p : pats) {
        QImage out = Debayer::apply(mono, Debayer::Algorithm::RCD, p);
        QVERIFY(!out.isNull());
        QCOMPARE(out.format(), QImage::Format_RGBX64);
    }
}

QTEST_GUILESS_MAIN(TestDebayer)
#include "tst_debayer.moc"
