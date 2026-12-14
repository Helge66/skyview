// Unit-Tests für FitsLoader (AG3) und ImageDocument (Dirty-Flag-Schnittstelle).
#include <QtTest>
#include <QTemporaryDir>

#include "FitsLoader.h"
#include "ImageIO.h"
#include "ImageDocument.h"
#include "SkyviewError.h"

static QString testImagePath()
{
    const QString viaFind = QFINDTESTDATA("../testdata/test-linear-rgb.fit");
    return !viaFind.isEmpty() ? viaFind : QStringLiteral("testdata/test-linear-rgb.fit");
}

class TestFitsLoader : public QObject
{
    Q_OBJECT

private slots:
    void validFile();
    void invalidFileThrows();
    void missingFileThrows();
    void floatFitsRoundtripNotBlack(); // gestrecktes float-FITS (BITPIX -32) bleibt hell
};

void TestFitsLoader::validFile()
{
    FitsLoader loader;
    const std::unique_ptr<ImageDocument> doc = loader.load(testImagePath());
    QVERIFY(doc != nullptr);
    QCOMPARE(doc->image().width(), 5863);
    QCOMPARE(doc->image().height(), 3926);
    QCOMPARE(doc->image().format(), QImage::Format_RGBX64); // 16-Bit-Pipeline
    QVERIFY(!doc->metadata().isEmpty());
    QVERIFY(doc->metadata().value(QStringLiteral("OBJECT")).contains(QStringLiteral("M 39")));
    QCOMPARE(doc->metadata().value(QStringLiteral("ROWORDER")), QStringLiteral("TOP-DOWN"));
    QCOMPARE(doc->sourcePath(), testImagePath());

    // Dirty-Flag-Schnittstelle: initial false, setzbar (Aktivierung erst Phase 4)
    QVERIFY(!doc->isDirty());
    doc->setDirty(true);
    QVERIFY(doc->isDirty());
}

void TestFitsLoader::invalidFileThrows()
{
    // Textdatei mit .fit-Endung — muss SkyviewError mit Funktionsangabe werfen.
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("bad.fit"));
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write("kein FITS\n");
    f.close();

    FitsLoader loader;
    try {
        loader.load(path);
        QFAIL("ungültige Datei warf keine SkyviewError");
    } catch (const SkyviewError &e) {
        QCOMPARE(e.function(), QStringLiteral("FitsLoader::load"));
        QVERIFY(!e.message().isEmpty());
    }
}

void TestFitsLoader::missingFileThrows()
{
    FitsLoader loader;
    try {
        loader.load(QStringLiteral("/nonexistent/bild.fit"));
        QFAIL("fehlende Datei warf keine SkyviewError");
    } catch (const SkyviewError &e) {
        QCOMPARE(e.function(), QStringLiteral("FitsLoader::load"));
        QVERIFY(e.message().contains(QStringLiteral("existiert nicht")));
    }
}

QTEST_GUILESS_MAIN(TestFitsLoader)
void TestFitsLoader::floatFitsRoundtripNotBlack()
{
    // Regression 16-Bit-Pipeline: float-FITS (BITPIX -32, Werte in [0,1]) darf
    // nicht auf 0/1 gecrusht werden (gestrecktes Bild schwarz).
    QImage img(2, 1, QImage::Format_Grayscale16);
    reinterpret_cast<quint16 *>(img.scanLine(0))[0] = 983;   // ~0.015
    reinterpret_cast<quint16 *>(img.scanLine(0))[1] = 32768; // ~0.5
    ImageDocument doc(img, {}, QStringLiteral("t.fit"));
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("stretched.fit"));
    ImageIO::save(doc, path); // schreibt float (BITPIX -32)
    FitsLoader loader;
    auto back = loader.load(path);
    QCOMPARE(back->image().format(), QImage::Format_Grayscale16);
    const quint16 *line = reinterpret_cast<const quint16 *>(back->image().constScanLine(0));
    QVERIFY(line[0] > 500);  // 0.015 -> ~983, nicht 0
    QVERIFY(line[1] > 30000); // 0.5 -> ~32768, nicht 0
}

#include "tst_fitsloader.moc"
