// Unit-Tests für MainWindow (AG1/AG2): Layout, Dateiauswahl-Filter, Geometrie.
#include <QtTest>
#include <QGuiApplication>
#include <QLibraryInfo>
#include <QMenu>
#include <QMenuBar>
#include <QScrollArea>
#include <QScreen>
#include <QSettings>
#include <QToolBar>
#include <QTranslator>

#include "ImageView.h"
#include "MainWindow.h"

static QString testImagePath()
{
    const QString viaFind = QFINDTESTDATA("../testdata/test-linear-rgb.fit");
    return !viaFind.isEmpty() ? viaFind : QStringLiteral("testdata/test-linear-rgb.fit");
}

class TestMainWindow : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void openFileFilter();
    void layout();
    void defaultSizeIs80Percent();
    void openFileLoadsImage();
    void busyCursorRestoredAfterLoad();
    void qtBaseTranslationsAvailable();
    void helpMenuAboutShowsVersion();
};

void TestMainWindow::initTestCase()
{
    // Getrennte QSettings für Tests, damit keine echten User-Settings gelesen werden.
    QApplication::setOrganizationName(QStringLiteral("skyview-test"));
    QApplication::setApplicationName(QStringLiteral("skyview-test"));
    QSettings settings;
    settings.clear();
}

void TestMainWindow::openFileFilter()
{
    // mission.md Kernprinzip 4: Formatfilter, während der Auswahl auf (*) umstellbar.
    const QString filter = MainWindow::openFileFilter();
    QVERIFY(filter.contains(QStringLiteral("*.fit *.fits")));
    QVERIFY(filter.contains(QStringLiteral(";;")));
    QVERIFY(filter.contains(QStringLiteral("Alle Dateien (*)")));
}

void TestMainWindow::layout()
{
    MainWindow w;
    // AG2: Werkzeugleiste unten, Bildanzeigebereich zentral.
    QToolBar *toolBar = w.findChild<QToolBar *>(QStringLiteral("toolsToolBar"));
    QVERIFY(toolBar != nullptr);
    QCOMPARE(w.toolBarArea(toolBar), Qt::BottomToolBarArea);
    // Phase 3 AG2: Bildanzeige (ImageView) liegt zentriert in einer QScrollArea.
    QScrollArea *scrollArea = w.findChild<QScrollArea *>(QStringLiteral("imageScrollArea"));
    QVERIFY(scrollArea != nullptr);
    QCOMPARE(w.centralWidget(), scrollArea);
    QVERIFY(qobject_cast<ImageView *>(scrollArea->widget()) != nullptr);
    QCOMPARE(scrollArea->alignment(), Qt::AlignCenter);
    QVERIFY(!scrollArea->widgetResizable());
}

void TestMainWindow::defaultSizeIs80Percent()
{
    // AG1: Start-Default 80 % der Bildschirmbreite und -höhe.
    const QRect available = QGuiApplication::primaryScreen()->availableGeometry();
    const QSize expected(qRound(available.width() * 0.8), qRound(available.height() * 0.8));
    MainWindow w;
    QCOMPARE(w.size(), expected);
}

void TestMainWindow::openFileLoadsImage()
{
    MainWindow w;
    QVERIFY(w.openFile(testImagePath()));
}

void TestMainWindow::busyCursorRestoredAfterLoad()
{
    // Querschnitt Busy-Cursor: während des Lesens Warte-Cursor, danach
    // wiederhergestellt (RAII-Guard stellt auch bei Fehler sicher zurück).
    MainWindow w;
    QVERIFY(w.openFile(testImagePath()));
    // RAII-Guard stellt den Cursor nach dem Laden wieder her.
    QVERIFY(QGuiApplication::overrideCursor() == nullptr);
}

void TestMainWindow::qtBaseTranslationsAvailable()
{
    // tech-stack.md: Qt-Standard-Buttons müssen lokalisierbar sein (qtbase_<lang>.qm).
    QTranslator qtDe;
    const QString dir = QLibraryInfo::path(QLibraryInfo::TranslationsPath);
    QVERIFY2(qtDe.load(QStringLiteral("qtbase_de.qm"), dir),
             qPrintable(QStringLiteral("qtbase_de.qm nicht in %1").arg(dir)));
    QCoreApplication::installTranslator(&qtDe);
    // Qt6 lokalisiert Standard-Buttons über den Kontext QPlatformTheme.
    QCOMPARE(QCoreApplication::translate("QPlatformTheme", "Cancel"),
             QStringLiteral("Abbrechen"));
    QCoreApplication::removeTranslator(&qtDe);
    QCOMPARE(QCoreApplication::translate("QPlatformTheme", "Cancel"), QStringLiteral("Cancel"));
}

void TestMainWindow::helpMenuAboutShowsVersion()
{
    // AG6: Hilfe → Über skyview zeigt Programminformation und Versionsnummer.
    MainWindow w;
    QMenu *helpMenu = nullptr;
    const auto menus = w.menuBar()->findChildren<QMenu *>();
    for (QMenu *menu : menus) {
        if (menu->title() == QStringLiteral("Hilfe") || menu->title() == QStringLiteral("Help"))
            helpMenu = menu;
    }
    QVERIFY2(helpMenu != nullptr, "Hilfe-Menü fehlt");
    const auto actions = helpMenu->actions();
    bool hasAbout = false;
    for (QAction *action : actions) {
        if (action->text().contains(QStringLiteral("skyview")))
            hasAbout = true;
    }
    QVERIFY2(hasAbout, "Aktion Über skyview fehlt im Hilfe-Menü");
    QVERIFY2(MainWindow::aboutText().contains(MainWindow::versionString()),
             "About-Text enthält die Versionsnummer nicht");
    QVERIFY(!MainWindow::versionString().isEmpty());
}

QTEST_MAIN(TestMainWindow)
#include "tst_mainwindow.moc"
