// Unit-Tests Phase 15 AG1: Debayer-Erkennung beim Einlesen
// (Dateityp + Metadaten → debayerInfo im ImageDocument).
#include <QtTest>
#include <QTemporaryDir>

#include "ImageIO.h"
#include "ImageDocument.h"
#include "SkyviewError.h"

static QString testData(const QString &name)
{
    const QString viaFind = QFINDTESTDATA(QStringLiteral("../testdata/") + name);
    return !viaFind.isEmpty() ? viaFind : QStringLiteral("testdata/") + name;
}

class TestDebayerInfo : public QObject
{
    Q_OBJECT

private slots:
    void fitsBayerDetected();        // non-debayered FITS mit BAYERPAT=RGGB
    void fitsRgbNotDebayerable();   // RGB FITS ohne Bayer-Keywords
    void defaultFormatsNotDebayerable(); // JPG/PNG/BMP/HEIF/TIFF-RGB = nicht debayer-fähig
    void arwRgbContentNotDebayerable(); // streched-rgb-16i.ARW: RGB-Inhalt im ARW-Container (colors==3)
    void debayerInfoDefault();       // ImageDocument: Default-Werte
};

void TestDebayerInfo::fitsBayerDetected()
{
    // Reales non-debayered FITS: linear-ndb-16i.fits hat BAYERPAT='RGGB', NAXIS=2 (Mono).
    auto doc = ImageIO::load(testData(QStringLiteral("linear-ndb-16i.fits")));
    QVERIFY(doc != nullptr);
    QCOMPARE(doc->format(), QStringLiteral("fit"));
    const DebayerInfo &info = doc->debayerInfo();
    QVERIFY2(info.possible, "linear-ndb-16i.fits muss als debayer-fähig erkannt werden");
    QCOMPARE(info.pattern, BayerPattern::RGGB);
}

void TestDebayerInfo::fitsRgbNotDebayerable()
{
    // RGB FITS (linear-rgb-32f.fit, Phase 15 AG6 Testbild): kein BAYERPAT → nicht debayer-fähig.
    auto doc = ImageIO::load(testData(QStringLiteral("linear-rgb-32f.fit")));
    QVERIFY(doc != nullptr);
    QVERIFY(!doc->debayerInfo().possible);
    QCOMPARE(doc->debayerInfo().pattern, BayerPattern::None);
}

void TestDebayerInfo::defaultFormatsNotDebayerable()
{
    // JPG/TIFF (RGB, ohne CFA): Default = bereits debayered (RGB).
    // PNG/BMP existieren nicht als Testdaten — werden über QtImageLoader
    // ohnehin als RGB erkannt (Default false, siehe detectDebayerInfo).
    for (const char *name : {"linear-rgb-8i.jpg", "linear-rgb-16i.tiff"}) {
        auto doc = ImageIO::load(testData(QString::fromLatin1(name)));
        QVERIFY2(doc != nullptr, name);
        QVERIFY2(!doc->debayerInfo().possible, name);
        QCOMPARE(doc->debayerInfo().pattern, BayerPattern::None);
    }
}

void TestDebayerInfo::arwRgbContentNotDebayerable()
{
    // 2026-12-29: streched-rgb-16i.ARW enthält bereits RGB-Daten im ARW-Container
    // (libraw colors==3, color3_image) — darf NICHT als debayer-fähig erkannt werden,
    // sonst Doppel-Debayering (ArwLoader dekodiert per dcraw_process ohnehin zu RGB).
    // Echtes Bayer-Roh (colors==1 + filters!=0) bleibt debayer-fähig.
    auto doc = ImageIO::load(testData(QStringLiteral("streched-rgb-16i.ARW")));
    QVERIFY(doc != nullptr);
    QCOMPARE(doc->format(), QStringLiteral("arw"));
    QVERIFY2(!doc->debayerInfo().possible,
             "streched-rgb-16i.ARW (RGB-Inhalt) darf nicht debayer-fähig sein");
    QCOMPARE(doc->debayerInfo().pattern, BayerPattern::None);
}

void TestDebayerInfo::debayerInfoDefault()
{
    // ImageDocument ohne gesetzte DebayerInfo: Default = nicht möglich, Pattern None.
    ImageDocument doc(QImage(2, 2, QImage::Format_Grayscale16), {}, QStringLiteral("/tmp/x.fit"));
    QVERIFY(!doc.debayerInfo().possible);
    QCOMPARE(doc.debayerInfo().pattern, BayerPattern::None);

    // Setter/Getter prüfen.
    DebayerInfo info;
    info.possible = true;
    info.pattern = BayerPattern::BGGR;
    doc.setDebayerInfo(info);
    QVERIFY(doc.debayerInfo().possible);
    QCOMPARE(doc.debayerInfo().pattern, BayerPattern::BGGR);
}

QTEST_GUILESS_MAIN(TestDebayerInfo)
#include "tst_debayerinfo.moc"
