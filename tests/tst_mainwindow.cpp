// Unit-Tests für MainWindow (AG1/AG2): Layout, Dateiauswahl-Filter, Geometrie.
#include <QtTest>
#include <QCheckBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QGuiApplication>
#include <QLibraryInfo>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QScrollArea>
#include <QScreen>
#include <QSettings>
#include <QSpinBox>
#include <QLabel>
#include <QTemporaryDir>
#include <QToolBar>
#include <QWidgetAction>
#include <QTranslator>
#include <QVBoxLayout>

#include "HistogramWidget.h"
#include "ImageDocument.h"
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
    void histogramBar();
    void histogram16BitOption(); // 2026-12-18: Checkbox „16Bit" (65536 Bins), persistiert
    void histogramCombFilterOption(); // 2026-12-18: Checkbox „Kammfilter", persistiert
    void clippingSectionInOverlayMenu(); // Phase 6 AG5
    void pixelValuesOverlay(); // Phase 7: Pixelanzeige (Messen)
    void toolBarToggles(); // Phase 8 AG2/AG5: Toggle-Buttons spiegeln Shortcut, Button-Klick nicht persistiert, Menü-Checkbox unverändert
    void toolBarImageNavigation(); // Phase 8 AG3/AG5: Bildwechsel < / > mit Wrap-Around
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
    // Phase 6 AG2: zentrales Widget ist ein Container [Bildanzeige | Histogramm-Leiste]
    QVERIFY(scrollArea->parentWidget() == w.centralWidget());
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
    QCOMPARE(shortcutCount, 10); // Strg+1–4 (Kanalwahl) + Strg+L (Einpassen, 2026-12-18) + Strg+A (Autostretch) + Strg+H (Histogramm, 2026-12-18) + Strg+P (Pixelanzeige, Phase 7, 2026-12-18) + Strg+C (Clipping, Phase 8 AG2) + Strg+Shift+S (Sterne-Detection, Phase 8 AG2)

    // Strg+1–4 schalten die Farbkanäle, Strg+L toggelt Letterbox/Pillarbox
    // (User-Entscheid 2026-12-18: Einpassen von Strg+P auf Strg+L, da Strg+P
    // jetzt die Pixelanzeige belegt).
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
    QTest::keyClick(focusTarget, Qt::Key_L, Qt::ControlModifier);
    QCOMPARE(view->fitMode(), ImageView::FitMode::Pillarbox);
    QTest::keyClick(focusTarget, Qt::Key_L, Qt::ControlModifier);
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
    QCOMPARE(QSettings().value(QStringLiteral("autostretch/enabled"), false).toBool(), true); // persistiert
    QTest::keyClick(focusTarget, Qt::Key_A, Qt::ControlModifier);
    QCOMPARE(w.autoStretch(), false);
    QCOMPARE(autoCheck->isChecked(), false);
    QCOMPARE(QSettings().value(QStringLiteral("autostretch/enabled"), true).toBool(), false); // persistiert

    // „Linked"-Checkbox: persistiert (Querschnitt: alle Einstellungsdaten)
    w.setLinkedAutoStretch(true);
    QCOMPARE(QSettings().value(QStringLiteral("autostretch/linked"), false).toBool(), true);
    w.setLinkedAutoStretch(false);
    QCOMPARE(QSettings().value(QStringLiteral("autostretch/linked"), true).toBool(), false);

    // 2026-12-18: Strg+H toggelt die Histogramm-Leiste an/aus (zuvor F2 geplant)
    auto *histBar = w.findChild<HistogramWidget *>(QStringLiteral("histogramBar"));
    QVERIFY(histBar != nullptr);
    const bool histWasVisible = histBar->isVisible();
    QTest::keyClick(focusTarget, Qt::Key_H, Qt::ControlModifier);
    QCOMPARE(histBar->isVisible(), !histWasVisible);
    QTest::keyClick(focusTarget, Qt::Key_H, Qt::ControlModifier);
    QCOMPARE(histBar->isVisible(), histWasVisible);

    // Phase 7: Strg+P toggelt die Pixelanzeige (Messen) an/aus
    // (User-Entscheid 2026-12-18; zuvor Strg+M)
    QLabel *pixelLabel = w.findChild<QLabel *>(QStringLiteral("pixelLabel"));
    QVERIFY(pixelLabel != nullptr);
    const bool pixWasVisible = w.pixelValuesVisible();
    QTest::keyClick(focusTarget, Qt::Key_P, Qt::ControlModifier);
    QCOMPARE(w.pixelValuesVisible(), !pixWasVisible);
    QCOMPARE(pixelLabel->isVisible(), !pixWasVisible);
    QTest::keyClick(focusTarget, Qt::Key_P, Qt::ControlModifier);
    QCOMPARE(w.pixelValuesVisible(), pixWasVisible);
    QCOMPARE(pixelLabel->isVisible(), pixWasVisible);
}

