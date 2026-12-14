// Unit-Tests Phase 2 (AG2/AG3/AG7): Formaterkennung, Laden aller Formate,
// Speicher-Roundtrips, Dirty-Flag-Logik.
#include <QtTest>
#include <QImageWriter>
#include <QTemporaryDir>

#include "ImageIO.h"
#include "ImageDocument.h"
#include "MainWindow.h"
#include "SkyviewError.h"

static QString testData(const QString &name)
{
    const QString viaFind = QFINDTESTDATA(QStringLiteral("../testdata/") + name);
    return !viaFind.isEmpty() ? viaFind : QStringLiteral("testdata/") + name;
}

class TestImageIO : public QObject
{
    Q_OBJECT

private slots:
    void detectFormat_data();
    void detectFormat();
    void loadAllFormats_data();
    void loadAllFormats();
    void roundtrip_data();
    void roundtrip();
    void unsupportedFormatThrows();
    void dirtyFlagLogic();
    void jpgSavedAtMaxQuality();
};

void TestImageIO::detectFormat_data()
{
    QTest::addColumn<QString>("file");
    QTest::addColumn<QString>("format");
    QTest::newRow("fit") << testData(QStringLiteral("test-linear-rgb.fit")) << QStringLiteral("fit");
    QTest::newRow("xisf") << testData(QStringLiteral("test-linear-rgb.xisf")) << QStringLiteral("xisf");
    QTest::newRow("heif") << testData(QStringLiteral("test-linear-rgb.heif")) << QStringLiteral("heif");
    QTest::newRow("tiff") << testData(QStringLiteral("test-linear-rgb.tiff")) << QStringLiteral("tiff");
    QTest::newRow("jpg") << testData(QStringLiteral("test-linear-rgb.jpg")) << QStringLiteral("jpg");
    QTest::newRow("png") << testData(QStringLiteral("test-linear-rgb.png")) << QStringLiteral("png");
    QTest::newRow("bmp") << testData(QStringLiteral("test-linear-rgb.bmp")) << QStringLiteral("bmp");
    QTest::newRow("arw") << testData(QStringLiteral("test-linear-rgb.ARW")) << QStringLiteral("arw");
}

void TestImageIO::detectFormat()
{
    QFETCH(QString, file);
    QFETCH(QString, format);
    QCOMPARE(ImageIO::detectFormat(file), format);
}

void TestImageIO::loadAllFormats_data()
{
    detectFormat_data();
}

void TestImageIO::loadAllFormats()
{
    QFETCH(QString, file);
    QFETCH(QString, format);
    auto doc = ImageIO::load(file);
    QVERIFY(doc != nullptr);
    QVERIFY(!doc->image().isNull());
    QVERIFY(doc->image().width() > 1000); // reales Testbild
    QCOMPARE(doc->format(), format);
    // 16-Bit-Pipeline: alle Formate landen in 16 Bit pro Kanal (8-Bit-Quellen ×257 hochskaliert).
    QVERIFY(doc->image().format() == QImage::Format_RGBX64
            || doc->image().format() == QImage::Format_Grayscale16);
}

void TestImageIO::roundtrip_data()
{
    QTest::addColumn<QString>("targetExt");
    QTest::newRow("png") << QStringLiteral("png");
    QTest::newRow("jpg") << QStringLiteral("jpg");
    QTest::newRow("bmp") << QStringLiteral("bmp");
    QTest::newRow("tiff") << QStringLiteral("tiff");
    QTest::newRow("fit") << QStringLiteral("fit");
    QTest::newRow("xisf") << QStringLiteral("xisf");
    QTest::newRow("heif") << QStringLiteral("heif");
}

