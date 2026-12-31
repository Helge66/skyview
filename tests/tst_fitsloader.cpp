// Unit-Tests für FitsLoader (AG3) und ImageDocument (Dirty-Flag-Schnittstelle).
#include <QtTest>
#include <QTemporaryDir>

#include "FitsLoader.h"
#include "ImageIO.h"
#include "ImageDocument.h"
#include "SkyviewError.h"

static QString testImagePath()
{
    const QString viaFind = QFINDTESTDATA("../testdata/streched-rgb-32f.fit");
    return !viaFind.isEmpty() ? viaFind : QStringLiteral("testdata/streched-rgb-32f.fit");
}

class TestFitsLoader : public QObject
{
    Q_OBJECT

private slots:
    void validFile();
    void invalidFileThrows();
    void missingFileThrows();
    void floatFitsRoundtripNotBlack(); // gestrecktes float-FITS (BITPIX -32) bleibt hell
    void savedHeaderIsFitsConform(); // Regression 2026-12-18: keine Pflichtkarten-Duplikate, numerische Werte als Zahlen
};

void TestFitsLoader::validFile()
{
    FitsLoader loader;
    const std::unique_ptr<ImageDocument> doc = loader.load(testImagePath());
    QVERIFY(doc != nullptr);
    QCOMPARE(doc->image().width(), 3472);
    QCOMPARE(doc->image().height(), 2325);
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
    // Phase 10 AG11: Source-Pixelformat ueber Metadaten -> float (BITPIX -32)
    QMap<QString, QString> meta;
    meta.insert(QStringLiteral("sourceBitDepth"), QStringLiteral("32"));
    meta.insert(QStringLiteral("sourceDataType"), QStringLiteral("float"));
    ImageDocument doc(img, meta, QStringLiteral("t.fit"));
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

void TestFitsLoader::savedHeaderIsFitsConform()
{
    // Regression 2026-12-18 (Fitswork-Kompatibilität): beim Speichern duerfen
    // Pflichtkarten (SIMPLE/BITPIX/NAXIS*/EXTEND/BSCALE/BZERO) nicht dupliziert
    // und numerische Metadaten nicht als Strings geschrieben werden.
    QImage img(2, 1, QImage::Format_Grayscale16);
    reinterpret_cast<quint16 *>(img.scanLine(0))[0] = 983;
    reinterpret_cast<quint16 *>(img.scanLine(0))[1] = 32768;
    QMap<QString, QString> meta;
    meta.insert(QStringLiteral("EXPTIME"), QStringLiteral("60."));
    meta.insert(QStringLiteral("GAIN"), QStringLiteral("100"));
    meta.insert(QStringLiteral("OBJECT"), QStringLiteral("M 39"));
    meta.insert(QStringLiteral("BITPIX"), QStringLiteral("-32")); // Original-Metadatum -> muss uebersprungen werden
    ImageDocument doc(img, meta, QStringLiteral("t.fit"));
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("out.fit"));
    ImageIO::save(doc, path);

    QFile f(path);
    QVERIFY(f.open(QIODevice::ReadOnly));
    const QByteArray header = f.read(2880);
    f.close();
    const QStringList cards = QString::fromLatin1(header).split(QStringLiteral("\n"));
    QStringList bitpix, exptime, gain;
    for (int i = 0; i + 80 <= header.size(); i += 80) {
        const QString card = QString::fromLatin1(header.mid(i, 80));
        if (card.startsWith(QStringLiteral("BITPIX  ="))) bitpix << card;
        if (card.startsWith(QStringLiteral("EXPTIME ="))) exptime << card;
        if (card.startsWith(QStringLiteral("GAIN    ="))) gain << card;
    }
    QCOMPARE(bitpix.size(), 1); // kein Duplikat
    QVERIFY(bitpix.first().contains(QStringLiteral("-32")));
    QVERIFY(!bitpix.first().contains(QLatin1Char('\''))); // numerisch, nicht String
    QCOMPARE(exptime.size(), 1);
    QVERIFY(exptime.first().contains(QStringLiteral("60")));
    QVERIFY(!exptime.first().contains(QLatin1Char('\''))); // EXPTIME numerisch, nicht '60.'
    QCOMPARE(gain.size(), 1);
    QVERIFY(!gain.first().contains(QLatin1Char('\''))); // GAIN numerisch
}

#include "tst_fitsloader.moc"