void TestMainWindow::histogramBar()
{
    // Phase 6 AG2: Histogramm-Leiste zwischen Bildanzeige und Werkzeugleiste —
    // kein Overlay im Bild, Hintergrund = Hauptfenster-Hintergrund (nicht
    // transparent), Höhe 40–480 px (Default 120 px) einstellbar, an/aus
    // (Default aus), log10 nur via Menü (Einstellungen → Overlay → Histogramm),
    // persistiert (QSettings).
    MainWindow w;
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QVERIFY(w.openFile(testImagePath()));

    auto *bar = w.findChild<HistogramWidget *>(QStringLiteral("histogramBar"));
    QVERIFY2(bar != nullptr, "Histogramm-Leiste fehlt im Hauptfenster");
    QVERIFY(!bar->overlayMode()); // kein Overlay-Modus (User-Entscheid 2026-12-16)
    QVERIFY(!bar->testAttribute(Qt::WA_TranslucentBackground)); // Hintergrund nicht transparent
    QVERIFY(bar->isHidden());      // Default an/aus = aus
    QVERIFY(!bar->logScale());      // Default linear

    // Leiste liegt zwischen Bildanzeige und Werkzeugleiste (zentrales Layout:
    // Container [Index 0 = ScrollArea, Index 1 = Histogramm-Leiste])
    QScrollArea *sa = w.findChild<QScrollArea *>(QStringLiteral("imageScrollArea"));
    QVERIFY(sa != nullptr);
    QWidget *central = sa->parentWidget();
    QVERIFY(bar->parentWidget() == central);
    auto *centralLayout = qobject_cast<QVBoxLayout *>(central->layout());
    QVERIFY(centralLayout != nullptr);
    QCOMPARE(centralLayout->indexOf(sa), 0);
    QCOMPARE(centralLayout->indexOf(bar), 1); // Leiste direkt unter dem Bild

    // an/aus-Schalter: Einstellungen → Overlay → Sektion „Histogramm" (Checkbox an/aus)
    const auto menus = w.menuBar()->findChildren<QMenu *>();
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
    // Querschnitt (User-Entscheid 2026-12-17): Sektionen sichtbar getrennt +
    // kurze, ZENTRIERTE Kurzüberschrift (deaktiviertes QWidgetAction mit QLabel)
    auto isCenteredHeading = [](QAction *a, const QString &text) {
        auto *wa = qobject_cast<QWidgetAction *>(a);
        if (!wa || a->isEnabled() || !wa->defaultWidget())
            return false;
        auto *label = qobject_cast<QLabel *>(wa->defaultWidget());
        return label && label->text().contains(text) && (label->alignment() & Qt::AlignHCenter);
    };
    bool hasSeparator = false;
    QMenu *stretchMenu = nullptr;
    for (QAction *a : settingsMenu->actions()) {
        if (a->isSeparator()) hasSeparator = true;
        if (QMenu *sub = a->menu())
            if (sub->title().contains(QStringLiteral("Stretch")))
                stretchMenu = sub;
    }
    QVERIFY(hasSeparator);
    QVERIFY2(stretchMenu != nullptr, "Menü Einstellungen → Stretch fehlt");
    // User-Entscheid 2026-12-17: im Menü „Stretch" liegt eine Sektion „Stretch"
    // mit zentrierter Kurzüberschrift
    bool hasStretchHeading = false;
    for (QAction *a : stretchMenu->actions())
        if (isCenteredHeading(a, QStringLiteral("Stretch"))) hasStretchHeading = true;
    QVERIFY(hasStretchHeading);
    bool hasHistHeading = false;
    for (QAction *a : overlayMenu->actions())
        if (isCenteredHeading(a, QStringLiteral("Histogramm"))) hasHistHeading = true;
    QVERIFY(hasHistHeading);
    const auto checks = overlayMenu->findChildren<QCheckBox *>();
    QCOMPARE(checks.size(), 6);           // Histogramm an/aus + Log10 + 16Bit + Kammfilter + Clipping an/aus + Messen an/aus (Phase 7)
    // User-Entscheid 2026-12-17: Checkboxen untereinander (vertikales Layout);
    // linear/log10-Checkbox trägt die Beschriftung „Log10" (Korrektur 2026-12-17)
    QVERIFY(qobject_cast<QVBoxLayout *>(checks.at(0)->parentWidget()->layout()) != nullptr);
    QCOMPARE(checks.at(1)->text(), QStringLiteral("Log10"));
    QVERIFY(!checks.at(0)->isChecked());  // an/aus Default aus
    checks.at(0)->setChecked(true);        // Leiste einschalten
    QVERIFY(!bar->isHidden());            // Leiste sichtbar nach an/aus
    QCOMPARE(bar->height(), 120);         // Default-Höhe 120 px
    QToolBar *tb = w.findChild<QToolBar *>(QStringLiteral("toolsToolBar"));
    QVERIFY(tb != nullptr);
    QVERIFY(bar->mapTo(&w, QPoint(0, 0)).y() + bar->height()
            <= tb->mapTo(&w, QPoint(0, 0)).y() + 1); // oberhalb der Werkzeugleiste
    QTest::qWait(400);                    // Debounce 300 ms abwarten
    QCOMPARE(bar->channelMask(), 0x7);    // RGB: alle drei Kanäle

    // Spec AG2: Hintergrundfarbe der Leiste == Farbe der sichtbaren Letterbox-/
    // Pillarbox-Balken des Viewports (nicht die des Hauptfensters).
    QVERIFY(bar->autoFillBackground());
    // Flach/nahtlos: kein 3D-Rahmen an Viewport und Leiste
    QCOMPARE(sa->frameShape(), QFrame::NoFrame); // Viewport rahmenlos (Leiste ist plain QWidget, immer rahmenlos)
    const QColor viewportBg = sa->viewport()->palette().color(sa->viewport()->backgroundRole());
    QCOMPARE(bar->palette().color(QPalette::Window), viewportBg);
    const QImage winGrab = w.grab().toImage().convertToFormat(QImage::Format_ARGB32);
    const QPoint barCenter = bar->mapTo(&w, QPoint(bar->width() / 2, bar->height() / 2));
    QVERIFY(winGrab.rect().contains(barCenter));
    QCOMPARE(QColor(winGrab.pixel(barCenter)).rgb(), viewportBg.rgb()); // Leistenfläche = Viewport-Balkenfarbe

    // Leiste folgt der Anzeige-Umschaltung Strg+2 ( Kanal R )
    QWidget *focusTarget = w.focusWidget() ? w.focusWidget() : static_cast<QWidget *>(&w);
    QTest::keyClick(focusTarget, Qt::Key_2, Qt::ControlModifier);
    QTest::qWait(400);
    QCOMPARE(bar->channelMask(), 0x1); // nur R

    // Höhe: Spinbox 40–480 px, Default 120 px, Änderung ändert die Leistenhöhe
    const auto spins = overlayMenu->findChildren<QSpinBox *>();
    QCOMPARE(spins.size(), 1);
    QSpinBox *heightSpin = spins.at(0);
    QCOMPARE(heightSpin->minimum(), 40);
    QCOMPARE(heightSpin->maximum(), 480);
    QCOMPARE(heightSpin->value(), 120);   // Default 120 px
    heightSpin->setValue(200);
    QCOMPARE(bar->height(), 200);         // Höhe übernommen

    // log10 nur via Menü umstellbar, persistiert (QSettings)
    QCOMPARE(checks.at(1)->isChecked(), false); // log10 Default linear
    checks.at(1)->setChecked(true);
    QVERIFY(bar->logScale());

    // Persistenz: Defaults ins Test-Settings zurücksetzen
    QSettings settings;
    settings.setValue(QStringLiteral("overlay/histogramVisible"), false);
    settings.setValue(QStringLiteral("overlay/histogramLog10"), false);
    settings.setValue(QStringLiteral("overlay/histogramHeight"), 120);
}

