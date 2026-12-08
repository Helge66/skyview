// Unit-Tests für FitsLoader (AG3) und ImageDocument (Dirty-Flag-Schnittstelle).
#include <QtTest>

#include "FitsLoader.h"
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
};

void TestFitsLoader::validFile()
{
    FitsLoader loader;
    const std::unique_ptr<ImageDocument> doc = loader.load(testImagePath());
    QVERIFY(doc != nullptr);
    QCOMPARE(doc->image().width(), 5863);
    QCOMPARE(doc->image().height(), 3926);
    QCOMPARE(doc->image().format(), QImage::Format_RGB888);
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
#include "tst_fitsloader.moc"
