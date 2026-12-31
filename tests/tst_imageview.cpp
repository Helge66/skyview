// Unit-Tests für ImageView (Phase 3, AG7): Skalierungsgeometrie (AG1),
// Zentrierung/Scrollbalken bei nicht passendem Bild (AG2), Letterbox/Pillarbox
// (AG4), Zoom inkl. Mauszeiger-Zentrierung und Reset (AG5), Kanalextraktion (AG6).
#include <QtTest>
#include <QLabel>
#include <QScrollArea>
#include <QScrollBar>

#include "ImageDocument.h"
#include "ImageView.h"
#include "MainWindow.h"

static QString testImagePath()
{
    const QString viaFind = QFINDTESTDATA("../testdata/streched-rgb-32f.fit");
    return !viaFind.isEmpty() ? viaFind : QStringLiteral("testdata/streched-rgb-32f.fit");
}

static ImageDocument *makeDocument(const QImage &image)
{
    return new ImageDocument(image, {}, QStringLiteral("test.fit"), QStringLiteral("fit"));
}

class TestImageView : public QObject
{
    Q_OBJECT

private slots:
    void fittedSizeLetterbox();
    void fittedSizePillarbox();
    void extractChannel();
    void initialScaleFitsWindow();
    void wheelZoomIsContinuous();
    void rectZoomFitsSelection();
    void leftButtonDragZoomsAndResets();
    void panWithLeftMouseButton(); // Phase 6 AG3
    void zoomPercentLabel();        // Phase 6 AG4
    void clippingMarksThresholdPixels(); // Phase 6 AG5
    void clippingEvaluatedOnDisplayedImage(); // 2026-12-18: Clipping am angezeigten Bild auswerten
    void clippingFpx4ThresholdsRelativeToOne(); // Phase 10 AG10: FPx4-Schwellen /1.0
    void pixelValueAtFpx4ReadsDocumentFloat();   // Phase 10 AG12: Pixelwertanzeige liest FPx4 float [0,1]
    void resetZoomRestoresFit();
    void channelSwitchDoesNotTouchDocument();
    void scrollbarsOnlyOnOverflowAxes();
};

void TestImageView::fittedSizeLetterbox()
{
    // AG1: gleichachsig, vollständig hineinpassen (keine Verzerrung).
    QCOMPARE(ImageView::fittedSize(QSize(200, 100), QSize(100, 100), ImageView::FitMode::Letterbox),
             QSize(100, 50));
    QCOMPARE(ImageView::fittedSize(QSize(100, 200), QSize(100, 100), ImageView::FitMode::Letterbox),
             QSize(50, 100));
    QCOMPARE(ImageView::fittedSize(QSize(100, 100), QSize(80, 60), ImageView::FitMode::Letterbox),
             QSize(60, 60));
}

void TestImageView::fittedSizePillarbox()
{
    // AG4: Pillarbox skaliert auf volle Höhe; Breite darf überragen (AG2).
    QCOMPARE(ImageView::fittedSize(QSize(200, 100), QSize(100, 100), ImageView::FitMode::Pillarbox),
             QSize(200, 100));
    QCOMPARE(ImageView::fittedSize(QSize(100, 200), QSize(100, 100), ImageView::FitMode::Pillarbox),
             QSize(50, 100));
}

void TestImageView::extractChannel()
{
    // AG6: Einzelkanäle liefern Graustufenbild mit dem jeweiligen Kanalwert.
    QImage img(2, 1, QImage::Format_RGB32);
    img.setPixel(0, 0, qRgb(255, 0, 0));
    img.setPixel(1, 0, qRgb(10, 20, 30));

    const QImage r = ImageView::extractChannel(img, ImageView::Channel::R);
    const QImage g = ImageView::extractChannel(img, ImageView::Channel::G);
    const QImage b = ImageView::extractChannel(img, ImageView::Channel::B);
    QCOMPARE(r.format(), QImage::Format_Grayscale16); // 16-Bit-Pipeline
    // Graustufenbild 16 Bit: Kanalwert als quint16 pro Pixel.
    const quint16 *rLine = reinterpret_cast<const quint16 *>(r.constScanLine(0));
    const quint16 *gLine = reinterpret_cast<const quint16 *>(g.constScanLine(0));
    const quint16 *bLine = reinterpret_cast<const quint16 *>(b.constScanLine(0));
    QCOMPARE(int(rLine[0]), 255 * 257);
    QCOMPARE(int(gLine[1]), 20 * 257);
    QCOMPARE(int(bLine[1]), 30 * 257);
    QCOMPARE(ImageView::extractChannel(img, ImageView::Channel::RGB), img);
}