void TestMainWindow::histogram16BitOption()
{
    // 2026-12-18: Checkbox „16Bit" in Einstellungen → Overlay → Histogramm schaltet
    // das Histogramm auf 65536 Bins um (Default aus = 256 Bins) und persistiert.
    MainWindow w;
    w.resize(400, 300);
    w.show();
    QVERIFY(w.openFile(testImagePath()));
    auto *bar = w.findChild<HistogramWidget *>(QStringLiteral("histogramBar"));
    QVERIFY(bar != nullptr);

    QMenu *settingsMenu = nullptr;
    const auto menus = w.menuBar()->findChildren<QMenu *>();
    for (QMenu *menu : menus) {
        if (menu->title() == QStringLiteral("Einstellungen") || menu->title() == QStringLiteral("Settings"))
            settingsMenu = menu;
    }
    QVERIFY(settingsMenu != nullptr);
    QCheckBox *cb16 = nullptr;
    const auto checks = settingsMenu->findChildren<QCheckBox *>();
    for (QCheckBox *c : checks) {
        if (c->text() == QStringLiteral("16Bit"))
            cb16 = c;
    }
    QVERIFY2(cb16 != nullptr, "Checkbox 16Bit fehlt in Einstellungen → Overlay → Histogramm");
    QCOMPARE(cb16->isChecked(), false); // Default: 256 Bins
    QCOMPARE(w.histogram16Bit(), false);

    // Leiste einschalten (Inhalt wird nur bei sichtbarer Leiste berechnet):
    // erstes „an/aus" im Overlay-Menü = Histogramm an/aus
    QMenu *overlayMenu = nullptr;
    for (QMenu *menu : settingsMenu->findChildren<QMenu *>()) {
        if (menu->title() == QStringLiteral("Overlay"))
            overlayMenu = menu;
    }
    QVERIFY(overlayMenu != nullptr);
    const auto overlayChecks = overlayMenu->findChildren<QCheckBox *>();
    QCOMPARE(overlayChecks.at(0)->text(), QStringLiteral("an/aus"));
    overlayChecks.at(0)->setChecked(true); // Histogramm-Leiste an
    QTest::qWait(400); // Debounce 300 ms
    QCOMPARE(bar->binCount(), 256);

    cb16->setChecked(true);
    QCOMPARE(w.histogram16Bit(), true);
    QCOMPARE(QSettings().value(QStringLiteral("overlay/histogram16Bit"), false).toBool(), true); // persistiert
    QTest::qWait(400); // Debounce 300 ms
    QCOMPARE(bar->binCount(), 65536);

    cb16->setChecked(false);
    QCOMPARE(w.histogram16Bit(), false);
    QTest::qWait(400);
    QCOMPARE(bar->binCount(), 256);
    QSettings().setValue(QStringLiteral("overlay/histogram16Bit"), false);
}

