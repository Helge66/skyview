// Unit-Tests Phase 10 AG1–AG5: HQ Mode — ≤16-Bit-Quellen unverändert (16-Bit-Pipeline),
// >16-Bit-Quellen bei HQ an verlustfrei als Format_RGBX32FPx4, HQ-Einstellung
// (Menü/Persistierung) und Toolbar-Status-Badge.
#include <QtTest>
#include <QCheckBox>
#include <QLabel>
#include <QSettings>
#include <QTemporaryDir>

#include "ImageIO.h"
#include "ImageDocument.h"
#include "ImageView.h"
#include "MainWindow.h"

static QString testData(const QString &name)
{
    const QString viaFind = QFINDTESTDATA(QStringLiteral("../testdata/") + name);
    return !viaFind.isEmpty() ? viaFind : QStringLiteral("testdata/") + name;
}

// Erzeugt eine Float-FITS (>16 Bit, BITPIX -32), indem ein 16-Bit-Bild über den
// FitsWriter gespeichert wird (schreibt float mit v/65535).
static QString makeFloatFits(QTemporaryDir &dir, bool mono)
{
    const QString path = dir.filePath(mono ? QStringLiteral("float-mono.fit")
                                           : QStringLiteral("float-rgb.fit"));
    QImage img(4, 3, mono ? QImage::Format_Grayscale16 : QImage::Format_RGBX64);
    for (int y = 0; y < img.height(); ++y) {
        if (mono) {
            quint16 *line = reinterpret_cast<quint16 *>(img.scanLine(y));
            for (int x = 0; x < img.width(); ++x)
                line[x] = static_cast<quint16>((x + y * img.width()) * 1000);
        } else {
            quint16 *line = reinterpret_cast<quint16 *>(img.scanLine(y));
            for (int x = 0; x < img.width(); ++x) {
                line[4 * x + 0] = 65535;
                line[4 * x + 1] = static_cast<quint16>(x * 20000);
                line[4 * x + 2] = static_cast<quint16>(y * 30000);
                line[4 * x + 3] = 65535;
            }
        }
    }
    // Phase 10 AG11: Source-Pixelformat float (BITPIX -32) ueber Metadaten
    QMap<QString, QString> meta;
    meta.insert(QStringLiteral("sourceBitDepth"), QStringLiteral("32"));
    meta.insert(QStringLiteral("sourceDataType"), QStringLiteral("float"));
    ImageDocument doc(img, meta, path);
    ImageIO::save(doc, path);
    return path;
}

class TestHqMode : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void load16BitHqOnEqualsHqOff();        // AG1/AG3: ≤16 Bit mit HQ an = identisch
    void loadFloatFitsHqOffStays16Bit();    // AG2/AG4: >16 Bit mit HQ aus = 16 Bit
    void loadFloatFitsHqOnIsFloat();        // AG5: >16 Bit mit HQ an = FPx4 (RGB + Mono repliziert)
    void displayPathHandlesFpx4();          // AG5: Anzeige mappt FPx4 auf 8 Bit
    void hqModeSettingAndMenu();            // AG1: Default aus, persistiert, Checkbox im Menü
    void toolbarBadgeReflectsLoadedImage(); // AG5: Badge zeigt HQ-Status der Datei
    void toolbarImageFormatLabelShowsResolutionAndPixelFormat(); // AG5: Bildformat-Anzeige
    void toolbarBadgeWithAutostretchStillShowsLoadedFileHq(); // AG5: Autostretch darf HQ-Anzeige nicht verfälschen
};

void TestHqMode::initTestCase()
{
    QApplication::setOrganizationName(QStringLiteral("skyview-test"));
    QApplication::setApplicationName(QStringLiteral("skyview-hqmode-test"));
    QSettings().clear();
}

void TestHqMode::init()
{
    QSettings settings;
    settings.remove(QStringLiteral("hqmode/enabled"));
    settings.remove(QStringLiteral("autostretch/enabled"));
}

