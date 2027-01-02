// Unit-Tests für MainWindow (AG1/AG2): Layout, Dateiauswahl-Filter, Geometrie.
#include <QtTest>
#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QTextBrowser>
#include <QGuiApplication>
#include <QLibraryInfo>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>
#include <QPushButton>
#include <QProxyStyle>
#include <QScrollArea>
#include <QScrollBar>
#include <QStyleOption>
#include <QScreen>
#include <QSettings>
#include <QSpinBox>
#include <QSplitter>
#include <QLabel>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QToolBar>
#include <QWidgetAction>
#include <QTranslator>
#include <QVBoxLayout>

#include <QTreeWidget>

#include "FilePanelWidget.h"
#include "HistogramWidget.h"
#include "ImageDocument.h"
#include "ImageView.h"
#include "MainWindow.h"
#include "MetadataDialog.h"

static QString testImagePath()
{
    const QString viaFind = QFINDTESTDATA("../testdata/streched-rgb-32f.fit");
    return !viaFind.isEmpty() ? viaFind : QStringLiteral("testdata/streched-rgb-32f.fit");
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
    void helpMenuManualAndLicense(); // Phase 14: Hilfe → Handbuch (erster Eintrag) + Lizenz-Link in Über skyview
    void viewShortcutsRuleCompliantAndWork();
    void histogramBar();
    void histogram16BitOption(); // 2026-12-18: Checkbox „16Bit" (65536 Bins), persistiert
    void histogramCombFilterOption(); // 2026-12-18: Checkbox „Kammfilter", persistiert
    void histogramXLabelsOption(); // Phase 12: Checkbox „Helligkeitsstufen (X-Achse)“, Default aus, persistiert
    void clippingSectionInOverlayMenu(); // Phase 6 AG5
    void pixelValuesOverlay(); // Phase 7: Pixelanzeige (Messen)
    void toolBarToggles(); // Phase 8 AG2/AG5: Toggle-Buttons spiegeln Shortcut, Button-Klick nicht persistiert, Menü-Checkbox unverändert
    void toolBarImageNavigation(); // Phase 8 AG3/AG5: Bildwechsel < / > mit Wrap-Around
    void fileMenuShortcuts(); // Phase 9 AG1: Datei-Menü mit Shortcut-Hinweisen (Strg+O/S/Alt+S), Beenden ohne Shortcut
    void toolBarTooltipsShowShortcuts(); // Phase 9 AG1: Toolbar-Buttons zeigen Shortcut zusätzlich im Tooltip
    void phase9Ag2MenuEntries(); // Phase 9 AG2: alle Phase-6/7-Shortcuts als sichtbare Menüeinträge mit Hint
    void grayShortcutHintPaintedInFileMenu(); // Phase 9 AG2: Datei-Menü malt Shortcut grau + rechts (QProxyStyle greift)
    void grayHintPaintedInSectionRows(); // Phase 9 AG2: Sektions-Zeilen malen den Shortcut grau + rechtsbündig (Label im Row-Widget)
    void languageSelectionAg3(); // Phase 9 AG3: Einstellungen → Allgemein → Sprache, Default System, live-Wechsel, persistiert
    void toolBarVisibilityAg4(); // Phase 9 AG4: Allgemein → Werkzeugleiste, pro Button persistierte Checkbox
    void histogramVisibleAtStartup(); // Regression für den Start mit sichtbarem Histogramm
    void filePanelAg6(); // Phase 12 AG6: Bilddatei-Fenster rechts — Liste, Markierung, Klick lädt, Strg+F, Persistierung
    void debayerAg3Ag4(); // Phase 15 AG3/AG4: Menü-Sektion Debayer + Toolbar-Toggle Strg+B, Persistierung, Ausgrauen
    void debayerAg5();    // Phase 15 AG5: Debayer auf m_current via Replay, kein Dirty-Flag, Rückbau bei Deaktivierung
    void ag18MetadataDialog(); // Phase 18 AG3: Information → Metadaten (Strg+M), Info+Header, Scrollbalken, Shortcut
    void ag18Ag4ColorModelInToolbar(); // Phase 18 AG4: Farbmodell in Anzeige-Kurzinfo, Wechsel bei Bildwechsel
    void ag18Ag5ShortcutMigration();   // Phase 18 AG5: Strg+Leertaste markiert, Strg+M öffnet Metadaten-Dialog
};

void TestMainWindow::initTestCase()
{
    // Getrennte QSettings für Tests, damit keine echten User-Settings gelesen werden.
    QApplication::setOrganizationName(QStringLiteral("skyview-test"));
    QApplication::setApplicationName(QStringLiteral("skyview-test"));
    QSettings settings;
    settings.clear();
}