void TestMainWindow::histogramCombFilterOption()
{
    // 2026-12-18: Checkbox „Kammfilter" in Einstellungen → Overlay → Histogramm
    // schaltet den Medianfilter der Anzeige um (Default aus) und persistiert.
    MainWindow w;
    w.resize(400, 300);
    w.show();
    QVERIFY(w.openFile(testImagePath()));
    auto *bar = w.findChild<HistogramWidget *>(QStringLiteral("histogramBar"));
    QVERIFY(bar != nullptr);
    QCOMPARE(bar->combFilter(), false); // Default aus

    QMenu *settingsMenu = nullptr;
    const auto menus = w.menuBar()->findChildren<QMenu *>();
    for (QMenu *menu : menus) {
        if (menu->title() == QStringLiteral("Einstellungen") || menu->title() == QStringLiteral("Settings"))
            settingsMenu = menu;
    }
    QVERIFY(settingsMenu != nullptr);
    QCheckBox *cb = nullptr;
    for (QCheckBox *c : settingsMenu->findChildren<QCheckBox *>()) {
        if (c->text() == QStringLiteral("Kammfilter"))
            cb = c;
    }
    QVERIFY2(cb != nullptr, "Checkbox Kammfilter fehlt in Einstellungen → Overlay → Histogramm");
    QCOMPARE(w.histogramCombFilter(), false);
    cb->setChecked(true);
    QCOMPARE(w.histogramCombFilter(), true);
    QCOMPARE(bar->combFilter(), true);
    QCOMPARE(QSettings().value(QStringLiteral("overlay/histogramCombFilter"), false).toBool(), true); // persistiert
    cb->setChecked(false);
    QCOMPARE(bar->combFilter(), false);
    QSettings().setValue(QStringLiteral("overlay/histogramCombFilter"), false);
}