void TestHqMode::load16BitHqOnEqualsHqOff()
{
    // AG1/AG3: ≤16-Bit-Quelle (8-Bit-PNG) lädt mit HQ an und aus identisch (16-Bit-Pipeline).
    const QString png = testData(QStringLiteral("streched-rgb-8i.png"));
    auto off = ImageIO::load(png, false);
    auto on = ImageIO::load(png, true);
    QCOMPARE(off->image().format(), QImage::Format_RGBX64);
    QCOMPARE(on->image().format(), QImage::Format_RGBX64);
    QCOMPARE(on->image(), off->image()); // gleiche Pixel
}

void TestHqMode::loadFloatFitsHqOffStays16Bit()
{
    // AG2/AG4: >16-Bit-Quelle (Float-FITS) mit HQ aus -> wie bisher 16 Bit.
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString fit = makeFloatFits(dir, false);
    auto doc = ImageIO::load(fit, false);
    QCOMPARE(doc->image().format(), QImage::Format_RGBX64);
    QCOMPARE(doc->image().size(), QSize(4, 3));
}

void TestHqMode::loadFloatFitsHqOnIsFloat()
{
    // AG5: >16-Bit-Quelle mit HQ an -> Format_RGBX32FPx4, Werte normiert auf [0,1].
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString fit = makeFloatFits(dir, false);
    auto doc = ImageIO::load(fit, true);
    QCOMPARE(doc->image().format(), QImage::Format_RGBX32FPx4);
    QCOMPARE(doc->image().size(), QSize(4, 3));
    // R-Kanal war 65535 -> 1.0f
    bool foundOne = false;
    for (int y = 0; y < doc->image().height(); ++y) {
        const float *px = reinterpret_cast<const float *>(doc->image().constScanLine(y));
        for (int x = 0; x < doc->image().width(); ++x)
            if (qAbs(px[4 * x + 0] - 1.0f) < 1e-6)
                foundOne = true;
    }
    QVERIFY(foundOne);

    // Mono >16 Bit: als RGBX32FPx4 mit repliziertem Kanal (User-Entscheid 2026-12-23).
    const QString monoFit = makeFloatFits(dir, true);
    auto mono = ImageIO::load(monoFit, true);
    QCOMPARE(mono->image().format(), QImage::Format_RGBX32FPx4);
    const float *mp = reinterpret_cast<const float *>(mono->image().constScanLine(0));
    for (int x = 0; x < mono->image().width(); ++x) {
        QCOMPARE(mp[4 * x + 0], mp[4 * x + 1]);
        QCOMPARE(mp[4 * x + 1], mp[4 * x + 2]);
    }
}

void TestHqMode::displayPathHandlesFpx4()
{
    // AG5 Anzeige: extractChannel mappt FPx4 ([0,1]) auf 8 Bit; Kanäle extrahierbar.
    QImage fp(2, 1, QImage::Format_RGBX32FPx4);
    float *px = reinterpret_cast<float *>(fp.scanLine(0));
    px[0] = 1.0f; px[1] = 0.5f; px[2] = 0.0f; px[3] = 1.0f;   // Pixel 0
    px[4] = 0.25f; px[5] = 0.75f; px[6] = 2.0f; px[7] = 1.0f; // Pixel 1 (b > 1 wird geclampt)
    const QImage rgb = ImageView::extractChannel(fp, ImageView::Channel::RGB);
    QCOMPARE(rgb.format(), QImage::Format_RGB888);
    QCOMPARE(int(rgb.constScanLine(0)[0]), 255);  // r = 1.0
    QCOMPARE(int(rgb.constScanLine(0)[1]), 128);  // g = 0.5 -> 0.5*255+0.5 = 128
    QCOMPARE(int(rgb.constScanLine(0)[2]), 0);    // b = 0.0
    QCOMPARE(int(rgb.constScanLine(0)[3 + 2]), 255); // Pixel 1: b = 2.0 geclampt -> 255
    const QImage rCh = ImageView::extractChannel(fp, ImageView::Channel::R);
    QCOMPARE(rCh.format(), QImage::Format_Grayscale16);
    // 16-Bit-Pfad unverändert: RGBX64 bleibt RGBX64.
    QImage img16(2, 1, QImage::Format_RGBX64);
    QCOMPARE(ImageView::extractChannel(img16, ImageView::Channel::RGB).format(), QImage::Format_RGBX64);
}