void TestImageView::initialScaleFitsWindow()
{
    // AG1/AG3: nach dem Laden wird auf die Fenstergröße eingepasst (kein User-Zoom).
    MainWindow w;
    w.resize(400, 300);
    w.show();
    QVERIFY(w.openFile(testImagePath()));
    ImageView *view = w.findChild<ImageView *>();
    QVERIFY(view != nullptr);
    const QImage img = view->document()->image();
    const QSize viewport = view->viewportSize();
    QVERIFY(!view->isUserZoomed());
    QCOMPARE(view->scale(), ImageView::fitScale(img.size(), viewport, ImageView::FitMode::Letterbox));
    // Letterbox: Widget vollständig im Viewport, Scrollbalken nicht sichtbar.
    QVERIFY(view->size().width() <= viewport.width() + 1);
    QVERIFY(view->size().height() <= viewport.height() + 1);
}

void TestImageView::wheelZoomIsContinuous()
{
    // AG5: stufenloses Zoomen über das Mausrad (Faktor erhöht/verringert
    // die Skalierung, ohne User-Zoom-Flag bis zum manuellen Zoom).
    MainWindow w;
    w.resize(400, 300);
    w.show();
    QVERIFY(w.openFile(testImagePath()));
    ImageView *view = w.findChild<ImageView *>();

    const qreal fit = view->scale();
    view->zoomAt(2.0, QPointF(0, 0));
    QVERIFY(view->isUserZoomed());
    QVERIFY(view->scale() > fit);
    view->zoomAt(0.5, QPointF(0, 0));
    QVERIFY(view->scale() < fit * 2.0);
    // Herauszoomen unter das Einpassen wird am Fit-Faktor begrenzt.
    view->zoomAt(0.0001, QPointF(0, 0));
    QVERIFY(view->scale() >= fit * 0.05 - 1e-9);
}

void TestImageView::rectZoomFitsSelection()
{
    // AG5: Auswahlfenster (rechte Maustaste, Zug links->rechts) wird auf die
    // Anzeigefenstergröße gezoomt und zentriert im Anzeigefenster platziert.
    MainWindow w;
    w.resize(400, 300);
    w.show();
    QVERIFY(w.openFile(testImagePath()));
    ImageView *view = w.findChild<ImageView *>();
    QScrollArea *area = w.findChild<QScrollArea *>(QStringLiteral("imageScrollArea"));
    QVERIFY(area != nullptr);

    const QRect selection(20, 10, 60, 40); // Widget-Koordinaten
    const qreal oldScale = view->scale();
    view->zoomToRect(selection);
    QVERIFY(view->isUserZoomed());
    const QSize viewport = view->viewportSize();
    const qreal expected = qMin(qreal(viewport.width()) / selection.width(),
                                qreal(viewport.height()) / selection.height());
    QVERIFY(qAbs(view->scale() - expected) < 1e-9);
    // Rechteckmitte (in Bildkoordinaten) liegt zentriert im Viewport.
    const QPointF imageCenter(selection.center().x() / oldScale,
                               selection.center().y() / oldScale);
    const QPointF viewportPos = imageCenter * view->scale()
        - QPointF(area->horizontalScrollBar()->value(), area->verticalScrollBar()->value());
    QVERIFY(qAbs(viewportPos.x() - viewport.width() / 2.0) <= 0.5);
    QVERIFY(qAbs(viewportPos.y() - viewport.height() / 2.0) <= 0.5);
}