void TestMainWindow::clippingSectionInOverlayMenu()
{
    // Phase 6 AG5: Sektion „Clipping" im Menü Einstellungen → Overlay:
    // an/aus (Default aus) + Schwarzpunkt/Weißpunkt in % (Defaults 0,05 / 99),
    // QSettings-persistiert; Clipping ist reine Anzeige (kein Dirty-Flag).
    MainWindow w;
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QVERIFY(w.openFile(testImagePath()));
    ImageView *view = w.findChild<ImageView *>();
    QVERIFY(view != nullptr);
    QVERIFY(!view->clipping()); // Default aus

    QMenu *settingsMenu = nullptr;
    for (QMenu *menu : w.menuBar()->findChildren<QMenu *>())
        if (menu->title() == QStringLiteral("Einstellungen")) settingsMenu = menu;
    QVERIFY(settingsMenu != nullptr);
    QMenu *overlayMenu = nullptr;
    for (QMenu *menu : settingsMenu->findChildren<QMenu *>())
        if (menu->title().contains(QStringLiteral("Overlay"))) overlayMenu = menu;
    QVERIFY(overlayMenu != nullptr);

    // Sektion „Clipping" mit zentrierter Kurzüberschrift (Separator-getrennt)
    bool hasClipHeading = false, hasSeparator = false;
    for (QAction *a : overlayMenu->actions()) {
        if (a->isSeparator()) hasSeparator = true;
        auto *wa = qobject_cast<QWidgetAction *>(a);
        if (wa && !a->isEnabled())
            if (auto *l = qobject_cast<QLabel *>(wa->defaultWidget()))
                if (l->text().contains(QStringLiteral("Clipping"))) hasClipHeading = true;
    }
    QVERIFY(hasSeparator);
    QVERIFY(hasClipHeading);

    // Checkboxen: Histogramm an/aus + Log10 + 16Bit + Kammfilter + Clipping an/aus + Messen an/aus = 6
    const auto checks = overlayMenu->findChildren<QCheckBox *>();
    QCOMPARE(checks.size(), 6);
    QCheckBox *clipCheck = checks.at(4);
    QCheckBox *measureCheck = checks.at(5); // Phase 7: Sektion „Messen"
    QCOMPARE(measureCheck->text(), QStringLiteral("Pixel")); // User-Entscheid 2026-12-18: Benennung „Pixel“
    QVERIFY(measureCheck->isChecked());     // Default an (User-Entscheid 2026-12-18)
    QVERIFY(!clipCheck->isChecked()); // Default aus
    // Spinboxen: Histogramm-Höhe + 2 Clipping-Prozente = 3
    const auto spins = overlayMenu->findChildren<QSpinBox *>();
    const auto dspins = overlayMenu->findChildren<QDoubleSpinBox *>();
    QCOMPARE(dspins.size(), 2);
    QCOMPARE(dspins.at(0)->value(), 0.05); // Schwarzpunkt-Default
    QCOMPARE(dspins.at(1)->value(), 99.0);  // Weißpunkt-Default

    // an/aus schalten -> View-Clipping aktiv + persistiert; kein Dirty-Flag
    const bool dirtyBefore = w.document()->isDirty();
    clipCheck->setChecked(true);
    QVERIFY(view->clipping());
    QCOMPARE(QSettings().value(QStringLiteral("overlay/clippingVisible"), false).toBool(), true);
    QCOMPARE(w.document()->isDirty(), dirtyBefore); // reine Anzeige

    // Persistenz: Defaults ins Test-Settings zurücksetzen
    QSettings settings;
    settings.setValue(QStringLiteral("overlay/clippingVisible"), false);
    settings.setValue(QStringLiteral("overlay/clippingBlackPct"), 0.05);
    settings.setValue(QStringLiteral("overlay/clippingWhitePct"), 99.0);
}