void TestHqMode::hqModeSettingAndMenu()
{
    // AG1: Default aus, Menü-Checkbox vorhanden, Persistierung via QSettings.
    QSettings().remove(QStringLiteral("hqmode/enabled"));
    MainWindow w;
    QVERIFY(!w.hqMode());
    auto *cb = w.findChild<QCheckBox *>(QStringLiteral("hqModeCheck"));
    QVERIFY(cb != nullptr);
    QVERIFY(!cb->isChecked());
    w.setHqMode(true);
    QVERIFY(w.hqMode());
    QCOMPARE(QSettings().value(QStringLiteral("hqmode/enabled"), false).toBool(), true);
    QVERIFY(cb->isChecked());
    w.setHqMode(false);
    QCOMPARE(QSettings().value(QStringLiteral("hqmode/enabled"), true).toBool(), false);
    QSettings().remove(QStringLiteral("hqmode/enabled"));
}

void TestHqMode::toolbarBadgeReflectsLoadedImage()
{
    // AG5: Toolbar-Badge zeigt den HQ-Status der geladenen Datei (Float = aktiv).
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString fitFloat = makeFloatFits(dir, false);
    QSettings().remove(QStringLiteral("hqmode/enabled"));
    QSettings().setValue(QStringLiteral("hqmode/enabled"), true);
    MainWindow w;
    QVERIFY(w.hqMode());
    QVERIFY(w.openFile(fitFloat));
    QCOMPARE(w.document()->image().format(), QImage::Format_RGBX32FPx4);
    auto *badge = w.findChild<QLabel *>(QStringLiteral("hqBadge"));
    QVERIFY(badge != nullptr);
    QVERIFY(badge->isEnabled()); // Float-Bild geladen -> HQ aktiv

    // AG1/AG3: ≤16-Bit-Bild (PNG) mit HQ an -> weiterhin 16-Bit-Pipeline, Badge inaktiv.
    QVERIFY(w.openFile(testData(QStringLiteral("streched-rgb-8i.png"))));
    QCOMPARE(w.document()->image().format(), QImage::Format_RGBX64);
    QVERIFY(!badge->isEnabled());
    QSettings().remove(QStringLiteral("hqmode/enabled"));
}