void TestImageIO::roundtrip()
{
    QFETCH(QString, targetExt);
    // Quelle: BMP (klein genug für schnelle Roundtrips, Qt-lesbar)
    auto doc = ImageIO::load(testData(QStringLiteral("test-linear-rgb.bmp")));
    QVERIFY(doc != nullptr);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString target = dir.filePath(QStringLiteral("roundtrip.") + targetExt);
    ImageIO::save(*doc, target);
    QVERIFY(QFileInfo::exists(target));

    auto reloaded = ImageIO::load(target);
    QVERIFY(reloaded != nullptr);
    QCOMPARE(reloaded->image().width(), doc->image().width());
    QCOMPARE(reloaded->image().height(), doc->image().height());
    QCOMPARE(reloaded->format(), targetExt == QLatin1String("fit") ? QStringLiteral("fit") : targetExt);

    // Verlustfreie Formate: Bildinhalt muss exakt identisch sein (fängt X/Y-Verschiebungen
    // auf — z. B. den XISF-Attachment-Offset-Bug). FIT bleibt außen vor: Der FITS-Loader
    // skaliert min-max auf 8 Bit (lineare Roh-Anzeige), dadurch ist der FIT-Roundtrip
    // per Definition gestreckt, nicht inhaltsgleich.
    static const QSet<QString> lossless = {QStringLiteral("png"), QStringLiteral("bmp"),
                                           QStringLiteral("tiff"), QStringLiteral("xisf")};
    if (lossless.contains(targetExt)) {
        // TIFF/XISF schreiben 16 Bit verlustfrei — Vergleich auf 16-Bit-Ebene (RGBX64),
        // damit ein 8-Bit-Crush auffällt; PNG/BMP sind 8-Bit-Formate (Vergleich RGB888).
        const bool compare16 = targetExt == QLatin1String("tiff") || targetExt == QLatin1String("xisf");
        const QImage a = doc->image().convertToFormat(compare16 ? QImage::Format_RGBX64
                                                                : QImage::Format_RGB888);
        const QImage b = reloaded->image().convertToFormat(a.format());
        QCOMPARE(a.size(), b.size());
        for (int y = 0; y < a.height(); y += 97)
            for (int x = 0; x < a.width(); x += 89)
                QCOMPARE(b.pixel(x, y), a.pixel(x, y));
    }
}

void TestImageIO::jpgSavedAtMaxQuality()
{
    // mission.md Kernprinzip 5 (Verlustfreiheit): JPG-Speichern nutzt Qualität
    // 100 statt Qt-Default (75) — Datei muss größer sein als beim Default.
    auto doc = ImageIO::load(testData(QStringLiteral("test-linear-rgb.bmp")));
    QVERIFY(doc != nullptr);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString ours = dir.filePath(QStringLiteral("q100.jpg"));
    const QString def = dir.filePath(QStringLiteral("default.jpg"));
    ImageIO::save(*doc, ours);
    QImageWriter w(def, "jpg"); // Default-Qualität 75
    QVERIFY(w.write(doc->image()));
    QVERIFY(QFileInfo(ours).size() > QFileInfo(def).size());
}

void TestImageIO::unsupportedFormatThrows()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("datei.xyz"));
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write("kein Bild\n");
    f.close();
    QVERIFY_EXCEPTION_THROWN(ImageIO::load(path), SkyviewError);
}

void TestImageIO::dirtyFlagLogic()
{
    // AG5: Rückfrage-Logik — Dirty-Flag entscheidet.
    QVERIFY(!MainWindow::hasUnsavedChanges(nullptr));
    ImageDocument doc(QImage(4, 4, QImage::Format_RGB888), {}, QStringLiteral("/tmp/x.bmp"));
    QVERIFY(!MainWindow::hasUnsavedChanges(&doc));
    doc.setDirty(true);
    QVERIFY(MainWindow::hasUnsavedChanges(&doc));

    // AG6: Filter enthält alle Formate und (*) als Umschaltoption.
    const QString filter = MainWindow::openFileFilter();
    for (const char *ext : {"*.fit", "*.xisf", "*.heif", "*.tiff", "*.jpg", "*.png", "*.bmp", "*.arw"})
        QVERIFY2(filter.contains(QLatin1String(ext)), ext);
    QVERIFY(filter.contains(QStringLiteral(";;")));
    QVERIFY(filter.contains(QStringLiteral("Alle Dateien (*)")));
}

QTEST_GUILESS_MAIN(TestImageIO)
#include "tst_imageio.moc"