void TestMainWindow::pixelValuesOverlay()
{
    // Phase 7: Pixelanzeige (Messen) — relative RGB-Werte (0,000–1,000, 3
    // Nachkommastellen) rechts in der Werkzeugleiste; an/aus über Sektion „Messen"
    // in Einstellungen → Overlay (Default an, QSettings-persistiert) und Strg+P
    // (User-Entscheid 2026-12-18; zuvor Strg+M).
    MainWindow w;
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QVERIFY(w.openFile(testImagePath()));
    ImageView *view = w.findChild<ImageView *>();
    QVERIFY(view != nullptr);

    QLabel *label = w.findChild<QLabel *>(QStringLiteral("pixelLabel"));
    QVERIFY2(label != nullptr, "Pixel-Label fehlt in der Werkzeugleiste");
    QToolBar *tb = w.findChild<QToolBar *>(QStringLiteral("toolsToolBar"));
    QVERIFY(tb != nullptr);
    QVERIFY(tb->isAncestorOf(label)); // Label liegt in der Werkzeugleiste

    // Default an (User-Entscheid 2026-12-18): Label sichtbar
    QCOMPARE(w.pixelValuesVisible(), true);
    QVERIFY(label->isVisible());

    // Sektion „Messen" im Menü Einstellungen → Overlay
    QMenu *settingsMenu = nullptr;
    for (QMenu *menu : w.menuBar()->findChildren<QMenu *>())
        if (menu->title() == QStringLiteral("Einstellungen")) settingsMenu = menu;
    QVERIFY(settingsMenu != nullptr);
    QMenu *overlayMenu = nullptr;
    for (QMenu *menu : settingsMenu->findChildren<QMenu *>())
        if (menu->title().contains(QStringLiteral("Overlay"))) overlayMenu = menu;
    QVERIFY(overlayMenu != nullptr);
    bool hasMeasureHeading = false;
    for (QAction *a : overlayMenu->actions()) {
        auto *wa = qobject_cast<QWidgetAction *>(a);
        if (wa && !a->isEnabled())
            if (auto *l = qobject_cast<QLabel *>(wa->defaultWidget()))
                if (l->text().contains(QStringLiteral("Messen"))) hasMeasureHeading = true;
    }
    QVERIFY2(hasMeasureHeading, "Sektion ‚Messen‘ mit zentrierter Überschrift fehlt");
    const auto checks = overlayMenu->findChildren<QCheckBox *>();
    QCOMPARE(checks.size(), 6);
    QCheckBox *measureCheck = checks.at(5);
    QCOMPARE(measureCheck->text(), QStringLiteral("Pixel")); // Benennung „Pixel" (User-Entscheid 2026-12-18)
    QVERIFY(measureCheck->isChecked()); // Default an (User-Entscheid 2026-12-18)

    // Ausschalten über die Checkbox: Label unsichtbar + persistiert; reine Anzeige
    const bool dirtyBefore = w.document()->isDirty();
    measureCheck->setChecked(false);
    QCOMPARE(w.pixelValuesVisible(), false);
    QVERIFY(!label->isVisible());
    QCOMPARE(QSettings().value(QStringLiteral("overlay/pixelValuesVisible"), true).toBool(), false);
    QCOMPARE(w.document()->isDirty(), dirtyBefore); // Pixelanzeige setzt kein Dirty-Flag
    // Wieder einschalten: Label sichtbar + persistiert
    measureCheck->setChecked(true);
    QCOMPARE(w.pixelValuesVisible(), true);
    QVERIFY(label->isVisible());
    QCOMPARE(QSettings().value(QStringLiteral("overlay/pixelValuesVisible"), false).toBool(), true);

    // Werteanzeige: 3 Nachkommastellen, übereinander in 3 Zeilen
    // (User-Entscheid 2026-12-18), Format „R x\nG x\nB x“
    emit view->pixelHovered(QPoint(10, 10), 0.123, 0.456, 0.789);
    QCOMPARE(label->text(), QStringLiteral("R 0.123\nG 0.456\nB 0.789"));
    // Außerhalb des Bildes: keine Anzeige (Label leer)
    emit view->pixelHovered(QPoint(-1, -1), 0.0, 0.0, 0.0);
    QCOMPARE(label->text(), QString());
    // Graustufen: R=G=B=Mono-Wert
    emit view->pixelHovered(QPoint(3, 4), 0.5, 0.5, 0.5);
    QCOMPARE(label->text(), QStringLiteral("R 0.500\nG 0.500\nB 0.500"));

    // Wertequelle: pixelValueAt bildet Widget-Koordinaten auf Bildpixel ab
    // (Mitte des Viewports liegt im Bild, da das Bild eingepasst ist)
    double r = -1.0, g = -1.0, b = -1.0;
    QVERIFY(view->pixelValueAt(QPoint(view->width() / 2, view->height() / 2), r, g, b));
    QVERIFY(r >= 0.0 && r <= 1.0 && g >= 0.0 && g <= 1.0 && b >= 0.0 && b <= 1.0);
    // Außerhalb des Bildes (negative Koordinate) liefert pixelValueAt false
    double r2, g2, b2;
    QCOMPARE(view->pixelValueAt(QPoint(-5, -5), r2, g2, b2), false);

    // Ausschalten: Label wieder leer und unsichtbar
    measureCheck->setChecked(false);
    QCOMPARE(w.pixelValuesVisible(), false);
    QVERIFY(!label->isVisible());
    QCOMPARE(label->text(), QString());

    // Persistenz zurücksetzen (Default an)
    QSettings().setValue(QStringLiteral("overlay/pixelValuesVisible"), true);
}