void TestImageView::leftButtonDragZoomsAndResets()
{
    // AG5 (geändert 2026-12-16): Auswahlfenster mit LINKER Maustaste + Strg
    // ziehen (links->rechts zoomt, rechts->links setzt zurück). Ohne Strg ist
    // die linke Maustaste für Pan reserviert (Phase 6 AG3) und zoomt nicht.
    MainWindow w;
    w.resize(400, 300);
    w.show();
    QVERIFY(w.openFile(testImagePath()));
    ImageView *view = w.findChild<ImageView *>();
    QVERIFY(view != nullptr);
    const qreal fit = view->scale();

    // Zug von links nach rechts: Auswahlfenster hineinzoomen.
    // Zoom-Auswahl: linke Maustaste + Strg (Phase 3 AG5, Änderung 2026-12-16)
    QTest::mousePress(view, Qt::LeftButton, Qt::ControlModifier, QPoint(20, 20));
    QTest::mouseMove(view, QPoint(120, 100));
    QTest::mouseRelease(view, Qt::LeftButton, Qt::ControlModifier, QPoint(120, 100));
    QVERIFY(view->isUserZoomed());
    QVERIFY(view->scale() > fit);

    // Zug von rechts nach links: Reset auf die Gesamtansicht.
    // Zoom-Reset: Strg + linke Maustaste, Zug rechts nach links (Änderung 2026-12-16)
    QTest::mousePress(view, Qt::LeftButton, Qt::ControlModifier, QPoint(200, 200));
    QTest::mouseMove(view, QPoint(50, 50));
    QTest::mouseRelease(view, Qt::LeftButton, Qt::ControlModifier, QPoint(50, 50));
    QVERIFY(!view->isUserZoomed());
    QCOMPARE(view->scale(), fit);

    // Ohne Strg zoomt die linke Maustaste NICHT (reserviert für Pan, Phase 6 AG3)
    QTest::mousePress(view, Qt::LeftButton, Qt::NoModifier, QPoint(20, 20));
    QTest::mouseMove(view, QPoint(120, 100));
    QTest::mouseRelease(view, Qt::LeftButton, Qt::NoModifier, QPoint(120, 100));
    QVERIFY(!view->isUserZoomed());
    QCOMPARE(view->scale(), fit);
}

void TestImageView::panWithLeftMouseButton()
{
    // Phase 6 AG3: Pan per linker Maustaste ALLEIN (ohne Strg) — nur bei
    // gezoomtem Bild; Ausschnitt folgt der Maus, bleibt nach Loslassen.
    MainWindow w;
    w.resize(400, 300);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QVERIFY(w.openFile(testImagePath()));
    ImageView *view = w.findChild<ImageView *>();
    QScrollArea *sa = w.findChild<QScrollArea *>(QStringLiteral("imageScrollArea"));
    QVERIFY(view != nullptr && sa != nullptr);

    // Ohne Zoom: Pan nicht aktiv (kein Ausschnitt sichtbar)
    QVERIFY(!view->isUserZoomed());
    QTest::mousePress(view, Qt::LeftButton, Qt::NoModifier, QPoint(100, 100));
    QTest::mouseMove(view, QPoint(150, 130));
    QTest::mouseRelease(view, Qt::LeftButton, Qt::NoModifier, QPoint(150, 130));
    QCOMPARE(sa->horizontalScrollBar()->value(), 0);
    QCOMPARE(sa->verticalScrollBar()->value(), 0);

    // Hineinzoomen (Strg + LMB), damit ein Ausschnitt entsteht
    QTest::mousePress(view, Qt::LeftButton, Qt::ControlModifier, QPoint(20, 20));
    QTest::mouseMove(view, QPoint(120, 100));
    QTest::mouseRelease(view, Qt::LeftButton, Qt::ControlModifier, QPoint(120, 100));
    QVERIFY(view->isUserZoomed());
    QVERIFY(sa->horizontalScrollBar()->maximum() > 0 || sa->verticalScrollBar()->maximum() > 0);

    // Pan: LMB allein, Maus um (+40, +30) -> Scrollbalken laufen entgegen
    const int h0 = sa->horizontalScrollBar()->value();
    const int v0 = sa->verticalScrollBar()->value();
    QTest::mousePress(view, Qt::LeftButton, Qt::NoModifier, QPoint(200, 150));
    QTest::mouseMove(view, QPoint(240, 180));
    QTest::mouseRelease(view, Qt::LeftButton, Qt::NoModifier, QPoint(240, 180));
    QCOMPARE(sa->horizontalScrollBar()->value(), qMax(0, h0 - 40));
    QCOMPARE(sa->verticalScrollBar()->value(), qMax(0, v0 - 30));

    // Loslassen: aktuell sichtbarer Ausschnitt bleibt (keine Änderung mehr)
    const int h1 = sa->horizontalScrollBar()->value();
    const int v1 = sa->verticalScrollBar()->value();
    QTest::mouseMove(view, QPoint(300, 250));
    QCOMPARE(sa->horizontalScrollBar()->value(), h1);
    QCOMPARE(sa->verticalScrollBar()->value(), v1);
}