void TestHqMode::toolbarImageFormatLabelShowsResolutionAndPixelFormat()
{
    // AG5: Bildformat-Anzeige unterhalb des HQ-Badges — Auflösung + Bildpunkt-
    // Format, unabhängig vom HQ-Mode-Status und der HQ-Mode-Konfiguration.
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString fitFloat = makeFloatFits(dir, false); // 4 × 3 Float-FITS
    QSettings().remove(QStringLiteral("hqmode/enabled"));
    QSettings().setValue(QStringLiteral("hqmode/enabled"), true);
    MainWindow w;
    auto *label = w.findChild<QLabel *>(QStringLiteral("resolutionLabel"));
    auto *fmtLabel = w.findChild<QLabel *>(QStringLiteral("pixelFormatLabel"));
    QVERIFY(label != nullptr);
    QVERIFY(fmtLabel != nullptr);
    QVERIFY(label->text().isEmpty()); // noch kein Bild geladen

    // >16-Bit-Quelle mit HQ an -> FPx4; Pixelformat zeigt die QUELL-Bittiefe:
    // Auflösung "4x3", Bildpunktformat "32 Bit Float" (Phase 18 AG4: getrennt)
    QVERIFY(w.openFile(fitFloat));
    QCOMPARE(w.document()->image().format(), QImage::Format_RGBX32FPx4);
    QCOMPARE(label->text(), QStringLiteral("4x3"));
    QCOMPARE(fmtLabel->text(), QStringLiteral("32 Bit Float"));

    // Gleiche Datei mit HQ AUS -> intern 16-Bit-Pipeline, aber die Anzeige zeigt
    // weiterhin die Quell-Bittiefe der Datei: "4x3\n32 Bit Float"
    // (unabhängig von der HQ-Mode-Konfiguration, spiegelt die Quelle wider)
    QSettings().setValue(QStringLiteral("hqmode/enabled"), false);
    MainWindow w2;
    QVERIFY(!w2.hqMode());
    QVERIFY(w2.openFile(fitFloat));
    QCOMPARE(w2.document()->image().format(), QImage::Format_RGBX64);
    auto *label2 = w2.findChild<QLabel *>(QStringLiteral("resolutionLabel"));
    auto *fmtLabel2 = w2.findChild<QLabel *>(QStringLiteral("pixelFormatLabel"));
    QVERIFY(label2 != nullptr);
    QVERIFY(fmtLabel2 != nullptr);
    QCOMPARE(label2->text(), QStringLiteral("4x3"));
    QCOMPARE(fmtLabel2->text(), QStringLiteral("32 Bit Float"));

    // ≤16-Bit-Quelle (PNG, 8 Bit) -> "…\n8 Bit Int" (Quell-Bittiefe, nicht interne 16 Bit)
    QVERIFY(w.openFile(testData(QStringLiteral("streched-rgb-8i.png"))));
    QCOMPARE(w.document()->image().format(), QImage::Format_RGBX64);
    const int pw = w.document()->image().width();
    const int ph = w.document()->image().height();
    QCOMPARE(label->text(), QStringLiteral("%1x%2").arg(pw).arg(ph));
    QCOMPARE(fmtLabel->text(), QStringLiteral("8 Bit Int"));
    QSettings().remove(QStringLiteral("hqmode/enabled"));
}

void TestHqMode::toolbarBadgeWithAutostretchStillShowsLoadedFileHq()
{
    // AG5 Regression: linear-rgb-32f.fit ist Float32 (BITPIX -32). Mit HQ an UND
    // Autostretch an wird das Bild beim Laden gestreckt — Badge und Format-Label
    // müssen trotzdem den Status der GELADENEN Datei zeigen (Float = HQ aktiv),
    // nicht den des gestreckten Arbeitsbildes.
    QSettings().remove(QStringLiteral("hqmode/enabled"));
    QSettings().remove(QStringLiteral("autostretch/enabled"));
    QSettings().setValue(QStringLiteral("hqmode/enabled"), true);
    MainWindow w;
    QVERIFY(w.hqMode());
    w.setAutoStretch(true, /*persist=*/false);
    QVERIFY(w.openFile(testData(QStringLiteral("linear-rgb-32f.fit"))));

    // Dokument wird durch Autostretch ggf. auf 16 Bit konvertiert — die Anzeige
    // der geladenen Datei (HQ-Badge + Format-Label) aber nicht.
    auto *badge = w.findChild<QLabel *>(QStringLiteral("hqBadge"));
    auto *label = w.findChild<QLabel *>(QStringLiteral("resolutionLabel"));
    auto *fmtLabel3 = w.findChild<QLabel *>(QStringLiteral("pixelFormatLabel"));
    QVERIFY(badge != nullptr);
    QVERIFY(label != nullptr);
    QVERIFY(fmtLabel3 != nullptr);
    QVERIFY(badge->isEnabled()); // Float-Datei geladen -> HQ aktiv
    const QImage &img = w.document()->image();
    QCOMPARE(label->text(), QStringLiteral("%1x%2").arg(img.width()).arg(img.height()));
    QCOMPARE(fmtLabel3->text(), QStringLiteral("32 Bit Float"));
    QSettings().remove(QStringLiteral("hqmode/enabled"));
    QSettings().remove(QStringLiteral("autostretch/enabled"));
}

QTEST_MAIN(TestHqMode)
#include "tst_hqmode.moc"