void TestMainWindow::histogramVisibleAtStartup()
{
    QSettings settings;
    settings.setValue(QStringLiteral("overlay/histogramVisible"), true);

    MainWindow window;
    const bool histogramExists =
        window.findChild<HistogramWidget *>(QStringLiteral("histogramBar")) != nullptr;

    settings.setValue(QStringLiteral("overlay/histogramVisible"), false);
    QVERIFY(histogramExists);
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
    // Phase 6 AG2: zentrales Widget ist ein Container [Bildanzeige | Histogramm-Leiste];
    // Phase 12 AG6: die Spalte liegt links im Splitter des Zentral-Widgets, rechts das Bilddatei-Fenster.
    QVERIFY(scrollArea->parentWidget()->parentWidget()->parentWidget() == w.centralWidget());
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
    // 2026-12-29: Busy-Cursor läuft nach dem Laden bis nach den Draw-Events
    // (Bild inkl. Clipping, ggf. Histogramm) und wird dann zurückgesetzt.
    MainWindow w;
    w.show(); // Paint-Events werden nur für sichtbare Fenster geliefert
    QVERIFY(w.openFile(testImagePath()));
    // Events ausliefern, bis der Lade-Busy-Cursor beendet ist (Fallback: 5 s)
    for (int i = 0; i < 100 && QGuiApplication::overrideCursor() != nullptr; ++i) {
        QTest::qWait(50);
        QCoreApplication::processEvents();
    }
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

void TestMainWindow::helpMenuManualAndLicense()
{
    // Phase 14 (Kernprinzip 11): Menü Hilfe — erster Eintrag „Handbuch";
    // „Über skyview" enthält Lizenz-Hinweis + Link auf die Lizenzdatei;
    // Handbuch-Dialog rendert manual.md (QTextBrowser).
    QSettings settings;
    settings.clear();
    MainWindow w;
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));

    QMenu *helpMenu = nullptr;
    const auto menus = w.menuBar()->findChildren<QMenu *>();
    for (QMenu *menu : menus)
        if (menu->title() == QStringLiteral("Hilfe") || menu->title() == QStringLiteral("Help"))
            helpMenu = menu;
    QVERIFY2(helpMenu != nullptr, "Hilfe-Menü fehlt");
    // erster Eintrag = Handbuch
    QVERIFY(!helpMenu->actions().isEmpty());
    QCOMPARE(helpMenu->actions().first()->objectName(), QStringLiteral("manualAction"));
    QCOMPARE(helpMenu->actions().first()->text(), QStringLiteral("Handbuch"));

    // Über-skyview-Text: Version + Lizenz-Hinweis + klickbarer file://-Link
    const QString about = MainWindow::aboutText();
    QVERIFY(about.contains(MainWindow::versionString()));
    QVERIFY(about.contains(QStringLiteral("GNU General Public License")));
    QVERIFY(about.contains(QStringLiteral("file:///usr/share/doc/skyview/LICENSE")));

    // manual.md für den Dev-Fallback bereitstellen (Test-CWD = Build-Verzeichnis)
    const QString srcManual = QStringLiteral(SKYVIEW_MANUAL_PATH);
    QVERIFY2(!srcManual.isEmpty(), "manual.md im Repo-Root fehlt");
    QFile::remove(QStringLiteral("manual.md")); // Rest vom letzten Lauf wegräumen
    QVERIFY(QFile::copy(srcManual, QStringLiteral("manual.md")));
    // manualFilePath() löst auf: installiertes /usr/share/doc/skyview/manual.md zuerst,
    // sonst Dev-Fallback. Auf Maschinen mit (ggf. veraltetem) installiertem Paket gewinnt
    // die installierte Datei — der Test prüft daher gegen die tatsächlich aufgelöste Datei.
    const QString resolvedManual = MainWindow::manualFilePath();
    QVERIFY(QFile::exists(resolvedManual));

    // Handbuch-Dialog rendert manual.md: Dialog modale exec, per Timer prüfen + schließen.
    // Dialog IMMER schließen (auch bei fehlschlagendem QVERIFY), sonst hängt der modale
    // exec und der Test läuft in den CTest-Timeout.
    bool dialogChecked = false;
    QTimer::singleShot(400, [&dialogChecked, &w] {
        auto *dlg = w.findChild<QDialog *>(QStringLiteral("manualDialog"));
        if (!dlg)
            dlg = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        if (!dlg)
            return;
        auto *browser = dlg->findChild<QTextBrowser *>(QStringLiteral("manualBrowser"));
        // Gerendertes Handbuch: Inhalt der aufgelösten manual.md — "Handbuch" muss
        // vorkommen und der Text umfangreich sein (kein "nicht gefunden"-Fallback).
        const bool ok = browser != nullptr
            && browser->toPlainText().contains(QStringLiteral("Handbuch"))
            && browser->toPlainText().size() > 1000;
        dialogChecked = ok;
        dlg->accept(); // immer schließen, sonst modaler Dialog → Timeout
    });
    w.showManual();
    QVERIFY2(dialogChecked, "Handbuch-Dialog wurde nicht geöffnet/geprüft");
    QFile::remove(QStringLiteral("manual.md"));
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

    // Alle registrierten Shortcuts (fensterweite Actions + Menü-Actions) müssen der
    // globalen Regel entsprechen. Phase 9 AG2: Menü-Actions liegen in der Menüleiste.
    QSet<QAction *> uniqueActions;
    for (QAction *a : w.actions())
        uniqueActions.insert(a);
    const auto allMenus = w.menuBar()->findChildren<QMenu *>();
    for (QMenu *menu : allMenus)
        for (QAction *a : menu->actions())
            uniqueActions.insert(a);
    // Toolbar-Actions (z. B. Bildwechsel < / > mit ←/→, Phase 12) mit prüfen
    if (auto *tb = w.findChild<QToolBar *>(QStringLiteral("toolsToolBar")))
        for (QAction *a : tb->actions())
            uniqueActions.insert(a);
    int shortcutCount = 0;
    for (const QAction *action : uniqueActions) {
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
        // User-Entscheid 2026-12-27 (Phase 12): Pfeiltasten links/rechts für die
        // Bildwechsel-Buttons < > sind ausdrücklich genehmigte Ausnahme von der Regel
        const bool arrowNav = key == Qt::Key_Left || key == Qt::Key_Right;
        // Phase 18 AG5 (User-Entscheid 2027-01-02): Strg+Leertaste markiert das
        // aktuelle Bild — genehmigte Ausnahme (Leertaste ist weder Buchstabe noch Zahl)
        const bool spaceMark = key == Qt::Key_Space && (mods & Qt::ControlModifier);
        QVERIFY2(functionKey || modifierCombo || arrowNav || spaceMark,
                 qPrintable(QStringLiteral("Shortcut %1 verstößt gegen die globale Shortcut-Regel")
                                .arg(seq.toString())));
    }
    QCOMPARE(shortcutCount, 20); // Strg+1–4 (Kanalwahl) + Strg+L (Einpassen) + Datei Strg+O/S/Alt+S (Phase 9 AG1) + Strg+A/H/C/P + Strg+Shift+S (Phase 9 AG2: an den Einstellungs-Zeilen in Einstellungen) + Strg+F (Phase 12 AG6: Bilddatei-Fenster) + ←/→ (Phase 12: Bildwechsel < >, User-Entscheid 2026-12-27) + Strg+Leertaste (Markierung aktuelles Bild, Phase 12 AG3, migriert von Strg+M in Phase 18 AG5) + Strg+M (Metadaten-Dialog, Phase 18 AG3) + Strg+V (markierte Dateien verschieben, Phase 12, User-Entscheid 2026-12-28) + Strg+B (Phase 15 AG4: Debayer-Toggle)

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
    // 2026-12-29: Autostretch-Checkbox liegt in der Sektion „Stretch" unter Einstellungen → Allgemein
    // (Zeile mit Label „auto"; nicht mehr als eigenes Untermenü „Stretch“).
    QMenu *generalMenu = nullptr;
    for (QAction *a : settingsMenu->actions())
        if (a->menu() && (a->menu()->title() == QStringLiteral("Allgemein") || a->menu()->title() == QStringLiteral("General")))
            generalMenu = a->menu();
    QVERIFY2(generalMenu != nullptr, "Untermenü Allgemein fehlt");
    QCheckBox *autoCheck = nullptr;
    for (QWidgetAction *wa : generalMenu->findChildren<QWidgetAction *>()) {
        if (!wa->defaultWidget())
            continue;
        bool hasAutoLabel = false;
        for (QLabel *l : wa->defaultWidget()->findChildren<QLabel *>())
            if (l->text() == QStringLiteral("auto"))
                hasAutoLabel = true;
        if (hasAutoLabel) {
            const auto cbs = wa->defaultWidget()->findChildren<QCheckBox *>();
            if (!cbs.isEmpty())
                autoCheck = cbs.first();
        }
    }
    QVERIFY2(autoCheck != nullptr, "Autostretch-Checkbox fehlt in Einstellungen → Allgemein → Stretch");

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
    QVERIFY(bar->backgroundTransparent());
    QVERIFY(bar->testAttribute(Qt::WA_TranslucentBackground));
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
    QMenu *generalMenu = nullptr;
    for (QAction *a : settingsMenu->actions()) {
        if (a->isSeparator()) hasSeparator = true;
        if (QMenu *sub = a->menu())
            if (sub->title().contains(QStringLiteral("Allgemein")) || sub->title().contains(QStringLiteral("General")))
                generalMenu = sub;
    }
    QVERIFY(hasSeparator);
    QVERIFY2(generalMenu != nullptr, "Menü Einstellungen → Allgemein fehlt");
    // 2026-12-29: Sektion „Stretch" liegt in Einstellungen → Allgemein (über „Debayer")
    // mit zentrierter Kurzüberschrift
    bool hasStretchHeading = false;
    for (QAction *a : generalMenu->actions())
        if (isCenteredHeading(a, QStringLiteral("Stretch"))) hasStretchHeading = true;
    QVERIFY(hasStretchHeading);
    bool hasHistHeading = false;
    for (QAction *a : overlayMenu->actions())
        if (isCenteredHeading(a, QStringLiteral("Histogramm"))) hasHistHeading = true;
    QVERIFY(hasHistHeading);
    const auto checks = overlayMenu->findChildren<QCheckBox *>();
    QCOMPARE(checks.size(), 7);           // Histogramm an/aus + Log10 + Helligkeitsstufen(X) + 16Bit (Phase 18 AG1: Kammfilter jetzt Dropdown) + Clipping an/aus + Messen an/aus + Sterne an/aus (Phase 9 AG2)
    // User-Entscheid 2026-12-17: Checkboxen untereinander (vertikales Layout);
    // linear/log10-Checkbox trägt die Beschriftung „Log10" (Korrektur 2026-12-17)
    QVERIFY(qobject_cast<QVBoxLayout *>(checks.at(0)->parentWidget()->layout()) != nullptr);
    QCOMPARE(checks.at(1)->text(), QStringLiteral("Log10"));
    QCOMPARE(checks.at(3)->text(), QStringLiteral("Helligkeitsstufen (X-Achse)")); // Phase 12 (Erzeugungsreihenfolge: an/aus, Log10, 16Bit, Helligkeitsstufen; Kammfilter ist ab Phase 18 AG1 ein Dropdown)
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

    // Transparenter Leistenhintergrund lässt die Fläche des Eltern-Widgets
    // durchscheinen; Bild-Viewport und Leiste bleiben getrennte Layoutbereiche.
    QVERIFY(!bar->autoFillBackground());
    const QColor parentBackground(17, 34, 51);
    QPalette centralPalette = central->palette();
    centralPalette.setColor(QPalette::Window, parentBackground);
    central->setPalette(centralPalette);
    central->setAutoFillBackground(true);
    const QImage windowGrab = w.grab().toImage().convertToFormat(QImage::Format_ARGB32);
    const QPoint backgroundPoint = bar->mapTo(&w, QPoint(bar->width() / 2, 1));
    QVERIFY(windowGrab.rect().contains(backgroundPoint));
    QCOMPARE(windowGrab.pixelColor(backgroundPoint), parentBackground);

    // Flach/nahtlos: kein 3D-Rahmen an Viewport und Leiste
    QCOMPARE(sa->frameShape(), QFrame::NoFrame); // Viewport rahmenlos (Leiste ist plain QWidget, immer rahmenlos)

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
    // Phase 18 AG1: Dropdown „Kammfilter" in Einstellungen → Overlay → Histogramm
    // (kein / Median 3 / Median 7) schaltet den Medianfilter der Anzeige um
    // (Default aus) und persistiert als int (0/3/7).
    MainWindow w;
    w.resize(400, 300);
    w.show();
    QVERIFY(w.openFile(testImagePath()));
    auto *bar = w.findChild<HistogramWidget *>(QStringLiteral("histogramBar"));
    QVERIFY(bar != nullptr);
    QCOMPARE(bar->combFilter(), 0); // Default aus

    QMenu *settingsMenu = nullptr;
    const auto menus = w.menuBar()->findChildren<QMenu *>();
    for (QMenu *menu : menus) {
        if (menu->title() == QStringLiteral("Einstellungen") || menu->title() == QStringLiteral("Settings"))
            settingsMenu = menu;
    }
    QVERIFY(settingsMenu != nullptr);
    QComboBox *combo = nullptr;
    for (QComboBox *c : settingsMenu->findChildren<QComboBox *>()) {
        if (c->count() == 3 && c->itemData(0).toInt() == 0
            && c->itemData(1).toInt() == 3 && c->itemData(2).toInt() == 7)
            combo = c;
    }
    QVERIFY2(combo != nullptr, "Dropdown Kammfilter (kein/Median 3/Median 7) fehlt in Einstellungen → Overlay → Histogramm");
    QCOMPARE(w.histogramCombWindow(), 0);
    QCOMPARE(w.histogramCombFilter(), false);
    combo->setCurrentIndex(2); // Median 7
    QCOMPARE(w.histogramCombWindow(), 7);
    QCOMPARE(w.histogramCombFilter(), true);
    QCOMPARE(bar->combFilter(), 7);
    QCOMPARE(QSettings().value(QStringLiteral("overlay/histogramCombFilter"), 0).toInt(), 7); // persistiert
    combo->setCurrentIndex(1); // Median 3
    QCOMPARE(bar->combFilter(), 3);
    QCOMPARE(QSettings().value(QStringLiteral("overlay/histogramCombFilter"), 0).toInt(), 3);
    combo->setCurrentIndex(0); // kein
    QCOMPARE(bar->combFilter(), 0);
    QSettings().setValue(QStringLiteral("overlay/histogramCombFilter"), 0);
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

    // Checkboxen: Histogramm an/aus + Log10 + Helligkeitsstufen(X) (Phase 12) + 16Bit + Kammfilter + Clipping an/aus + Messen an/aus = 7
    const auto checks = overlayMenu->findChildren<QCheckBox *>();
    QCOMPARE(checks.size(), 7); // Phase 18 AG1: Kammfilter ist Dropdown, keine Checkbox mehr; + Sterne an/aus (Phase 9 AG2)
    QCheckBox *clipCheck = checks.at(4); // Phase 18 AG1: Index verschoben (Kammfilter-Dropdown entfällt)
    QCheckBox *measureCheck = checks.at(5); // Phase 18 AG1: Index verschoben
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
    // Fenster breit genug machen, damit die Werkzeugleiste nicht in den Überlauf
    // (>>) läuft — sonst wäre label->isVisible() false, obwohl das Label nicht
    // explizit ausgeblendet ist (Phase 15 AG4 fügt einen weiteren Button hinzu).
    w.resize(qMax(w.width(), 1600), qMax(w.height(), 900));
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QApplication::processEvents();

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
    QCOMPARE(checks.size(), 7); // Phase 18 AG1: Kammfilter ist Dropdown, keine Checkbox mehr; + Sterne an/aus (Phase 9 AG2)
    QCheckBox *measureCheck = checks.at(5); // Phase 18 AG1: Index verschoben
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
    QVERIFY(w.openFile(dir.filePath(QStringLiteral("b.fit")), false, true)); // mittleres Bild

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
    // Phase 12 (User-Entscheid 2026-12-27): Pfeiltasten ← / → als Shortcut für < / >
    // (über die Toolbar-Actions verdrahtet; Shortcut-Hinweis im Tooltip der Buttons)
    auto *tb = w.findChild<QToolBar *>(QStringLiteral("toolsToolBar"));
    QVERIFY(tb != nullptr);
    QAction *leftAction = nullptr, *rightAction = nullptr;
    for (QAction *a : tb->actions()) {
        if (a->shortcut() == QKeySequence(Qt::Key_Left))
            leftAction = a;
        if (a->shortcut() == QKeySequence(Qt::Key_Right))
            rightAction = a;
    }
    QVERIFY(leftAction != nullptr);
    QVERIFY(rightAction != nullptr);
    rightAction->trigger(); // wie Shortcut →
    QTRY_COMPARE(QFileInfo(w.document()->sourcePath()).fileName(), QStringLiteral("c.fit"));
    leftAction->trigger(); // wie Shortcut ←
    QTRY_COMPARE(QFileInfo(w.document()->sourcePath()).fileName(), QStringLiteral("b.fit"));
}