void TestImageView::zoomPercentLabel()
{
    // Phase 6 AG4: Zoom-Prozentanzeige — nach Debounce (300 ms) Label zentral im
    // Anzeigefenster für 1 s; Prozent auf Monitor-Pixel bezogen (100 % = m_scale 1,0).
    MainWindow w;
    w.resize(400, 300);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QVERIFY(w.openFile(testImagePath()));
    ImageView *view = w.findChild<ImageView *>();
    QScrollArea *sa = w.findChild<QScrollArea *>(QStringLiteral("imageScrollArea"));
    QVERIFY(view != nullptr && sa != nullptr);
    QLabel *label = sa->viewport()->findChild<QLabel *>(QStringLiteral("zoomLabel"));
    QVERIFY2(label != nullptr, "Zoom-Label fehlt im Viewport");
    QVERIFY(label->isHidden()); // vor dem ersten Zoom unsichtbar

    view->zoomAt(1.25, QPointF(view->width() / 2.0, view->height() / 2.0));
    QTest::qWait(450); // Debounce 300 ms abwarten
    QVERIFY(label->isVisible());
    const int pct = qRound(view->scale() * 100.0);
    QCOMPARE(label->text(), QStringLiteral("%1 %").arg(pct)); // z. B. „125 %“
    // Label zentriert im Viewport
    QVERIFY(qAbs(label->geometry().center().x() - sa->viewport()->width() / 2) <= 2);
    QVERIFY(qAbs(label->geometry().center().y() - sa->viewport()->height() / 2) <= 2);

    QTest::qWait(1100); // 1 s Anzeigedauer
    QVERIFY(label->isHidden());
}

void TestImageView::clippingMarksThresholdPixels()
{
    // Phase 6 AG5: Clipping-Schwellen absolut auf 16-Bit-Max (65535) bezogen,
    // Defaults < 0,05 % (Schwarzpunkt) / > 99 % (Weißpunkt).
    // 0,05 % von 65535 = 32,77; 99 % von 65535 = 64879,65.
    QImage img(4, 1, QImage::Format_Grayscale16);
    quint16 *px = reinterpret_cast<quint16 *>(img.scanLine(0));
    px[0] = 0;      // < 32,77 -> Schwarzpunkt-Clipping (blau)
    px[1] = 100;    // dazwischen -> unverändert
    px[2] = 64000;  // < 64879,65 -> unverändert
    px[3] = 65535;  // > 64879,65 -> Weißpunkt-Clipping (rot)

    const QImage out = ImageView::applyClipping(img, 0.0005, 0.99);
    QCOMPARE(out.format(), QImage::Format_RGBX64);
    const QRgba64 *line = reinterpret_cast<const QRgba64 *>(out.scanLine(0));
    QCOMPARE(line[0], QRgba64::fromRgba64(0, 0, 65535, 65535));       // blau
    QCOMPARE(line[1], QRgba64::fromRgba64(100, 100, 100, 65535));     // grau
    QCOMPARE(line[2], QRgba64::fromRgba64(64000, 64000, 64000, 65535)); // grau
    QCOMPARE(line[3], QRgba64::fromRgba64(65535, 0, 0, 65535));       // rot

    // Schwellen anpassbar: z. B. 50 % Schwarzpunkt -> Wert 100 auch blau
    const QImage out2 = ImageView::applyClipping(img, 0.5, 0.99);
    const QRgba64 *line2 = reinterpret_cast<const QRgba64 *>(out2.scanLine(0));
    QCOMPARE(line2[1], QRgba64::fromRgba64(0, 0, 65535, 65535)); // 100 < 32767,5 -> blau
}

void TestImageView::clippingEvaluatedOnDisplayedImage()
{
    // 2026-12-18 (Revidierung): Clipping wird am ANGEZEIGTEN (ggf. gestreckten)
    // Bild ausgewertet — manuelle MTF-Streckung und Autostretch sollen blaues
    // Clipping anzeigen. Anzeige-Pixel 0 -> blau, auch wenn das Original hell ist.
    QImage display(2, 1, QImage::Format_Grayscale16);
    quint16 *dp = reinterpret_cast<quint16 *>(display.scanLine(0));
    dp[0] = 0;      // Anzeige clippt (z. B. durch Stretch-Schwarzpunkt)
    dp[1] = 50000;  // Anzeige hell -> keine Markierung

    const QImage out = ImageView::applyClipping(display, 0.0005, 0.99);
    const QRgba64 *line = reinterpret_cast<const QRgba64 *>(out.scanLine(0));
    QCOMPARE(line[0], QRgba64::fromRgba64(0, 0, 65535, 65535));        // blau (Anzeige 0)
    QCOMPARE(line[1], QRgba64::fromRgba64(50000, 50000, 50000, 65535)); // unmarkiert
}

