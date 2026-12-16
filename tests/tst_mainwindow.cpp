// Unit-Tests für MainWindow (AG1/AG2): Layout, Dateiauswahl-Filter, Geometrie.
#include <QtTest>
#include <QCheckBox>
#include <QGuiApplication>
#include <QLibraryInfo>
#include <QMenu>
#include <QMenuBar>
#include <QScrollArea>
#include <QScreen>
#include <QSettings>
#include <QToolBar>
#include <QTranslator>

#include "HistogramWidget.h"
#include "ImageView.h"
#include "MainWindow.h"

static QString testImagePath()
{
    const QString viaFind = QFINDTESTDATA("../testdata/streched-rgb.fit");
    return !viaFind.isEmpty() ? viaFind : QStringLiteral("testdata/streched-rgb.fit");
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
    void viewShortcutsRuleCompliantAndWork();
    void histogramOverlay();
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

void TestMainWindow::viewShortcutsRuleCompliantAndWork()
{
    // Phase 6 AG1: Shortcuts regelkonform (Strg/Alt/Shift + Buchstabe/Zahl oder
    // F1–F12, roadmap.md Querschnitt) und lösen die jeweilige Funktion aus.
    MainWindow w;
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.activateWindow();
    QApplication::processEvents();
    QVERIFY(w.openFile(testImagePath()));
    ImageView *view = w.findChild<ImageView *>();
    QVERIFY(view != nullptr);
    QWidget *focusTarget = w.focusWidget() ? w.focusWidget() : static_cast<QWidget *>(&w);

    // Alle registrierten Shortcuts des Fensters müssen der globalen Regel entsprechen.
    const auto actions = w.actions();
    int shortcutCount = 0;
    for (const QAction *action : actions) {
        const QKeySequence seq = action->shortcut();
        if (seq.isEmpty())
            continue;
        ++shortcutCount;
        const int key = seq[0].key(); // Qt6: QKeySequence::operator[] liefert QKeyCombination
        const Qt::KeyboardModifiers mods = seq[0].keyboardModifiers();
        const bool functionKey = key >= Qt::Key_F1 && key <= Qt::Key_F12;
        const bool modifierCombo = (mods & (Qt::ControlModifier | Qt::AltModifier | Qt::ShiftModifier))
                                   && ((key >= Qt::Key_A && key <= Qt::Key_Z)
                                       || (key >= Qt::Key_0 && key <= Qt::Key_9));
        QVERIFY2(functionKey || modifierCombo,
                 qPrintable(QStringLiteral("Shortcut %1 verstößt gegen die globale Shortcut-Regel")
                                .arg(seq.toString())));
    }
    QCOMPARE(shortcutCount, 6); // Strg+1–4 (Kanalwahl) + Strg+P (Einpassen) + Strg+A (Autostretch)

    // Strg+1–4 schalten die Farbkanäle, Strg+P toggelt Letterbox/Pillarbox.
    QCOMPARE(view->channel(), ImageView::Channel::RGB);
    QTest::keyClick(focusTarget, Qt::Key_2, Qt::ControlModifier);
    QCOMPARE(view->channel(), ImageView::Channel::R);
    QTest::keyClick(focusTarget, Qt::Key_3, Qt::ControlModifier);
    QCOMPARE(view->channel(), ImageView::Channel::G);
    QTest::keyClick(focusTarget, Qt::Key_4, Qt::ControlModifier);
    QCOMPARE(view->channel(), ImageView::Channel::B);
    QTest::keyClick(focusTarget, Qt::Key_1, Qt::ControlModifier);
    QCOMPARE(view->channel(), ImageView::Channel::RGB);

    QCOMPARE(view->fitMode(), ImageView::FitMode::Letterbox);
    QTest::keyClick(focusTarget, Qt::Key_P, Qt::ControlModifier);
    QCOMPARE(view->fitMode(), ImageView::FitMode::Pillarbox);
    QTest::keyClick(focusTarget, Qt::Key_P, Qt::ControlModifier);
    QCOMPARE(view->fitMode(), ImageView::FitMode::Letterbox);

    // Strg+A toggelt Autostretch an/aus (Phase 6 AG1; Autostretch ist keine
    // Manipulation — Dirty-Flag bleibt unberührt, mission.md Kernprinzip 2).
    // Die Checkbox unter Einstellungen → Autostretch muss synchron mitgeführt werden.
    QMenu *settingsMenu = nullptr;
    const auto menus = w.menuBar()->findChildren<QMenu *>();
    for (QMenu *menu : menus) {
        if (menu->title() == QStringLiteral("Einstellungen") || menu->title() == QStringLiteral("Settings"))
            settingsMenu = menu;
    }
    QVERIFY2(settingsMenu != nullptr, "Einstellungen-Menü fehlt");
    const auto checkBoxes = settingsMenu->findChildren<QCheckBox *>();
    QVERIFY2(!checkBoxes.isEmpty(), "Autostretch-Checkbox fehlt im Einstellungen-Menü");
    QCheckBox *autoCheck = checkBoxes.first(); // zuerst eingefügte Checkbox = Autostretch an/aus

    QCOMPARE(w.autoStretch(), false);
    QCOMPARE(autoCheck->isChecked(), false);
    QTest::keyClick(focusTarget, Qt::Key_A, Qt::ControlModifier);
    QCOMPARE(w.autoStretch(), true);
    QCOMPARE(autoCheck->isChecked(), true); // Regression: Strg+A muss die Checkbox mitführen
    QTest::keyClick(focusTarget, Qt::Key_A, Qt::ControlModifier);
    QCOMPARE(w.autoStretch(), false);
    QCOMPARE(autoCheck->isChecked(), false);
}

void TestMainWindow::histogramOverlay()
{
    // Phase 6 AG2: Histogramm-Overlay im Hauptfenster — an/aus (Default aus),
    // folgt der Anzeige (RGB/Mono bzw. Strg+1–4), log10 nur via Menü
    // (Einstellungen → Overlay → Histogramm), persistiert (QSettings).
    MainWindow w;
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QVERIFY(w.openFile(testImagePath()));

    auto *overlay = w.findChild<HistogramWidget *>(QStringLiteral("histogramOverlay"));
    QVERIFY2(overlay != nullptr, "Histogramm-Overlay fehlt im Hauptfenster");
    QVERIFY(overlay->overlayMode()); // halbtransparenter Overlay-Modus (Phase 5)
    QVERIFY(overlay->testAttribute(Qt::WA_TranslucentBackground)); // Phase 6 AG2: Bilddaten sichtbar
    QVERIFY(overlay->isHidden());      // Default an/aus = aus
    QVERIFY(!overlay->logScale());      // Default linear

    // an/aus-Schalter: Menü Information → Histogramm (checkable)
    QMenu *infoMenu = nullptr;
    const auto menus = w.menuBar()->findChildren<QMenu *>();
    for (QMenu *menu : menus) {
        if (menu->title() == QStringLiteral("Information"))
            infoMenu = menu;
    }
    QVERIFY2(infoMenu != nullptr, "Information-Menü fehlt");
    QAction *toggle = nullptr;
    for (QAction *a : infoMenu->actions()) {
        if (a->text().contains(QStringLiteral("Histogramm")))
            toggle = a;
    }
    QVERIFY2(toggle != nullptr && toggle->isCheckable(), "Information → Histogramm (checkable) fehlt");
    toggle->trigger();
    QVERIFY(!overlay->isHidden()); // Overlay sichtbar nach an/aus
    QTest::qWait(400);             // Debounce 300 ms abwarten
    QCOMPARE(overlay->channelMask(), 0x7); // RGB: alle drei Kanäle

    // Phase 6 AG2 (User-Entscheid: erster Ansatz): Overlay ist Kind der ScrollArea,
    // unten verankert, Hintergrund halbtransparent (Alpha < 255 im gerenderten Widget).
    QScrollArea *sa = w.findChild<QScrollArea *>(QStringLiteral("imageScrollArea"));
    QVERIFY(sa != nullptr);
    QCOMPARE(overlay->parentWidget(), sa);
    QCOMPARE(overlay->y() + overlay->height(), sa->height()); // unten verankert
    const QImage grabbed = overlay->grab().toImage().convertToFormat(QImage::Format_ARGB32);
    QVERIFY(!grabbed.isNull());
    QVERIFY(qAlpha(grabbed.pixel(2, 2)) < 255); // Hintergrund halbtransparent

    // Overlay folgt der Anzeige-Umschaltung Strg+2 ( Kanal R )
    QWidget *focusTarget = w.focusWidget() ? w.focusWidget() : static_cast<QWidget *>(&w);
    QTest::keyClick(focusTarget, Qt::Key_2, Qt::ControlModifier);
    QTest::qWait(400);
    QCOMPARE(overlay->channelMask(), 0x1); // nur R

    // Einstellungen → Overlay → Histogramm: Defaults aus/linear, log10 umstellbar
    QMenu *settingsMenu = nullptr;
    for (QMenu *menu : menus) {
        if (menu->title() == QStringLiteral("Einstellungen") || menu->title() == QStringLiteral("Settings"))
            settingsMenu = menu;
    }
    QVERIFY2(settingsMenu != nullptr, "Einstellungen-Menü fehlt");
    QMenu *overlayMenu = nullptr;
    for (QMenu *menu : settingsMenu->findChildren<QMenu *>()) {
        if (menu->title().contains(QStringLiteral("Overlay")))
            overlayMenu = menu;
    }
    QVERIFY2(overlayMenu != nullptr, "Einstellungen → Overlay fehlt");
    const auto checks = overlayMenu->findChildren<QCheckBox *>();
    QCOMPARE(checks.size(), 2); // an/aus + log10
    QCOMPARE(checks.at(0)->isChecked(), true);  // an/aus wurde über Information eingeschaltet
    QCOMPARE(checks.at(1)->isChecked(), false); // log10 Default linear
    checks.at(1)->setChecked(true);              // log10 aktivieren (persistiert QSettings)
    QVERIFY(overlay->logScale());

    // Persistenz: Defaults ins Test-Settings zurücksetzen
    QSettings settings;
    settings.setValue(QStringLiteral("overlay/histogramVisible"), false);
    settings.setValue(QStringLiteral("overlay/histogramLog10"), false);
}

QTEST_MAIN(TestMainWindow)
#include "tst_mainwindow.moc"