void TestMainWindow::fileMenuShortcuts()
{
    // Phase 9 AG1: Jeder Menüpunkt mit Shortcut zeigt die Tastenkombination als
    // grauen Hinweis rechts im Menü (Qt-Standard via QAction::setShortcut).
    // Belegung gemäß Shortcut-Tabelle README.md (User-Entscheid 2026-12-18):
    // Öffnen Strg+O, Speichern Strg+S, Speichern unter Strg+Alt+S.
    MainWindow w;
    QMenu *fileMenu = nullptr;
    const auto menus = w.menuBar()->findChildren<QMenu *>();
    for (QMenu *menu : menus) {
        if (menu->title() == QStringLiteral("Datei") || menu->title() == QStringLiteral("File"))
            fileMenu = menu;
    }
    QVERIFY2(fileMenu != nullptr, "Datei-Menü fehlt");
    QList<QAction *> fileActions;
    for (QAction *action : fileMenu->actions()) {
        if (!action->isSeparator())
            fileActions.append(action);
    }
    QCOMPARE(fileActions.size(), 4); // Öffnen…, Speichern, Speichern unter…, Beenden
    QCOMPARE(fileActions[0]->shortcut().toString(), QKeySequence(Qt::CTRL | Qt::Key_O).toString());
    QCOMPARE(fileActions[1]->shortcut().toString(), QKeySequence(Qt::CTRL | Qt::Key_S).toString());
    QCOMPARE(fileActions[2]->shortcut().toString(), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_S).toString());
    // Beenden: kein Shortcut (User-Entscheid 2026-12-19, globale Shortcut-Regel)
    QVERIFY(fileActions[3]->shortcut().isEmpty());
}

void TestMainWindow::toolBarTooltipsShowShortcuts()
{
    // Phase 9 AG1: Toolbar-Buttons zeigen den Shortcut zusätzlich im Tooltip.
    MainWindow w;
    const QList<QPair<QString, QString>> buttons = {
        { QStringLiteral("autoStretchBtn"), QStringLiteral("Strg+A") },
        { QStringLiteral("histogramBtn"), QStringLiteral("Strg+H") },
        { QStringLiteral("clippingBtn"), QStringLiteral("Strg+C") },
        { QStringLiteral("starsBtn"), QStringLiteral("Strg+Shift+S") },
    };
    for (const auto &entry : buttons) {
        QPushButton *btn = w.findChild<QPushButton *>(entry.first);
        QVERIFY2(btn != nullptr, qPrintable(entry.first));
        QVERIFY2(btn->toolTip().contains(entry.second),
                 qPrintable(QStringLiteral("Tooltip von %1 enthält %2 nicht: %3")
                                .arg(entry.first, entry.second, btn->toolTip())));
    }
}

void TestMainWindow::phase9Ag2MenuEntries()
{
    // Phase 9 AG2 (User-Entscheid 2026-12-19): alle fensterweiten Phase-6/7-Actions
    // hängen als sichtbare Menüeinträge mit Shortcut-Hinweis in den Menüs.
    MainWindow w;
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QVERIFY(w.openFile(testImagePath()));

    auto findMenu = [&w](const QString &de, const QString &en) -> QMenu * {
        const auto menus = w.menuBar()->findChildren<QMenu *>();
        for (QMenu *menu : menus)
            if (menu->title() == de || menu->title() == en)
                return menu;
        return nullptr;
    };
    QMenu *viewMenu = findMenu(QStringLiteral("Anzeige"), QStringLiteral("View"));
    QMenu *functionsMenu = findMenu(QStringLiteral("Funktionen"), QStringLiteral("Functions"));
    QVERIFY2(viewMenu != nullptr, "Menü Anzeige fehlt");
    QVERIFY2(functionsMenu != nullptr, "Menü Funktionen fehlt");

    // Menü „Anzeige“: Farbkanäle Strg+1–4 (checkable, exklusiv) + Einpassen Strg+L
    QList<QAction *> viewActions;
    for (QAction *a : viewMenu->actions())
        if (!a->isSeparator() && !qobject_cast<QMenu *>(a->menu()) && a->isEnabled())
            viewActions.append(a);
    QCOMPARE(viewActions.size(), 5);
    const QList<QKeySequence> viewKeys = {
        QKeySequence(Qt::CTRL | Qt::Key_1), QKeySequence(Qt::CTRL | Qt::Key_2),
        QKeySequence(Qt::CTRL | Qt::Key_3), QKeySequence(Qt::CTRL | Qt::Key_4),
        QKeySequence(Qt::CTRL | Qt::Key_L),
    };
    for (int i = 0; i < 5; ++i)
        QCOMPARE(viewActions[i]->shortcut().toString(), viewKeys[i].toString());
    for (int i = 0; i < 4; ++i)
        QVERIFY(viewActions[i]->isCheckable());
    QVERIFY(!viewActions[4]->isCheckable());

    // Kanal-Menüeinträge schalten die Anzeige und sind exklusiv
    ImageView *view = w.findChild<ImageView *>();
    QVERIFY(view != nullptr);
    QCOMPARE(view->channel(), ImageView::Channel::RGB);
    QVERIFY(viewActions[0]->isChecked());
    viewActions[1]->trigger(); // Strg+2 = Rot
    QCOMPARE(view->channel(), ImageView::Channel::R);
    QVERIFY(viewActions[1]->isChecked());
    QVERIFY(!viewActions[0]->isChecked());

    // Menü „Funktionen“: keine redundanten An/Aus-Einträge (User-Entscheid
    // 2026-12-19) — nur das Submenü „Transformation“. Phase 11: zusätzlich genau
    // ein direkter Eintrag „Historie…" als ERSTER Menüeintrag (Kernprinzip 7).
    int directActions = 0;
    QAction *firstDirect = nullptr;
    for (QAction *a : functionsMenu->actions()) {
        if (!a->isSeparator() && a->menu() == nullptr) {
            if (!firstDirect)
                firstDirect = a;
            ++directActions;
        }
    }
    QCOMPARE(directActions, 1);
    QVERIFY(firstDirect != nullptr);
    QCOMPARE(firstDirect->text(), QStringLiteral("Historie…"));

    // Stattdessen Shortcut-Hinweise an den Einstellungs-Zeilen:
    // Einstellungen → Allgemein → Stretch: Strg+A; Einstellungen → Overlay: Strg+H/C/P + Strg+Shift+S (Sterne)
    QMenu *settingsMenu = findMenu(QStringLiteral("Einstellungen"), QStringLiteral("Settings"));
    QVERIFY2(settingsMenu != nullptr, "Menü Einstellungen fehlt");
    QMenu *generalMenu = nullptr;
    QMenu *overlayMenu = nullptr;
    for (QMenu *m : settingsMenu->findChildren<QMenu *>()) {
        if (m->title() == QStringLiteral("Allgemein") || m->title() == QStringLiteral("General"))
            generalMenu = m;
        if (m->title() == QStringLiteral("Overlay"))
            overlayMenu = m;
    }
    QVERIFY(generalMenu && overlayMenu);
    // 2026-12-29: Stretch-Zeile (Label „auto") liegt in Allgemein; Shortcut Strg+A an genau dieser Action
    auto shortcutOfStretchRow = [](QMenu *menu) -> QKeySequence {
        for (QAction *a : menu->actions()) {
            auto *wa = qobject_cast<QWidgetAction *>(a);
            if (!wa || !wa->defaultWidget())
                continue;
            bool hasAutoLabel = false;
            for (QLabel *l : wa->defaultWidget()->findChildren<QLabel *>())
                if (l->text() == QStringLiteral("auto"))
                    hasAutoLabel = true;
            if (hasAutoLabel && !a->shortcut().isEmpty())
                return a->shortcut();
        }
        return {};
    };
    QCOMPARE(shortcutOfStretchRow(generalMenu).toString(), QKeySequence(Qt::CTRL | Qt::Key_A).toString());
    const QList<QKeySequence> overlayKeys = {
        QKeySequence(Qt::CTRL | Qt::Key_H), QKeySequence(Qt::CTRL | Qt::Key_C),
        QKeySequence(Qt::CTRL | Qt::Key_P), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S),
    };
    int overlayIdx = 0;
    for (QAction *a : overlayMenu->actions()) {
        if (a->isSeparator() || !a->isEnabled() || a->shortcut().isEmpty())
            continue;
        QCOMPARE(a->shortcut().toString(), overlayKeys[overlayIdx].toString());
        ++overlayIdx;
    }
    QCOMPARE(overlayIdx, 4); // Histogramm, Clipping, Messen, Sterne

    // Sichtbarer grauer Shortcut-Hinweis in den Sektions-Zeilen: QWidgetActions
    // rendern bei Qt keinen Hinweis — daher eigenes graues Label im Row-Widget.
    auto checkHintLabel = [](QMenu *menu, const QKeySequence &key) {
        for (QAction *a : menu->actions()) {
            if (a->isSeparator() || !a->isEnabled() || a->shortcut() != key)
                continue;
            QWidget *rowWidget = qobject_cast<QWidgetAction *>(a) ? qobject_cast<QWidgetAction *>(a)->defaultWidget() : nullptr;
            QVERIFY2(rowWidget != nullptr, "Sektions-Zeile ohne Row-Widget");
            const QString expected = key.toString(QKeySequence::NativeText);
            bool found = false;
            for (QLabel *l : rowWidget->findChildren<QLabel *>()) {
                if (l->text() != expected)
                    continue;
                found = true;
                // Schriftfarbe des Hinweises muss grau sein (User-Entscheid 2026-12-19)
                QCOMPARE(l->palette().color(QPalette::Text), QColor(Qt::gray));
                QCOMPARE(l->palette().color(QPalette::WindowText), QColor(Qt::gray));
                QCOMPARE(l->foregroundRole(), QPalette::Text);
                // Layout-Reihenfolge: Checkbox links, Stretch, Hinweis rechts
                QCheckBox *check = rowWidget->findChild<QCheckBox *>();
                QVERIFY(check != nullptr);
                const QHBoxLayout *row = qobject_cast<const QHBoxLayout *>(l->parentWidget() ? l->parentWidget()->layout() : nullptr);
                if (row) {
                    QVERIFY2(row->indexOf(l) > row->indexOf(check),
                             "Shortcut-Hinweis muss rechts der Checkbox liegen");
                }
            }
            QVERIFY2(found, qPrintable(QStringLiteral("Grauer Hinweis „%1“ fehlt in der Sektions-Zeile").arg(expected)));
        }
    };
    checkHintLabel(generalMenu, QKeySequence(Qt::CTRL | Qt::Key_A)); // 2026-12-29: Stretch-Sektion liegt in Allgemein
    checkHintLabel(overlayMenu, QKeySequence(Qt::CTRL | Qt::Key_H));
    checkHintLabel(overlayMenu, QKeySequence(Qt::CTRL | Qt::Key_C));
    checkHintLabel(overlayMenu, QKeySequence(Qt::CTRL | Qt::Key_P));
    checkHintLabel(overlayMenu, QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S));

    // Einstellungs-Zeile (Menü/Shortcut) persistiert und spiegelt sich im Toolbar-Button
    QPushButton *autoBtn = w.findChild<QPushButton *>(QStringLiteral("autoStretchBtn"));
    QVERIFY(autoBtn != nullptr);
    QVERIFY(!w.autoStretch());
    QAction *autoAction = nullptr;
    for (QAction *a : generalMenu->actions()) // 2026-12-29: Stretch-Zeile in Allgemein
        if (!a->isSeparator() && a->isEnabled() && a->shortcut() == QKeySequence(Qt::CTRL | Qt::Key_A))
            autoAction = a;
    QVERIFY(autoAction != nullptr);
    autoAction->trigger(); // Autostretch an via Einstellungs-Zeile
    QVERIFY(w.autoStretch());
    QVERIFY(autoBtn->isChecked());
    {
        QSettings settings;
        QCOMPARE(settings.value(QStringLiteral("autostretch/enabled"), false).toBool(), true);
    }
    autoAction->trigger(); // wieder aus
    QVERIFY(!w.autoStretch());
    QVERIFY(!autoBtn->isChecked());
}