void TestImageView::clippingFpx4ThresholdsRelativeToOne()
{
    // Phase 10 AG10: FPx4 — Schwellen als Anteil von 1.0 (nicht 65535).
    // Defaults: Schwarzpunkt < 0,05 %, Weißpunkt > 99 % — bei Float [0,1] direkt.
    QImage img(4, 1, QImage::Format_RGBX32FPx4);
    float *px = reinterpret_cast<float *>(img.scanLine(0));
    px[0] = 0.0f;  px[1] = 0.0f;  px[2] = 0.0f;  px[3] = 1.0f;  // Pixel 0: schwarz -> blau
    px[4] = 0.5f;  px[5] = 0.5f;  px[6] = 0.5f;  px[7] = 1.0f;  // Pixel 1: Mitte -> unmarkiert
    px[8] = 0.995f; px[9] = 0.995f; px[10] = 0.995f; px[11] = 1.0f; // Pixel 2: > 0,99 -> rot
    px[12] = 0.001f; px[13] = 0.001f; px[14] = 0.001f; px[15] = 1.0f; // Pixel 3: < 0,0005? nein: 0,001 > 0,0005 -> unmarkiert

    const QImage out = ImageView::applyClipping(img, 0.0005, 0.99);
    QCOMPARE(out.format(), QImage::Format_RGBX64);
    const QRgba64 *line = reinterpret_cast<const QRgba64 *>(out.scanLine(0));
    QCOMPARE(line[0], QRgba64::fromRgba64(0, 0, 65535, 65535));          // blau
    QCOMPARE(line[1], QRgba64::fromRgba64(32768, 32768, 32768, 65535));  // 0,5 -> 32768 unmarkiert
    QCOMPARE(line[2], QRgba64::fromRgba64(65535, 0, 0, 65535));          // rot
    QCOMPARE(line[3], QRgba64::fromRgba64(66, 66, 66, 65535));            // 0,001 -> ~66 unmarkiert

    // 16-Bit-Pfad unverändert: gleiche Fractions auf 65535 bezogen
    QImage g(2, 1, QImage::Format_Grayscale16);
    reinterpret_cast<quint16 *>(g.scanLine(0))[0] = 0;
    reinterpret_cast<quint16 *>(g.scanLine(0))[1] = 65535;
    const QImage outG = ImageView::applyClipping(g, 0.0005, 0.99);
    const QRgba64 *gl = reinterpret_cast<const QRgba64 *>(outG.scanLine(0));
    QCOMPARE(gl[0], QRgba64::fromRgba64(0, 0, 65535, 65535));
    QCOMPARE(gl[1], QRgba64::fromRgba64(65535, 0, 0, 65535));
}

