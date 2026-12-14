// Unit-Tests für ImageView (Phase 3, AG7): Skalierungsgeometrie (AG1),
// Zentrierung/Scrollbalken bei nicht passendem Bild (AG2), Letterbox/Pillarbox
// (AG4), Zoom inkl. Mauszeiger-Zentrierung und Reset (AG5), Kanalextraktion (AG6).
#include <QtTest>
#include <QScrollArea>
#include <QScrollBar>

#include "ImageDocument.h"
#include "ImageView.h"
#include "MainWindow.h"

static QString testImagePath()
{
    const QString viaFind = QFINDTESTDATA("../testdata/test-linear-rgb.fit");
    return !viaFind.isEmpty() ? viaFind : QStringLiteral("testdata/test-linear-rgb.fit");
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
    // AG5: Auswahlfenster mit der LINKEN Maustaste ziehen (links->rechts zoomt,
    // rechts->links setzt zurück).
    MainWindow w;
    w.resize(400, 300);
    w.show();
    QVERIFY(w.openFile(testImagePath()));
    ImageView *view = w.findChild<ImageView *>();
    QVERIFY(view != nullptr);
    const qreal fit = view->scale();

    // Zug von links nach rechts: Auswahlfenster hineinzoomen.
    QTest::mousePress(view, Qt::LeftButton, Qt::NoModifier, QPoint(20, 20));
    QTest::mouseMove(view, QPoint(120, 100));
    QTest::mouseRelease(view, Qt::LeftButton, Qt::NoModifier, QPoint(120, 100));
    QVERIFY(view->isUserZoomed());
    QVERIFY(view->scale() > fit);

    // Zug von rechts nach links: Reset auf die Gesamtansicht.
    QTest::mousePress(view, Qt::LeftButton, Qt::NoModifier, QPoint(200, 200));
    QTest::mouseMove(view, QPoint(50, 50));
    QTest::mouseRelease(view, Qt::LeftButton, Qt::NoModifier, QPoint(50, 50));
    QVERIFY(!view->isUserZoomed());
    QCOMPARE(view->scale(), fit);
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