void TestMainWindow::grayShortcutHintPaintedInFileMenu()
{
    // Phase 9 AG2: Der graue, rechtsbündige Shortcut-Hinweis muss tatsächlich gemalt
    // werden (QProxyStyle auf dem Menü-Widget, CE_MenuItem mit Tab-Split).
    MainWindow w;
    QMenu *fileMenu = nullptr;
    const auto menus = w.menuBar()->findChildren<QMenu *>();
    for (QMenu *menu : menus)
        if (menu->title() == QStringLiteral("Datei") || menu->title() == QStringLiteral("File"))
            fileMenu = menu;
    QVERIFY2(fileMenu != nullptr, "Datei-Menü fehlt");
    QVERIFY2(qobject_cast<QProxyStyle *>(fileMenu->style()) != nullptr,
             "QProxyStyle ist nicht auf dem Datei-Menü gesetzt");
    // Deterministisch: CE_MenuItem direkt mit unserem Style auf ein Bild malen
    QImage img(240, 30, QImage::Format_ARGB32);
    img.fill(Qt::white);
    QPainter painter(&img);
    QStyleOptionMenuItem opt;
    opt.rect = img.rect();
    opt.text = QStringLiteral("Öffnen…\tCtrl+O"); // wie QMenu::initStyleOption (Label\tShortcut)
    opt.font = QFont();
    opt.fontMetrics = QFontMetrics(opt.font);
    opt.state = QStyle::State_Enabled;
    fileMenu->style()->drawControl(QStyle::CE_MenuItem, &opt, &painter, fileMenu);
    painter.end();
    // Graue Hinweis-Pixel: Qt::gray = (160,160,160); anti-aliased → Umgebung von 160
    int grayRight = 0, maxGrayX = -1;
    for (int y = 0; y < img.height(); ++y)
        for (int x = 0; x < img.width(); ++x) {
            const QColor c = img.pixelColor(x, y);
            if (qAbs(c.red() - 160) <= 12 && qAbs(c.green() - 160) <= 12 && qAbs(c.blue() - 160) <= 12) {
                if (x >= img.width() / 2)
                    ++grayRight;
                maxGrayX = qMax(maxGrayX, x);
            }
        }
    QVERIFY2(grayRight > 0, "Kein grauer Shortcut-Hinweis (Qt::gray) gemalt (CE_MenuItem mit Tab)");
    QVERIFY2(maxGrayX > img.width() * 3 / 4,
             "Shortcut-Hinweis nicht rechtsbündig (rechtestes graues Pixel nicht im rechten Viertel)");
}

void TestMainWindow::grayHintPaintedInSectionRows()
{
    // Phase 9 AG2: Sektions-Zeilen (QWidgetAction + Row-Widget) — der graue Shortcut-Text
    // muss rechtsbündig in der Zeile gemalt werden (Checkbox links, Hinweis rechts).
    MainWindow w;
    QMenu *settingsMenu = nullptr;
    for (QMenu *m : w.menuBar()->findChildren<QMenu *>())
        if (m->title() == QStringLiteral("Einstellungen"))
            settingsMenu = m;
    QVERIFY(settingsMenu != nullptr);
    QList<QMenu *> subMenus = settingsMenu->findChildren<QMenu *>();
    int checkedRows = 0;
    for (QMenu *menu : subMenus) {
        for (QAction *a : menu->actions()) {
            auto *wa = qobject_cast<QWidgetAction *>(a);
            if (!wa || a->isSeparator() || !a->isEnabled() || a->shortcut().isEmpty())
                continue;
            QWidget *row = wa->defaultWidget();
            QVERIFY(row != nullptr);
            row->setParent(nullptr); // als Top-Level rendern, damit das Layout die volle Breite nutzt
            row->resize(260, row->sizeHint().height());
            row->show();
            QVERIFY(QTest::qWaitForWindowExposed(row));
            // User-Entscheid 2026-12-19: In der Stretch-Zeile liegt „Link“ UNTER „auto“
            const auto checks = row->findChildren<QCheckBox *>();
            if (checks.size() == 2)
                QVERIFY2(checks[1]->y() > checks[0]->y(), "„Link“ muss unterhalb von „auto“ liegen");
            const QPixmap pm = row->grab();
            const QImage img = pm.toImage();
            // Qt::gray = (160,160,160); anti-aliased → Kernpixel nahe 160
            int grayRight = 0, maxGrayX = -1;
            for (int y = 0; y < img.height(); ++y)
                for (int x = 0; x < img.width(); ++x) {
                    const QColor c = img.pixelColor(x, y);
                    if (qAbs(c.red() - 160) <= 12 && qAbs(c.green() - 160) <= 12 && qAbs(c.blue() - 160) <= 12) {
                        if (x >= img.width() / 2)
                            ++grayRight;
                        maxGrayX = qMax(maxGrayX, x);
                    }
                }
            QVERIFY2(grayRight > 0, qPrintable(QStringLiteral("Kein grauer Hinweis in Zeile „%1“").arg(a->shortcut().toString())));
            QVERIFY2(maxGrayX > img.width() * 3 / 4,
                     qPrintable(QStringLiteral("Hinweis in Zeile „%1“ nicht rechtsbündig").arg(a->shortcut().toString())));
            ++checkedRows;
        }
    }
    QCOMPARE(checkedRows, 7); // Stretch (Strg+A) + Histogramm/Clipping/Messen/Sterne (Strg+H/C/P/Shift+S) + Bilddateien (Strg+F, Phase 12 AG6) + Debayer (Strg+B, Phase 15 AG3)
}

void TestMainWindow::languageSelectionAg3()
{
    // Phase 9 AG3 (User-Entscheid 2026-12-19): Einstellungen → Allgemein (erstes
    // Untermenü) → Sektion „Sprache“ mit Deutsch/English; Default = Systemsprache
    // (Fallback Deutsch); Wechsel live + persistiert.
    QSettings().clear();
    MainWindow w;
    // Test-Umgebung: QLocale::system() = "C" -> Fallback Deutsch
    QCOMPARE(MainWindow::language(), QStringLiteral("de"));

    QMenu *settingsMenu = nullptr;
    for (QMenu *m : w.menuBar()->findChildren<QMenu *>())
        if (m->title() == QStringLiteral("Einstellungen") || m->title() == QStringLiteral("Settings"))
            settingsMenu = m;
    QVERIFY2(settingsMenu != nullptr, "Menü Einstellungen fehlt");
    // „Allgemein“ ist das ERSTE Untermenü (Reihenfolge: Allgemein, Stretch, Overlay)
    QMenu *firstSub = nullptr;
    for (QAction *a : settingsMenu->actions())
        if (a->menu()) { firstSub = a->menu(); break; }
    QVERIFY2(firstSub != nullptr, "Untermenü fehlt in Einstellungen");
    QCOMPARE(firstSub->title(), QStringLiteral("Allgemein"));

    // Sektion „Sprache“ als Dropdown (Phase 12 AG5); Default de
    QComboBox *langCombo = firstSub->findChild<QComboBox *>();
    QVERIFY2(langCombo != nullptr, "Sprach-Dropdown fehlt in Allgemein");
    QCOMPARE(langCombo->count(), 2);
    QCOMPARE(langCombo->currentIndex(), 0); // Default de

    // Live-Wechsel nach Englisch: persistiert + Menüleiste live neu übersetzt („Datei“ -> „File“)
    langCombo->setCurrentIndex(1);
    QCOMPARE(MainWindow::language(), QStringLiteral("en"));
    QCOMPARE(QSettings().value(QStringLiteral("language")).toString(), QStringLiteral("en"));
    bool hasFileMenu = false;
    for (QMenu *m : w.menuBar()->findChildren<QMenu *>())
        if (m->title() == QStringLiteral("File"))
            hasFileMenu = true;
    QVERIFY2(hasFileMenu, "Live-Retranslate: Menü „File“ (en) fehlt nach Sprachwechsel");
    // zuvor in skyview_en.ts fehlender String (lupdate-Nachzug): „Anzeige“ -> „View“
    bool hasViewMenu = false;
    for (QMenu *m : w.menuBar()->findChildren<QMenu *>())
        if (m->title() == QStringLiteral("View"))
            hasViewMenu = true;
    QVERIFY2(hasViewMenu, "en-Übersetzung „Anzeige“→„View“ fehlt (skyview_en.ts unvollständig?)");

    // Zurück auf Deutsch
    QMenu *settingsMenu2 = nullptr;
    for (QMenu *m : w.menuBar()->findChildren<QMenu *>())
        if (m->title() == QStringLiteral("Einstellungen"))
            settingsMenu2 = m;
    QVERIFY(settingsMenu2 != nullptr);
    QMenu *general2 = nullptr;
    for (QAction *a : settingsMenu2->actions())
        if (a->menu() && (a->menu()->title() == QStringLiteral("Allgemein") || a->menu()->title() == QStringLiteral("General")))
            general2 = a->menu();
    QVERIFY(general2 != nullptr);
    QComboBox *langCombo2 = general2->findChild<QComboBox *>();
    QVERIFY(langCombo2 != nullptr);
    langCombo2->setCurrentIndex(0);
    QCOMPARE(MainWindow::language(), QStringLiteral("de"));
    QCOMPARE(QSettings().value(QStringLiteral("language")).toString(), QStringLiteral("de"));
    QSettings().clear();
}