void TestImageView::pixelValueAtFpx4ReadsDocumentFloat()
{
    // Phase 10 AG12: Pixelwertanzeige liest das Dokument in voller Präzision —
    // FPx4 float direkt aus [0,1] (kein /65535), nicht das 8-Bit-Anzeigebild.
    QImage img(2, 1, QImage::Format_RGBX32FPx4);
    float *px = reinterpret_cast<float *>(img.scanLine(0));
    px[0] = 0.25f; px[1] = 0.5f; px[2] = 0.75f; px[3] = 1.0f;  // Pixel 0
    px[4] = 0.1f;  px[5] = 0.1f;  px[6] = 0.1f;  px[7] = 1.0f;  // Pixel 1: Mono repliziert
    ImageDocument doc(img, {}, QStringLiteral("hq.fit"), QStringLiteral("fit"));

    ImageView view;
    view.setDocument(&doc);
    double r = -1, g = -1, b = -1;
    QVERIFY(view.pixelValueAt(QPoint(0, 0), r, g, b));
    QVERIFY(qAbs(r - 0.25) < 1e-6); // Float direkt, nicht /65535
    QVERIFY(qAbs(g - 0.5) < 1e-6);
    QVERIFY(qAbs(b - 0.75) < 1e-6);
    const qreal s = view.scale();
    QVERIFY(view.pixelValueAt(QPoint(qRound(1 * s), 0), r, g, b));
    QVERIFY(qAbs(r - 0.1) < 1e-6 && qAbs(g - 0.1) < 1e-6 && qAbs(b - 0.1) < 1e-6); // Mono: R=G=B
    // außerhalb des Bildes: false
    QVERIFY(!view.pixelValueAt(QPoint(qRound(5 * s), qRound(5 * s)), r, g, b));

    // 16-Bit-Pipeline unverändert: /65535
    QImage g16(1, 1, QImage::Format_Grayscale16);
    reinterpret_cast<quint16 *>(g16.scanLine(0))[0] = 32768;
    ImageDocument doc16(g16, {}, QStringLiteral("a.fit"), QStringLiteral("fit"));
    view.setDocument(&doc16);
    QVERIFY(view.pixelValueAt(QPoint(0, 0), r, g, b));
    QVERIFY(qAbs(r - 32768 / 65535.0) < 1e-9);
    QVERIFY(qAbs(r - g) < 1e-12 && qAbs(g - b) < 1e-12);
}

void TestImageView::resetZoomRestoresFit()
{
    // AG5: Reset (rechte Maustaste rechts->links) stellt die Gesamtansicht wieder her.
    MainWindow w;
    w.resize(400, 300);
    w.show();
    QVERIFY(w.openFile(testImagePath()));
    ImageView *view = w.findChild<ImageView *>();
    const qreal fit = view->scale();
    view->zoomAt(4.0, QPointF(10, 10));
    QVERIFY(view->isUserZoomed());
    view->resetZoom();
    QVERIFY(!view->isUserZoomed());
    QCOMPARE(view->scale(), fit);
}

void TestImageView::channelSwitchDoesNotTouchDocument()
{
    // AG6 + mission.md Kernprinzipien 1–2: Kanalwahl ist reine Anzeigeoperation.
    MainWindow w;
    w.show();
    QVERIFY(w.openFile(testImagePath()));
    ImageView *view = w.findChild<ImageView *>();
    const ImageDocument *doc = view->document();
    QVERIFY(!doc->isDirty());
    view->setChannel(ImageView::Channel::R);
    QCOMPARE(view->channel(), ImageView::Channel::R);
    view->setChannel(ImageView::Channel::B);
    QCOMPARE(view->channel(), ImageView::Channel::B);
    QVERIFY(!doc->isDirty()); // kein Dirty-Flag, keine Manipulation
}

void TestImageView::scrollbarsOnlyOnOverflowAxes()
{
    // AG2: Scrollbalken erscheinen nur an Achsen, in denen das Bild nicht
    // hineinpasst — hier: Pillarbox mit zu breitem Bild => nur horizontal.
    MainWindow w;
    w.resize(400, 300);
    w.show();
    QVERIFY(w.openFile(testImagePath()));
    ImageView *view = w.findChild<ImageView *>();
    QScrollArea *area = w.findChild<QScrollArea *>(QStringLiteral("imageScrollArea"));
    QVERIFY(area != nullptr);

    const QImage img = view->document()->image();
    view->setFitMode(ImageView::FitMode::Pillarbox);
    const QSize fitted = ImageView::fittedSize(img.size(), view->viewportSize(),
                                                ImageView::FitMode::Pillarbox);
    if (fitted.width() > view->viewportSize().width()) {
        QVERIFY(area->horizontalScrollBar()->maximum() > 0);
        QVERIFY(area->verticalScrollBar()->maximum() == 0);
    }

    // Zoom über die Fenstergröße hinaus: Scrollbalken an beiden Achsen möglich,
    // nie an einer passenden Achse.
    view->setFitMode(ImageView::FitMode::Letterbox);
    view->zoomAt(8.0, QPointF(view->size().width() / 2.0, view->size().height() / 2.0));
    QVERIFY(view->size().width() > view->viewportSize().width());
    QVERIFY(view->size().height() > view->viewportSize().height());
    QVERIFY(area->horizontalScrollBar()->maximum() > 0);
    QVERIFY(area->verticalScrollBar()->maximum() > 0);
}

QTEST_MAIN(TestImageView)
#include "tst_imageview.moc"
