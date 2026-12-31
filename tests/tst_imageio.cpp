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
    void fpx4RoundtripFitFloatLossless();   // Phase 10 AG11: FPx4 -> FITS Float verlustfrei
    void saveUsesSourcePixelFormat();      // Phase 10 AG11: Speichern = Einlese-Pixelformat
    void tiffFloat32Roundtrip();            // Phase 10 AG11: TIFF Float32 verlustfrei
    void supportedPixelFormatsPerFormat();   // Phase 10 AG11: Auswahl je Dateiformat
    void jpgSavedAtMaxQuality();
};

void TestImageIO::detectFormat_data()
{
    QTest::addColumn<QString>("file");
    QTest::addColumn<QString>("format");
    QTest::newRow("fit") << testData(QStringLiteral("streched-rgb-32f.fit")) << QStringLiteral("fit");
    QTest::newRow("xisf") << testData(QStringLiteral("streched-rgb.xisf")) << QStringLiteral("xisf");
    QTest::newRow("heif") << testData(QStringLiteral("streched-rgb-8i.heif")) << QStringLiteral("heif");
    QTest::newRow("tiff") << testData(QStringLiteral("streched-rgb-32f.tiff")) << QStringLiteral("tiff");
    QTest::newRow("jpg") << testData(QStringLiteral("streched-rgb-8i.jpg")) << QStringLiteral("jpg");
    QTest::newRow("png") << testData(QStringLiteral("streched-rgb-8i.png")) << QStringLiteral("png");
    QTest::newRow("bmp") << testData(QStringLiteral("streched-rgb-8i.bmp")) << QStringLiteral("bmp");
    QTest::newRow("arw") << testData(QStringLiteral("streched-rgb-16i.ARW")) << QStringLiteral("arw");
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
    auto doc = ImageIO::load(testData(QStringLiteral("streched-rgb-8i.bmp")));
    QVERIFY(doc != nullptr);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString target = dir.filePath(QStringLiteral("roundtrip.") + targetExt);
    try {
        ImageIO::save(*doc, target);
    } catch (const SkyviewError &e) {
        // Plattform ohne HEVC-Encoder (z. B. vcpkg libheif ohne x265-Feature):
        // HEIF-Roundtrip überspringen statt mit unhandled exception zu fehlschlagen.
        if (targetExt == QLatin1String("heif"))
            QSKIP(qPrintable(QStringLiteral("HEIF-Roundtrip übersprungen: %1").arg(e.message())));
        throw;
    }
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
    auto doc = ImageIO::load(testData(QStringLiteral("streched-rgb-8i.bmp")));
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

void TestImageIO::fpx4RoundtripFitFloatLossless()
{
    // Phase 10 AG11: FPx4-Dokument als FITS speichern -> Float verlustfrei (kein /65535),
    // Roundtrip liefert die gleichen Float-Werte.
    QImage img(3, 2, QImage::Format_RGBX32FPx4);
    float *px = reinterpret_cast<float *>(img.scanLine(0));
    const float vals[12] = {0.0f, 0.25f, 0.5f, 1.0f, 0.1f, 0.9f, 0.33f, 0.66f, 0.123f, 0.456f, 0.789f, 1.0f};
    for (int i = 0; i < 12; ++i)
        px[i] = vals[i];
    float *px1 = reinterpret_cast<float *>(img.scanLine(1));
    for (int i = 0; i < 12; ++i)
        px1[i] = vals[i] * 0.5f;
    QMap<QString, QString> meta;
    meta.insert(QStringLiteral("sourceBitDepth"), QStringLiteral("32"));
    meta.insert(QStringLiteral("sourceDataType"), QStringLiteral("float"));
    meta.insert(QStringLiteral("ROWORDER"), QStringLiteral("TOP-DOWN")); // keine vertikale Spiegelung
    ImageDocument doc(img, meta, QStringLiteral("hq.fit"), QStringLiteral("fit"));

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString target = dir.filePath(QStringLiteral("hq-out.fit"));
    ImageIO::save(doc, target, PixelFormat::Source); // Source = 32 Bit Float
    QVERIFY(QFileInfo::exists(target));

    auto re = ImageIO::load(target, /*hqMode=*/true);
    QVERIFY(re != nullptr);
    QCOMPARE(re->image().format(), QImage::Format_RGBX32FPx4);
    const float *r0 = reinterpret_cast<const float *>(re->image().constScanLine(0));
    for (int i = 0; i < 12; ++i) {
        if (i % 4 == 3)
            continue; // X/Alpha wird nicht gespeichert (Reload setzt 1.0)
        QVERIFY(qAbs(double(r0[i]) - double(vals[i])) < 1e-6);
    }
}

void TestImageIO::saveUsesSourcePixelFormat()
{
    // Phase 10 AG11: „Speichern" ins Quellformat schreibt das Einlese-Pixelformat.
    // 16-Bit-TIFF-Quelle -> Speichern als .tiff mit Source = 16 Bit (nicht Float32).
    auto doc = ImageIO::load(testData(QStringLiteral("linear-rgb-16i.tiff")));
    QVERIFY(doc != nullptr);
    QCOMPARE(ImageIO::sourcePixelFormat(*doc), PixelFormat::Int16);
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString target = dir.filePath(QStringLiteral("out.tiff"));
    ImageIO::save(*doc, target, PixelFormat::Source);
    auto re = ImageIO::load(target);
    QVERIFY(re != nullptr);
    QCOMPARE(re->image().format(), QImage::Format_RGBX64);
    QCOMPARE(ImageIO::sourcePixelFormat(*re), PixelFormat::Int16);
    // Pixelwerte identisch (16-Bit-Roundtrip verlustfrei)
    QCOMPARE(re->image().size(), doc->image().size());
    QVERIFY(memcmp(re->image().constScanLine(0), doc->image().constScanLine(0),
                   doc->image().bytesPerLine()) == 0);
}

void TestImageIO::tiffFloat32Roundtrip()
{
    // Phase 10 AG11: FPx4 als TIFF Float32 speichern -> verlustfrei.
    QImage img(2, 2, QImage::Format_RGBX32FPx4); // Zeile = 2 px * 4 floats = 8 floats
    float *px = reinterpret_cast<float *>(img.scanLine(0));
    const float vals[8] = {0.0f, 0.25f, 0.5f, 1.0f, 0.75f, 0.125f, 0.625f, 1.0f};
    for (int i = 0; i < 8; ++i)
        px[i] = vals[i];
    float *px1 = reinterpret_cast<float *>(img.scanLine(1));
    const float vals1[8] = {0.333f, 0.667f, 0.111f, 1.0f, 0.999f, 0.001f, 0.5f, 0.5f};
    for (int i = 0; i < 8; ++i)
        px1[i] = vals1[i];
    ImageDocument doc(img, {}, QStringLiteral("f.tiff"), QStringLiteral("tiff"));
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString target = dir.filePath(QStringLiteral("f32.tiff"));
    ImageIO::save(doc, target, PixelFormat::Float32);
    auto re = ImageIO::load(target, /*hqMode=*/true); // Float32-TIFF mit HQ an -> FPx4
    QVERIFY(re != nullptr);
    QCOMPARE(re->image().format(), QImage::Format_RGBX32FPx4);
    const float *r0 = reinterpret_cast<const float *>(re->image().constScanLine(0));
    for (int i = 0; i < 8; ++i)
        QVERIFY(qAbs(double(r0[i]) - double(vals[i])) < 1e-6);
}

void TestImageIO::supportedPixelFormatsPerFormat()
{
    // Phase 10 AG11: Formate mit Wahl liefern >1 Pixelformat, 8-Bit-Formate genau 1 (inaktiv).
    QVERIFY(ImageIO::supportedPixelFormats(QStringLiteral("fit")).size() > 1);
    QVERIFY(ImageIO::supportedPixelFormats(QStringLiteral("tiff")).size() > 1);
    QVERIFY(ImageIO::supportedPixelFormats(QStringLiteral("xisf")).size() > 1);
    QCOMPARE(ImageIO::supportedPixelFormats(QStringLiteral("png")).size(), 2);
    QCOMPARE(ImageIO::supportedPixelFormats(QStringLiteral("jpg")).size(), 1);
    QCOMPARE(ImageIO::supportedPixelFormats(QStringLiteral("bmp")).size(), 1);
    QCOMPARE(ImageIO::supportedPixelFormats(QStringLiteral("heif")).size(), 1);
    QCOMPARE(ImageIO::supportedPixelFormats(QStringLiteral("arw")).size(), 1);
    QCOMPARE(ImageIO::pixelFormatName(PixelFormat::Int16), QStringLiteral("16 Bit Int"));
    QCOMPARE(ImageIO::pixelFormatName(PixelFormat::Float32), QStringLiteral("32 Bit Float"));
}

QTEST_GUILESS_MAIN(TestImageIO)
#include "tst_imageio.moc"