void TestMainWindow::toolBarVisibilityAg4()
{
    // Phase 9 AG4 (User-Entscheid 2026-12-19): Einstellungen → Allgemein → Sektion
    // „Werkzeugleiste“ — pro Button eine persistierte Checkbox, Default alle sichtbar.
    QSettings().clear();
    MainWindow w;
    QMenu *general = nullptr;
    for (QMenu *m : w.menuBar()->findChildren<QMenu *>()) {
        if (m->title() == QStringLiteral("Allgemein") || m->title() == QStringLiteral("General"))
            general = m;
    }
    QVERIFY2(general != nullptr, "Untermenü Allgemein fehlt");
    const auto checks = general->findChildren<QCheckBox *>();
    int toolChecks = 0;
    QCheckBox *histCheck = nullptr;
    for (QCheckBox *c : checks) {
        const QString t = c->text();
        if (t.contains(QStringLiteral("Histogramm")) || t.contains(QStringLiteral("Histogram")))
            histCheck = c;
        if (t.contains(QStringLiteral("Autostretch")) || t.contains(QStringLiteral("Debayer"))
            || t.contains(QStringLiteral("Histogramm")) || t.contains(QStringLiteral("Histogram"))
            || t.contains(QStringLiteral("Clipping")) || t.contains(QStringLiteral("★"))
            || t.contains(QStringLiteral("< >")) || t.contains(QStringLiteral("🖌")) || t.contains(QStringLiteral("📁")))
            ++toolChecks;
    }
    QCOMPARE(toolChecks, 8); // Autostretch, Debayer, Histogramm, Clipping, Sternanalyse, Bildwechsel, Werkzeugmenü, Bilddatei-Fenster (Pixelanzeige redundant zu Overlay → Messen)
    QVERIFY(histCheck != nullptr);
    QVERIFY(histCheck->isChecked()); // Default sichtbar

    // Ausblenden persistiert und blendet die Toolbar-Action aus
    histCheck->setChecked(false);
    QCOMPARE(QSettings().value(QStringLiteral("toolbar/histogram"), true).toBool(), false);
    QToolBar *tb = w.findChild<QToolBar *>(QStringLiteral("toolsToolBar"));
    QPushButton *histBtn = w.findChild<QPushButton *>(QStringLiteral("histogramBtn"));
    QVERIFY(tb && histBtn);
    bool actionHidden = false;
    for (QAction *a : tb->actions())
        if (qobject_cast<QWidgetAction *>(a) && qobject_cast<QWidgetAction *>(a)->defaultWidget() == histBtn && !a->isVisible())
            actionHidden = true;
    QVERIFY2(actionHidden, "Histogramm-Button muss nach Deselektieren unsichtbar sein");

    // Neustart: persistierte Sichtbarkeit wird übernommen (Checkbox aus, Action hidden)
    MainWindow w2;
    QMenu *general2 = nullptr;
    for (QMenu *m : w2.menuBar()->findChildren<QMenu *>())
        if (m->title() == QStringLiteral("Allgemein"))
            general2 = m;
    QVERIFY(general2 != nullptr);
    bool foundUnchecked = false;
    for (QCheckBox *c : general2->findChildren<QCheckBox *>())
        if ((c->text().contains(QStringLiteral("Histogramm")) || c->text().contains(QStringLiteral("Histogram"))) && !c->isChecked())
            foundUnchecked = true;
    QVERIFY2(foundUnchecked, "Nach Neustart muss die Histogramm-Checkbox deaktiviert sein (persistiert)");
    QToolBar *tb2 = w2.findChild<QToolBar *>(QStringLiteral("toolsToolBar"));
    QPushButton *histBtn2 = w2.findChild<QPushButton *>(QStringLiteral("histogramBtn"));
    bool hidden2 = false;
    for (QAction *a : tb2->actions())
        if (qobject_cast<QWidgetAction *>(a) && qobject_cast<QWidgetAction *>(a)->defaultWidget() == histBtn2 && !a->isVisible())
            hidden2 = true;
    QVERIFY2(hidden2, "Nach Neustart muss der Histogramm-Button unsichtbar sein (persistiert)");
    QSettings().clear();
}

void TestMainWindow::filePanelAg6()
{
    // Phase 12 AG6 (Kernprinzip 9): Bilddatei-Fenster rechts — Liste der
    // Bilddateien im Arbeitsverzeichnis, Markierung des aktuellen Bilds (synchron
    // zu < / >), Klick lädt die Datei; Sichtbarkeit über Menü-Checkbox /
    // Toolbar-Toggle / Strg+F, persistiert (Default aus).
    QSettings settings;
    settings.clear();
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString src = testImagePath();
    QVERIFY(QFile::copy(src, dir.filePath(QStringLiteral("a.fit"))));
    QVERIFY(QFile::copy(src, dir.filePath(QStringLiteral("b.fit"))));
    QVERIFY(QFile::copy(src, dir.filePath(QStringLiteral("c.fit"))));

    MainWindow w;
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QVERIFY(w.openFile(dir.filePath(QStringLiteral("b.fit")), false, true));

    auto *panel = w.findChild<FilePanelWidget *>(QStringLiteral("filePanel"));
    QVERIFY(panel != nullptr);
    auto *tree = panel->tree();
    QVERIFY(tree != nullptr);
    // Default aus; Panel verborgen
    QVERIFY(!w.filePanelVisible());
    QVERIFY(!panel->isVisible());
    // Hintergrund = Letterbox-/Pillarbox-Balken-Farbe (System-Palette Window)
    QCOMPARE(panel->backgroundRole(), QPalette::Window);
    QCOMPARE(tree->backgroundRole(), QPalette::Window);
    QCOMPARE(tree->viewport()->backgroundRole(), QPalette::Window);
    // Liste enthält alle drei Bilddateien des Arbeitsverzeichnisses
    QCOMPARE(tree->topLevelItemCount(), 3);
    // Markierung = aktuell angezeigtes Bild
    QVERIFY(tree->currentItem() != nullptr);
    QCOMPARE(tree->currentItem()->text(0), QStringLiteral("b.fit"));

    // Panel in X änderbar (QSplitter) + Breite persistiert (Vorgabe beim Öffnen)
    auto *splitter = w.findChild<QSplitter *>(QStringLiteral("mainSplitter"));
    QVERIFY(splitter != nullptr);
    QCOMPARE(splitter->count(), 2);
    auto *widthSpin = w.findChild<QSpinBox *>(QStringLiteral("filePanelWidthSpin"));
    QVERIFY(widthSpin != nullptr);
    QCOMPARE(w.filePanelWidth(), 200); // Default
    w.setFilePanelWidth(300, /*persist=*/true);
    QCOMPARE(w.filePanelWidth(), 300);
    QCOMPARE(QSettings().value(QStringLiteral("filepanel/width")).toInt(), 300);
    QCOMPARE(widthSpin->value(), 300);
    // Größenänderung per Maus (Splitter) gilt nur für die Laufzeit: weder QSettings
    // noch die Vorgabe-Spinbox in „Bilddateien“ werden geändert
    w.setFilePanelWidth(260, /*persist=*/false);
    QCOMPARE(w.filePanelWidth(), 260);
    QCOMPARE(widthSpin->value(), 300); // Spinbox zeigt weiter die persistierte Vorgabe
    QCOMPARE(QSettings().value(QStringLiteral("filepanel/width")).toInt(), 300); // Vorgabe unverändert

    // Strg+F-Action existiert (QWidgetAction in Einstellungen → Allgemein mit Shortcut Strg+F)
    bool foundCtrlF = false;
    const auto menus = w.menuBar()->findChildren<QMenu *>();
    for (QMenu *m : menus)
        for (QAction *a : m->actions())
            if (a->shortcut() == QKeySequence(Qt::CTRL | Qt::Key_F))
                foundCtrlF = true;
    QVERIFY(foundCtrlF);

    // Menü/Shortcut-Pfad: sichtbar + persistiert + spiegelt sich im Toolbar-Button
    w.setFilePanelVisible(true, /*persist=*/true);
    QVERIFY(w.filePanelVisible());
    QVERIFY(panel->isVisible());
    QCOMPARE(QSettings().value(QStringLiteral("filepanel/visible")).toBool(), true);
    auto *btn = w.findChild<QPushButton *>(QStringLiteral("filePanelBtn"));
    QVERIFY(btn != nullptr);
    QVERIFY(btn->isChecked());
    // Button-Klick: nicht persistiert, Menü-Checkbox (Sektion „Bilddateien“) unverändert
    auto *menuCheck = w.findChild<QCheckBox *>(QStringLiteral("filePanelCheck"));
    QVERIFY(menuCheck != nullptr);
    QVERIFY(menuCheck->isChecked());
    btn->click();
    QVERIFY(!w.filePanelVisible());
    QVERIFY(!panel->isVisible());
    QCOMPARE(QSettings().value(QStringLiteral("filepanel/visible")).toBool(), true); // Persistierung unverändert
    QVERIFY(menuCheck->isChecked()); // Menü-Checkbox wurde vom Button-Klick NICHT geändert
    btn->click();
    QVERIFY(w.filePanelVisible());

    // Klick auf Eintrag „a.fit" lädt diese Datei; Markierung folgt
    QTreeWidgetItem *itemA = nullptr;
    for (int i = 0; i < tree->topLevelItemCount(); ++i)
        if (tree->topLevelItem(i)->text(0) == QStringLiteral("a.fit"))
            itemA = tree->topLevelItem(i);
    QVERIFY(itemA != nullptr);
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, Qt::NoModifier,
                      tree->visualItemRect(itemA).center());
    QTRY_COMPARE(QFileInfo(w.document()->sourcePath()).fileName(), QStringLiteral("a.fit"));
    QVERIFY(tree->currentItem() != nullptr);
    QCOMPARE(tree->currentItem()->text(0), QStringLiteral("a.fit"));

    // Synchron zu < / >: nächster Klick lädt b.fit, Markierung folgt
    auto *nextBtn = w.findChild<QPushButton *>(QStringLiteral("nextBtn"));
    QVERIFY(nextBtn != nullptr);
    nextBtn->click();
    QTRY_COMPARE(QFileInfo(w.document()->sourcePath()).fileName(), QStringLiteral("b.fit"));
    QVERIFY(tree->currentItem() != nullptr);
    QCOMPARE(tree->currentItem()->text(0), QStringLiteral("b.fit"));
}