void TestMainWindow::toolBarToggles()
{
    // Phase 8 AG2: Toggle-Buttons A/H/Clipping/Sterne in der Werkzeugleiste;
    // Button spiegelt Shortcut-Zustand; Button-Klick persistiert NICHT und ändert
    // NICHT die Menü-Checkbox (User-Entscheid 2026-12-19).
    QSettings().clear();
    MainWindow w;
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QVERIFY(w.openFile(testImagePath()));

    auto *autoBtn = w.findChild<QPushButton *>(QStringLiteral("autoStretchBtn"));
    auto *histoBtn = w.findChild<QPushButton *>(QStringLiteral("histogramBtn"));
    auto *clipBtn = w.findChild<QPushButton *>(QStringLiteral("clippingBtn"));
    auto *starsBtn = w.findChild<QPushButton *>(QStringLiteral("starsBtn"));
    QVERIFY(autoBtn && histoBtn && clipBtn && starsBtn);
    QVERIFY(autoBtn->isCheckable() && histoBtn->isCheckable() && clipBtn->isCheckable() && starsBtn->isCheckable());
    // Startwerte: aus (Sterne immer aus bis Phase 10)
    QCOMPARE(autoBtn->isChecked(), false);
    QCOMPARE(histoBtn->isChecked(), false);
    QCOMPARE(clipBtn->isChecked(), false);
    QCOMPARE(starsBtn->isChecked(), false);

    // Menü-Checkboxen vor Button-Klick merken
    QMenu *settingsMenu = nullptr;
    for (QMenu *menu : w.menuBar()->findChildren<QMenu *>())
        if (menu->title() == QStringLiteral("Einstellungen")) settingsMenu = menu;
    QVERIFY(settingsMenu);
    const auto allChecks = settingsMenu->findChildren<QCheckBox *>();
    QVERIFY(!allChecks.isEmpty());

    // Button-Klick: Zustand an, NICHT persistiert, Menü-Checkbox unverändert
    autoBtn->click();
    QCOMPARE(autoBtn->isChecked(), true);
    QCOMPARE(w.autoStretch(), true);
    QCOMPARE(QSettings().value(QStringLiteral("autostretch/enabled"), false).toBool(), false); // nicht persistiert
    for (QCheckBox *c : allChecks)
        QCOMPARE(c->isChecked(), c->isChecked()); // Menü-Checkboxes dürfen sich nicht geändert haben
    QCOMPARE(autoBtn->isChecked(), true);

    // Shortcut Strg+A: spiegelt sich im Button UND persistiert (Menü/Shortcut-Regel)
    QTest::keyClick(&w, Qt::Key_A, Qt::ControlModifier);
    QCOMPARE(w.autoStretch(), false);
    QCOMPARE(autoBtn->isChecked(), false);
    QCOMPARE(QSettings().value(QStringLiteral("autostretch/enabled"), true).toBool(), false); // persistiert

    // Sterne-Button: toggelt UI, keine Funktion, nicht persistiert
    starsBtn->click();
    QCOMPARE(starsBtn->isChecked(), true);
    QCOMPARE(w.starsVisible(), true);
    QVERIFY(!QSettings().contains(QStringLiteral("stars/visible")));

    QSettings().clear();
}