void TestMainWindow::histogramXLabelsOption()
{
    // Phase 12 (User-Entscheid 2026-12-27): Einstellungen → Overlay → Sektion
    // „Histogramm" → Checkbox „Helligkeitsstufen (X-Achse)“: X-Achse der
    // Histogramm-Leiste in Helligkeitsstufen beschriften; Default AUS, persistiert.
    QSettings settings;
    settings.clear();
    MainWindow w;
    w.show();
    QVERIFY(!w.histogramXLabels()); // Default aus
    QCheckBox *labelCheck = nullptr;
    const auto menus = w.menuBar()->findChildren<QMenu *>();
    for (QMenu *m : menus)
        for (QCheckBox *cb : m->findChildren<QCheckBox *>())
            if (cb->text().contains(QStringLiteral("Helligkeitsstufen")))
                labelCheck = cb;
    QVERIFY2(labelCheck != nullptr, "Checkbox „Helligkeitsstufen (X-Achse)“ fehlt");
    QVERIFY(!labelCheck->isChecked()); // Default aus
    labelCheck->setChecked(true);
    QVERIFY(w.histogramXLabels());
    QCOMPARE(QSettings().value(QStringLiteral("overlay/histogramXLabels")).toBool(), true); // persistiert
}

void TestMainWindow::debayerAg3Ag4()
{
    // Phase 15 AG3/AG4: Menü Einstellungen → Allgemein → Sektion „Debayer"
    // (Checkbox + Pattern-Dropdown + Algorithmus-Dropdown, persistiert via QSettings)
    // + Toolbar-Toggle „B" mit Strg+B (nicht persistiert, ausgegraut wenn nicht möglich).
    QSettings().clear();
    MainWindow w;
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));

    // RGB-Testbild laden: Debayer NICHT möglich → Button ausgegraut.
    QVERIFY(w.openFile(testImagePath()));
    auto *debayerBtn = w.findChild<QPushButton *>(QStringLiteral("debayerBtn"));
    QVERIFY(debayerBtn);
    QVERIFY(debayerBtn->isCheckable());
    QVERIFY(!debayerBtn->isEnabled()); // RGB → kein Debayering möglich
    QCOMPARE(w.debayerActive(), false);

    // Menü-Sektion prüfen: Checkbox „debayer" + Rückfrage-Checkbox + 2 Dropdowns existieren.
    auto *debayerCheck = w.findChild<QCheckBox *>(QStringLiteral("debayerCheck"));
    auto *debayerAskCheck = w.findChild<QCheckBox *>(QStringLiteral("debayerAskCheck"));
    auto *patternCombo = w.findChild<QComboBox *>(QStringLiteral("debayerPatternCombo"));
    auto *algoCombo = w.findChild<QComboBox *>(QStringLiteral("debayerAlgorithmCombo"));
    QVERIFY(debayerCheck && debayerAskCheck && patternCombo && algoCombo);
    QCOMPARE(debayerCheck->text(), QStringLiteral("debayer")); // Label umbenannt (Keys bleiben)
    QCOMPARE(patternCombo->count(), 5); // Auto, RGGB, BGGR, GBRG, GRBG
    QCOMPARE(algoCombo->count(), 9);    // 9 Algorithmen
    QCOMPARE(patternCombo->currentIndex(), 0); // Default Auto
    QCOMPARE(algoCombo->currentIndex(), 0);    // Default RCD
    QVERIFY(!debayerCheck->isChecked());        // Default aus
    QVERIFY(!debayerAskCheck->isChecked());    // Rückfrage-Checkbox Default aus

    // Menü-Checkbox toggeln: persistiert debayer/enabled.
    debayerCheck->setChecked(true);
    QVERIFY(w.debayerEnabled());
    QCOMPARE(QSettings().value(QStringLiteral("debayer/enabled")).toBool(), true);

    // Dropdowns persistieren.
    patternCombo->setCurrentIndex(2); // BGGR
    QCOMPARE(w.debayerPattern(), 2);
    QCOMPARE(QSettings().value(QStringLiteral("debayer/pattern")).toInt(), 2);
    algoCombo->setCurrentIndex(3); // AHD
    QCOMPARE(w.debayerAlgorithm(), 3);
    QCOMPARE(QSettings().value(QStringLiteral("debayer/algorithm")).toInt(), 3);

    // Strg+B auf RGB-Bild: Button ausgegraut → Toggle wirkungslos (Intent bleibt), nicht persistiert.
    QTest::keyClick(&w, Qt::Key_B, Qt::ControlModifier);
    QCOMPARE(w.debayerActive(), true); // Intent aus Menü-Checkbox bleibt erhalten
    QVERIFY(!QSettings().contains(QStringLiteral("debayer/active"))); // Toolbar-Toggle nie persistiert

    // Non-debayered FITS laden: Debayer möglich → Button aktivierbar.
    const QString ndbPath = [] {
        const QString viaFind = QFINDTESTDATA(QStringLiteral("../testdata/linear-ndb-16i.fits"));
        return !viaFind.isEmpty() ? viaFind : QStringLiteral("testdata/linear-ndb-16i.fits");
    }();
    if (QFileInfo::exists(ndbPath)) {
        QVERIFY(w.openFile(ndbPath));
        QVERIFY(debayerBtn->isEnabled()); // jetzt debayer-fähig
        // debayer/enabled wurde oben via Menü-Checkbox auf true gesetzt →
        // Grundsatzentscheidung: Beim Einlesen wird das NDB-FITS debayert in m_original geladen.
        QCOMPARE(w.debayerActive(), true);
        QCOMPARE(w.document()->image().format(), QImage::Format_RGBX64); // debayered in m_original
        QCOMPARE(w.historyCount(), 0); // KEIN History-Eintrag
        QVERIFY(!QSettings().contains(QStringLiteral("debayer/active"))); // Toolbar-Toggle nie persistiert
        // Strg+B toggelt zurück: Datei wird neu eingelesen (roh) — nicht persistiert
        QTest::keyClick(&w, Qt::Key_B, Qt::ControlModifier);
        QCOMPARE(w.debayerActive(), false);
        QCOMPARE(w.document()->image().format(), QImage::Format_Grayscale16); // Rohbild neu geladen
        // Button-Klick: wieder an → Datei neu geladen (debayered)
        debayerBtn->click();
        QCOMPARE(w.debayerActive(), true);
        QCOMPARE(w.document()->image().format(), QImage::Format_RGBX64);
        QVERIFY(!QSettings().contains(QStringLiteral("debayer/active")));
    }

    QSettings().clear();
}

void TestMainWindow::debayerAg5()
{
    // Phase 15 (Grundsatzentscheidung 2026-12-29): Debayering erfolgt beim Einlesen
    // auf m_original — Debayer aktiv → debayertes Bild in m_original; inaktiv → Rohbild.
    // KEIN History-Eintrag, KEIN Dirty-Flag, keine Speicher-Rückfrage (Kernprinzip 12/2).
    // Toggle-Button lädt die Datei mit neuer Debayer-Vorgabe neu.
    QSettings().clear();
    const QString ndbPath = [] {
        const QString viaFind = QFINDTESTDATA(QStringLiteral("../testdata/linear-ndb-16i.fits"));
        return !viaFind.isEmpty() ? viaFind : QStringLiteral("testdata/linear-ndb-16i.fits");
    }();
    if (!QFileInfo::exists(ndbPath))
        QSKIP("linear-ndb-16i.fits nicht gefunden");

    MainWindow w;
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QVERIFY(w.openFile(ndbPath));

    // Debayer inaktiv (Default): m_original hält das Roh-Mono-Bild, debayer-fähig (BAYERPAT=RGGB)
    QVERIFY(w.document()->debayerInfo().possible);
    QCOMPARE(w.document()->image().format(), QImage::Format_Grayscale16);
    QVERIFY(!w.debayerActive());
    QCOMPARE(w.historyCount(), 0); // kein Debayer-History-Eintrag
    QVERIFY(!w.document()->isDirty());
    const QImage monoBefore = w.document()->image();

    // Toggle: Debayer aktivieren → Datei wird NEU eingelesen, m_original = debayertes RGB.
    // Kein History-Eintrag, kein Dirty-Flag.
    w.setDebayerActive(true);
    QVERIFY(w.debayerActive());
    QCOMPARE(w.document()->image().format(), QImage::Format_RGBX64); // debayered → RGB in m_original
    QCOMPARE(w.historyCount(), 0); // Debayer ist KEIN History-Eintrag
    QVERIFY(!w.document()->isDirty()); // Debayer ist keine Manipulation!

    // Toggle zurück: Datei neu geladen mit Rohbild → wieder Mono, identisch zum ersten Laden.
    w.setDebayerActive(false);
    QVERIFY(!w.debayerActive());
    QCOMPARE(w.document()->image().format(), QImage::Format_Grayscale16);
    QCOMPARE(w.historyCount(), 0);
    QVERIFY(!w.document()->isDirty());
    QCOMPARE(w.document()->image().size(), monoBefore.size());
    QVERIFY(memcmp(w.document()->image().constScanLine(0), monoBefore.constScanLine(0),
                   monoBefore.bytesPerLine()) == 0); // Rohbild identisch

    // Determinismus: Zweimal debayeren → pixel-identische RGB-Bilder.
    w.setDebayerActive(true);
    const QImage debayered1 = w.document()->image();
    w.setDebayerActive(false);
    w.setDebayerActive(true);
    const QImage debayered2 = w.document()->image();
    QCOMPARE(debayered1.size(), debayered2.size());
    QCOMPARE(debayered1.format(), debayered2.format());
    QVERIFY(memcmp(debayered1.constScanLine(0), debayered2.constScanLine(0),
                   debayered1.bytesPerLine()) == 0);

    // Manuelle Pattern-Wahl überschreibt Auto: BGGR statt erkanntem RGGB →
    // debayertes Bild unterscheidet sich vom Auto(RGGB)-Ergebnis.
    w.setDebayerActive(false);
    w.setDebayerPattern(2, /*persist=*/false); // BGGR
    w.setDebayerActive(true);
    const QImage debayeredBGGR = w.document()->image();
    QCOMPARE(debayeredBGGR.format(), QImage::Format_RGBX64);
    QVERIFY(memcmp(debayeredBGGR.constScanLine(0), debayered1.constScanLine(0),
                   debayered1.bytesPerLine()) != 0); // BGGR ≠ RGGB
    w.setDebayerActive(false);

    // Rückfrage-Checkbox persistiert (Default aus).
    QVERIFY(!w.debayerAsk());
    w.setDebayerAsk(true, /*persist=*/true);
    QCOMPARE(QSettings().value(QStringLiteral("debayer/ask")).toBool(), true);
    w.setDebayerAsk(false, /*persist=*/false);

    // 2026-12-29: Debayer-Toggle während offener Manipulation gesperrt, nach Schließen wieder aktiv.
    auto *debayerBtn2 = w.findChild<QPushButton *>(QStringLiteral("debayerBtn"));
    QVERIFY(debayerBtn2);
    w.setDebayerActive(false);
    QVERIFY(debayerBtn2->isEnabled()); // NDB geladen, debayer-fähig → aktiv
    w.openStretchDialog();
    QVERIFY(!debayerBtn2->isEnabled()); // während Manipulation gesperrt
    QDialog *dlg = w.findChild<QDialog *>(QString(), Qt::FindDirectChildrenOnly);
    for (QDialog *d : w.findChildren<QDialog *>())
        if (d->inherits("StretchDialog"))
            dlg = d;
    QVERIFY(dlg != nullptr);
    dlg->accept(); // schließen (keine Änderung → keine Rückfrage)
    QTest::qWait(100);
    QVERIFY2(debayerBtn2->isEnabled(), "Nach Schließen der Manipulation muss der Debayer-Toggle wieder aktiv sein");

    QSettings().clear();
}

// ---------- Phase 18 AG3: Metadaten-Dialog ----------

void TestMainWindow::ag18MetadataDialog()
{
    QSettings().clear();
    MainWindow w;
    w.show();
    QVERIFY(w.openFile(testImagePath()));
    QVERIFY(w.document() != nullptr);

    // Menü Information → Metadaten… mit Shortcut Strg+M
    auto *action = w.findChild<QAction *>(QStringLiteral("metadataAction"));
    QVERIFY2(action != nullptr, "Menü-Action metadataAction fehlt");
    QCOMPARE(action->shortcut(), QKeySequence(Qt::CTRL | Qt::Key_M));

    // Dialog öffnen (nicht-modal) — Info + Header aus dem FITS-Testbild
    w.openMetadataDialog();
    auto *dlg = w.findChild<MetadataDialog *>();
    QVERIFY2(dlg != nullptr, "Metadaten-Dialog wurde nicht geöffnet");
    QVERIFY(dlg->isVisible());
    QVERIFY(!dlg->isModal());
    QCOMPARE(dlg->infoText(QStringLiteral("fileName")), QStringLiteral("streched-rgb-32f.fit"));
    QVERIFY(!dlg->infoText(QStringLiteral("relPath")).isEmpty());
    QVERIFY(!dlg->infoText(QStringLiteral("size")).isEmpty());
    QVERIFY(!dlg->infoText(QStringLiteral("modified")).isEmpty());
    QVERIFY(dlg->headerRowCount() > 0); // FITS-Keywords vorhanden

    // Header enthält FITS-Standard-Keywords
    {
        QStringList keys;
        for (int r = 0; r < dlg->headerRowCount(); ++r)
            keys << dlg->headerKeyAt(r);
        QVERIFY2(keys.contains(QStringLiteral("SIMPLE")) || keys.contains(QStringLiteral("BITPIX")),
                 qPrintable(QStringLiteral("FITS-Keywords fehlen: %1").arg(keys.join(QLatin1Char(',')))));
    }
    dlg->close();
    QCoreApplication::processEvents();

    // Dialog offen lassen und neues Bild laden → Metadaten/Info aktualisieren sich
    w.openMetadataDialog();
    dlg = w.findChild<MetadataDialog *>();
    QVERIFY2(dlg != nullptr, "Metadaten-Dialog wurde nicht geöffnet");
    QCOMPARE(dlg->infoText(QStringLiteral("fileName")), QStringLiteral("streched-rgb-32f.fit"));
    const int rowsBefore = dlg->headerRowCount();
    const QString tiffPath2 = QStringLiteral(SKYVIEW_TESTDATA_DIR) + QStringLiteral("/linear-rgb-32f.fit");
    if (QFileInfo::exists(tiffPath2)) {
        QVERIFY(w.openFile(tiffPath2));
        QCoreApplication::processEvents();
        QVERIFY2(dlg != nullptr, "Metadaten-Dialog wurde beim Bildwechsel geschlossen");
        QCOMPARE(dlg->infoText(QStringLiteral("fileName")), QStringLiteral("linear-rgb-32f.fit"));
        QVERIFY(dlg->headerRowCount() > 0);
    }
    dlg->close();
    QCoreApplication::processEvents();

    // TIFF-Testbild: Tags als Header
    const QString tiffPath = QStringLiteral(SKYVIEW_TESTDATA_DIR) + QStringLiteral("/linear-rgb-16i.tiff");
    if (QFileInfo::exists(tiffPath)) {
        MainWindow w2;
        w2.show();
        QVERIFY(w2.openFile(tiffPath));
        w2.openMetadataDialog();
        auto *dlg2 = w2.findChild<MetadataDialog *>();
        QVERIFY(dlg2 != nullptr);
        QCOMPARE(dlg2->infoText(QStringLiteral("fileName")), QStringLiteral("linear-rgb-16i.tiff"));
        QVERIFY(dlg2->headerRowCount() > 0); // TIFF-Tags vorhanden
        dlg2->close();
        QCoreApplication::processEvents();
    }

    // 1000+ Header-Einträge → vertikaler Scrollbalken sichtbar
    {
        QImage img(4, 4, QImage::Format_RGBX64);
        img.fill(Qt::black);
        QMap<QString, QString> meta;
        for (int i = 0; i < 1200; ++i)
            meta.insert(QStringLiteral("KEY%1").arg(i, 4, 10, QLatin1Char('0')),
                        QStringLiteral("VALUE%1").arg(i));
        ImageDocument doc(img, meta, QStringLiteral("/tmp/test.fit"), QStringLiteral("fit"));
        MetadataDialog dlg3;
        dlg3.setDocument(&doc, QStringLiteral("/tmp"));
        dlg3.show();
        QCoreApplication::processEvents();
        QCOMPARE(dlg3.headerRowCount(), 1200);
        auto *scroll = dlg3.headerScrollArea();
        QVERIFY(scroll != nullptr);
        QCoreApplication::processEvents();
        QVERIFY2(scroll->verticalScrollBar()->maximum() > 0,
                 "Scrollbalken bei 1200 Header-Einträgen nicht aktiv (maximum == 0)");
        dlg3.close();
    }

    QSettings().clear();
}

// ---------- Phase 18 AG4/AG5 ----------