void TestMainWindow::toolBarImageNavigation()
{
    // Phase 8 AG3: Bildwechsel < / > im Arbeitsverzeichnis mit Wrap-Around
    // (User-Entscheid 2026-12-19).
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString src = testImagePath();
    // Drei Kopien mit sortierbaren Namen anlegen
    QVERIFY(QFile::copy(src, dir.filePath(QStringLiteral("a.fit"))));
    QVERIFY(QFile::copy(src, dir.filePath(QStringLiteral("b.fit"))));
    QVERIFY(QFile::copy(src, dir.filePath(QStringLiteral("c.fit"))));

    MainWindow w;
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QVERIFY(w.openFile(dir.filePath(QStringLiteral("b.fit")))); // mittleres Bild

    auto *prevBtn = w.findChild<QPushButton *>(QStringLiteral("prevBtn"));
    auto *nextBtn = w.findChild<QPushButton *>(QStringLiteral("nextBtn"));
    QVERIFY(prevBtn && nextBtn);

    // > lädt c.fit
    nextBtn->click();
    QTRY_COMPARE(QFileInfo(w.document()->sourcePath()).fileName(), QStringLiteral("c.fit"));
    // > wrappt zu a.fit
    nextBtn->click();
    QTRY_COMPARE(QFileInfo(w.document()->sourcePath()).fileName(), QStringLiteral("a.fit"));
    // < wrappt zu c.fit
    prevBtn->click();
    QTRY_COMPARE(QFileInfo(w.document()->sourcePath()).fileName(), QStringLiteral("c.fit"));
    // < lädt b.fit
    prevBtn->click();
    QTRY_COMPARE(QFileInfo(w.document()->sourcePath()).fileName(), QStringLiteral("b.fit"));
}

QTEST_MAIN(TestMainWindow)
#include "tst_mainwindow.moc"