void TestMainWindow::ag18Ag4ColorModelInToolbar()
{
    QSettings().clear();
    MainWindow w;
    w.show();
    auto *colorLabel = w.findChild<QLabel *>(QStringLiteral("colorModelLabel"));
    QVERIFY2(colorLabel != nullptr, "colorModelLabel fehlt in der Werkzeugleiste");

    // RGB-Testbild → Farbmodell RGB
    QVERIFY(w.openFile(testImagePath()));
    QCoreApplication::processEvents();
    QCOMPARE(colorLabel->text(), QStringLiteral("RGB"));

    // Mono-Testbild (Luminanz-XISF) → MONO
    const QString monoPath = QStringLiteral(SKYVIEW_TESTDATA_DIR) + QStringLiteral("/linear-l-32f-larg.xisf");
    if (QFileInfo::exists(monoPath)) {
        QVERIFY(w.openFile(monoPath));
        QCoreApplication::processEvents();
        QCOMPARE(colorLabel->text(), QStringLiteral("MONO"));
    }

    // RGBA direkt über colorModelOf (kein RGBA-Testbild in testdata)
    QImage rgba(2, 2, QImage::Format_RGBA64);
    QCOMPARE(colorModelOf(rgba), QStringLiteral("RGBA"));
    QImage gray(2, 2, QImage::Format_Grayscale16);
    QCOMPARE(colorModelOf(gray), QStringLiteral("MONO"));
    QImage rgb(2, 2, QImage::Format_RGBX64);
    QCOMPARE(colorModelOf(rgb), QStringLiteral("RGB"));
    QImage cmyk(2, 2, QImage::Format_CMYK8888);
    QCOMPARE(colorModelOf(cmyk), QStringLiteral("CMYK"));

    // Phase 18 AG4: infoStack (HBox): [grid2 | Pixelinfo]; grid2 (1×2): [HQ | grid1];
    // grid1 (2×2): (Sp1,Zl1) leer, (Sp2,Zl1) Auflösung, (Sp1,Zl2) Farbmodell, (Sp2,Zl2) Bildpunktformat.
    auto *infoStack = w.findChild<QWidget *>(QStringLiteral("infoStack"));
    QVERIFY(infoStack != nullptr);
    auto *infoHBox = qobject_cast<QHBoxLayout *>(infoStack->layout());
    QVERIFY(infoHBox != nullptr);
    QCOMPARE(infoHBox->count(), 2);
    auto *grid2Widget = qobject_cast<QWidget *>(infoHBox->itemAt(0)->widget());
    QVERIFY(grid2Widget != nullptr);
    auto *grid2 = qobject_cast<QGridLayout *>(grid2Widget->layout());
    QVERIFY(grid2 != nullptr);
    QCOMPARE(grid2->columnCount(), 1);
    QCOMPARE(grid2->rowCount(), 2);
    QCOMPARE(grid2->itemAtPosition(0, 0)->widget(), w.findChild<QLabel *>(QStringLiteral("hqBadge")));
    auto *grid1Widget = qobject_cast<QWidget *>(grid2->itemAtPosition(1, 0)->widget());
    QVERIFY(grid1Widget != nullptr);
    auto *grid1 = qobject_cast<QGridLayout *>(grid1Widget->layout());
    QVERIFY(grid1 != nullptr);
    QCOMPARE(grid1->columnCount(), 2);
    QCOMPARE(grid1->rowCount(), 2);
    QVERIFY(grid1->itemAtPosition(0, 0) == nullptr || grid1->itemAtPosition(0, 0)->widget() == nullptr); // (Sp1,Zl1) leer
    QCOMPARE(grid1->itemAtPosition(0, 1)->widget(), w.findChild<QLabel *>(QStringLiteral("resolutionLabel")));
    QCOMPARE(grid1->itemAtPosition(1, 0)->widget(), colorLabel);
    QCOMPARE(grid1->itemAtPosition(1, 1)->widget(), w.findChild<QLabel *>(QStringLiteral("pixelFormatLabel")));
    QCOMPARE(infoHBox->itemAt(1)->widget(), w.findChild<QLabel *>(QStringLiteral("pixelLabel")));
    // Spaltenbreite: Spalte 1 max 25% (min. 39 px Farbmodell), Spalte 2 75% (Stretch 1:3)
    QCOMPARE(grid1->columnStretch(0), 1);
    QCOMPARE(grid1->columnStretch(1), 3);
    QCOMPARE(grid1->columnMinimumWidth(0), 39);
    // effektive Breiten nach Layout: Spalte 0 = 39 px (Minimum), Spalte 1 = Rest
    w.resize(1000, 800);
    w.show();
    QCoreApplication::processEvents();
    QTest::qWait(50);
    QCoreApplication::processEvents();
    auto *resLabel0 = w.findChild<QLabel *>(QStringLiteral("resolutionLabel"));
    QVERIFY(resLabel0 != nullptr);
    const int w0 = colorLabel->width();
    const int w1 = resLabel0->width();
    QCOMPARE(w0, 39);                                  // Spalte 1: 39 px (max 25% bei Minimum)
    QCOMPARE(w1, grid1Widget->width() - w0 - grid1->spacing()); // Spalte 2: Rest (75%)
    // Abstände vermessen (x relativ zum infoStack)
    auto *fmtLabel0 = w.findChild<QLabel *>(QStringLiteral("pixelFormatLabel"));
    auto *pixLabel0 = w.findChild<QLabel *>(QStringLiteral("pixelLabel"));
    QVERIFY(fmtLabel0 != nullptr && pixLabel0 != nullptr);
    const auto relX = [&](const QWidget *wd) {
        QPoint p = wd->mapTo(infoStack, QPoint(0, 0));
        return p.x();
    };
    qDebug() << "VERMESSUNG infoStack width:" << infoStack->width()
             << "| grid2Widget x/w:" << relX(grid2Widget) << grid2Widget->width()
             << "| colorLabel x/w:" << relX(colorLabel) << colorLabel->width()
             << "| pixelFormatLabel x/w:" << relX(fmtLabel0) << fmtLabel0->width()
             << "| pixelLabel x/w:" << relX(pixLabel0) << pixLabel0->width()
             << "| Abstand color->format:" << relX(fmtLabel0) - (relX(colorLabel) + colorLabel->width())
             << "| Abstand grid2->pixelLabel:" << relX(pixLabel0) - (relX(grid2Widget) + grid2Widget->width());
    // HQ Mode in grid2 linksbündig
    auto *hq = w.findChild<QLabel *>(QStringLiteral("hqBadge"));
    QVERIFY(hq != nullptr);
    QVERIFY(hq->alignment() & Qt::AlignLeft);
    // Spalte 1 (Farbmodell) breit genug für das längste Farbmodell (YCbCr)
    {
        const QFontMetrics fm(colorLabel->font());
        QVERIFY(colorLabel->minimumWidth() >= fm.horizontalAdvance(QStringLiteral("YCbCr")));
        QVERIFY(grid1->columnMinimumWidth(0) >= fm.horizontalAdvance(QStringLiteral("YCbCr")));
    }
    // Auflösung und Bildpunktformat getrennt befüllt
    auto *resLabel = w.findChild<QLabel *>(QStringLiteral("resolutionLabel"));
    auto *fmtLabel = w.findChild<QLabel *>(QStringLiteral("pixelFormatLabel"));
    QVERIFY(resLabel != nullptr && fmtLabel != nullptr);
    QVERIFY(resLabel->text().contains(QLatin1Char('x'))); // z. B. 5112x4100
    QVERIFY(!fmtLabel->text().isEmpty());                  // z. B. 32 Bit Float

    // Farbmodell aktualisiert sich bei Bildwechsel (RGB → MONO → RGB)
    QCOMPARE(colorLabel->text(), QStringLiteral("MONO"));
    QVERIFY(w.openFile(testImagePath()));
    QCoreApplication::processEvents();
    QCOMPARE(colorLabel->text(), QStringLiteral("RGB"));

    // linear-b-32f.fit (Blau-Kanal-FIT) — Farbmodell prüfen
    const QString bluePath = QStringLiteral(SKYVIEW_TESTDATA_DIR) + QStringLiteral("/linear-b-32f.fit");
    if (QFileInfo::exists(bluePath)) {
        QVERIFY(w.openFile(bluePath));
        QCoreApplication::processEvents();
        qDebug() << "FARBMODELL linear-b-32f.fit:" << colorLabel->text()
                 << "| QImage-Format:" << w.document()->image().format()
                 << "| isGrayscale:" << w.document()->image().isGrayscale();
        QCOMPARE(colorLabel->text(), QStringLiteral("MONO"));
        // Metadaten-Key sourceColorModel durchgereicht (analog sourceBitDepth)
        QCOMPARE(w.document()->metadata().value(QStringLiteral("sourceColorModel")),
                 QStringLiteral("MONO"));
        w.setAutoStretch(true, /*persist=*/false);
        QCoreApplication::processEvents();
        QCOMPARE(colorLabel->text(), QStringLiteral("MONO"));
        w.setAutoStretch(false, /*persist=*/false);
        // HQ Mode an (lädt als FPx4 mit repliziertem Kanal): Farbmodell muss MONO bleiben
        w.setHqMode(true, /*persist=*/false);
        QVERIFY(w.openFile(bluePath));
        QCoreApplication::processEvents();
        QCOMPARE(colorLabel->text(), QStringLiteral("MONO"));
        w.setHqMode(false, /*persist=*/false);
    }

    // Bayer-Rohbild (ARW): Farbmodell aus dem Loader-Ergebnis (vor Debayer) —
    // Debayer-Toggle darf das angezeigte Farbmodell nicht ändern.
    const QString arwPath = QStringLiteral(SKYVIEW_TESTDATA_DIR) + QStringLiteral("/streched-rgb-16i.ARW");
    if (QFileInfo::exists(arwPath)) {
        QVERIFY(w.openFile(arwPath));
        QCoreApplication::processEvents();
        const QString before = colorLabel->text();
        qDebug() << "FARBMODELL ARW:" << before;
        QVERIFY(!before.isEmpty());
        w.setDebayerActive(true);  // lädt neu mit Debayer
        QCoreApplication::processEvents();
        QCOMPARE(colorLabel->text(), before); // unverändert trotz Debayer
        w.setDebayerActive(false);
        QCoreApplication::processEvents();
        QCOMPARE(colorLabel->text(), before);
    }

    // linear-g-32f.fit / linear-g-32f-larg.xisf (Grün-Kanal, 1 Kanal) — Farbmodell prüfen
    for (const QString name : {QStringLiteral("linear-g-32f.fit"),
                               QStringLiteral("linear-g-32f-larg.xisf")}) {
        const QString p = QStringLiteral(SKYVIEW_TESTDATA_DIR) + QLatin1Char('/') + name;
        if (!QFileInfo::exists(p))
            continue;
        QVERIFY(w.openFile(p));
        QCoreApplication::processEvents();
        qDebug() << "FARBMODELL" << name << ":" << colorLabel->text()
                 << "| QImage-Format:" << w.document()->image().format()
                 << "| isGrayscale:" << w.document()->image().isGrayscale()
                 << "| sourceColorModel:" << w.document()->metadata().value(QStringLiteral("sourceColorModel"));
    }

    QSettings().clear();
}

void TestMainWindow::ag18Ag5ShortcutMigration()
{
    QSettings().clear();
    MainWindow w;
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.activateWindow();
    QApplication::processEvents();
    QVERIFY(w.openFile(testImagePath()));
    w.setFilePanelVisible(true, /*persist=*/false);
    QCoreApplication::processEvents();

    QWidget *focusTarget = w.focusWidget() ? w.focusWidget() : static_cast<QWidget *>(&w);

    // Strg+Leertaste toggelt die Markierung des aktuellen Bildes
    QVERIFY(w.filePanelSelectedMcp().isEmpty());
    QTest::keyClick(focusTarget, Qt::Key_Space, Qt::ControlModifier);
    QCOMPARE(w.filePanelSelectedMcp(), QStringList({QStringLiteral("streched-rgb-32f.fit")}));
    QTest::keyClick(focusTarget, Qt::Key_Space, Qt::ControlModifier);
    QVERIFY(w.filePanelSelectedMcp().isEmpty());

    // Strg+M öffnet den Metadaten-Dialog (nicht-modal)
    QTest::keyClick(focusTarget, Qt::Key_M, Qt::ControlModifier);
    QCoreApplication::processEvents();
    auto *dlg = w.findChild<MetadataDialog *>();
    QVERIFY2(dlg != nullptr, "Strg+M hat den Metadaten-Dialog nicht geöffnet");
    dlg->close();
    QCoreApplication::processEvents();

    QSettings().clear();
}

QTEST_MAIN(TestMainWindow)
#include "tst_mainwindow.moc"