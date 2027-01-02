// Unit-Tests für Phase 12 (Kernprinzip 9/10): Bilddateifenster — Markieren
// (Strg+Klick / Strg+M), Löschen (Entf + Rückfrage), Verschieben (Strg+V).
#include <QtTest>
#include <QAction>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>
#include <QToolBar>
#include <QTreeWidget>

#include "FilePanelWidget.h"
#include "ImageDocument.h"
#include "MainWindow.h"

static QString testImagePath()
{
    const QString viaFind = QFINDTESTDATA("../testdata/streched-rgb-32f.fit");
    return !viaFind.isEmpty() ? viaFind : QStringLiteral("testdata/streched-rgb-32f.fit");
}

static QTreeWidgetItem *findItem(QTreeWidget *tree, const QString &name)
{
    for (int i = 0; i < tree->topLevelItemCount(); ++i)
        if (tree->topLevelItem(i)->text(0) == name)
            return tree->topLevelItem(i);
    return nullptr;
}

class TestFilePanel : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void selectionToggleByCtrlClick();      // AG3: Strg + linke Maustaste toggelt, lädt nicht
    void selectionToggleCurrentImage();     // AG3: Strg+M toggelt das aktuell angezeigte Bild
    void selectionPersistsAcrossRefresh();  // AG1: Markierung bleibt über Bildwechsel erhalten
    void selectionClearedOnWorkingDirChange(); // Ergänzung 2026-12-29: Arbeitsverzeichnis-Wechsel demarkiert alles
    void selectionDistinctFromCurrentImage();  // Ergänzung 2026-12-29: Dateiauswahl vs. angezeigtes Bild unterscheidbar
    void toolbarOrderAndDisabledStates();      // Ergänzung 2026-12-29: Reihenfolge Auswahl/Arbeitsverz., Verschieben, Löschen; ausgegraut ohne Markierung
    void chooseWorkingDirButton();             // Ergänzung 2026-12-29: Arbeitsverzeichnis-Auswahl-Button wechselt das Arbeitsverzeichnis
    void ctrlDragMarksHoveredFiles();          // Ergänzung 2026-12-29: Strg+linke Maustaste+Ziehen markiert Überfahrene
    void contextMenuSelectAllDeselectAll();   // Ergänzung 2026-12-29: Kontextmenü rechte Maustaste — Alle markieren / Demarkiere alle
    void contextMenuSingleFileSignals();       // Ergänzung 2026-12-29: Kontextmenü — Löschen…/Verschieben… der Einzeldatei unter dem Cursor
    void deleteSingleFileWithConfirmation();    // Ergänzung 2026-12-29: Einzeldatei löschen mit/ohne Bestätigung
    void selectionHighlightedInList();     // AG1/AG3: markierte Einträge sichtbar hervorgehoben
    void removeFilesWithAndWithoutSelection(); // AG4: QFile::remove, leere Menge tut nichts
    void moveFilesToTargetDir();            // AG5: QFile::rename (verschieben, nicht kopieren)
    void mainWindowShortcutsAndButtons();   // AG2/AG3/AG4/AG5: Wiring Strg+M, Strg+V, Entf, Buttons
    void deleteSelectedWithConfirmation(); // AG4: Rückfrage positiv -> Dateien gelöscht, Liste neu
    void deleteNothingSelectedShowsHint();  // AG4: keine Markierung -> Hinweis, nichts gelöscht
    void ag9DirActivatedNavigates();       // Phase 17 AG9: Doppelklick/Enter auf Ordner/„.." emittiert dirSelected
};

void TestFilePanel::initTestCase()
{
    // Getrennte QSettings für Tests, damit keine echten User-Settings gelesen werden.
    QApplication::setOrganizationName(QStringLiteral("skyview-test"));
    QApplication::setApplicationName(QStringLiteral("skyview-test"));
    QSettings settings;
    settings.clear();
}

void TestFilePanel::selectionToggleByCtrlClick()
{
    // AG3: Strg + linke Maustaste auf einen Dateinamen toggelt die Markierung;
    // die Datei wird dabei NICHT geladen (fileSelected wird nicht emitted).
    FilePanelWidget panel;
    panel.resize(300, 400);
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));
    panel.refresh({ QStringLiteral("a.fit"), QStringLiteral("b.fit"), QStringLiteral("c.fit") },
                  QStringLiteral("b.fit"));

    QSignalSpy spy(&panel, &FilePanelWidget::fileSelected);
    auto *tree = panel.tree();
    QVERIFY(tree != nullptr);
    QTreeWidgetItem *itemA = findItem(tree, QStringLiteral("a.fit"));
    QVERIFY(itemA != nullptr);

    QTest::mouseClick(tree->viewport(), Qt::LeftButton, Qt::ControlModifier,
                      tree->visualItemRect(itemA).center());
    QVERIFY(panel.isFileSelected(QStringLiteral("a.fit")));   // markiert
    QCOMPARE(spy.count(), 0);                                   // nicht geladen
    QCOMPARE(panel.selectedFiles(), QStringList{ QStringLiteral("a.fit") });

    QTest::mouseClick(tree->viewport(), Qt::LeftButton, Qt::ControlModifier,
                      tree->visualItemRect(itemA).center());
    QVERIFY(!panel.isFileSelected(QStringLiteral("a.fit")));  // wieder demarkiert
    QCOMPARE(spy.count(), 0);

    // Normaler Klick (ohne Strg) lädt weiterhin die Datei
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, Qt::NoModifier,
                      tree->visualItemRect(itemA).center());
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.takeFirst().at(0).toString(), QStringLiteral("a.fit"));
}

void TestFilePanel::selectionToggleCurrentImage()
{
    // AG3 + Korrektur 2026-12-29: Strg+M toggelt die Markierung des Dateinamens
    // UNTER DEM MARKER (CurrentItem der Liste) — der Marker lässt sich per
    // Pfeiltasten Hoch/Runter unabhängig vom angezeigten Bild bewegen.
    FilePanelWidget panel;
    panel.refresh({ QStringLiteral("a.fit"), QStringLiteral("b.fit"), QStringLiteral("c.fit") },
                  QStringLiteral("a.fit")); // angezeigtes Bild = a.fit, Marker = a.fit
    QCOMPARE(panel.currentFileName(), QStringLiteral("a.fit"));
    QCOMPARE(panel.tree()->currentItem()->text(0), QStringLiteral("a.fit"));

    // Marker steht auf a.fit -> Strg+M markiert a.fit
    panel.toggleCurrentFileSelected();
    QVERIFY(panel.isFileSelected(QStringLiteral("a.fit")));
    panel.toggleCurrentFileSelected();
    QVERIFY(!panel.isFileSelected(QStringLiteral("a.fit")));

    // Marker per Pfeiltaste nach unten (unabhängig vom angezeigten Bild a.fit)
    QTest::keyClick(panel.tree(), Qt::Key_Down);
    QCOMPARE(panel.tree()->currentItem()->text(0), QStringLiteral("b.fit"));
    panel.toggleCurrentFileSelected();
    QVERIFY(panel.isFileSelected(QStringLiteral("b.fit")));  // unter dem Marker
    QVERIFY(!panel.isFileSelected(QStringLiteral("a.fit"))); // nicht das angezeigte Bild

    // Fallback: kein CurrentItem -> Dateiname des angezeigten Bildes (m_currentFile)
    panel.tree()->setCurrentItem(nullptr);
    panel.toggleCurrentFileSelected();
    QVERIFY(panel.isFileSelected(QStringLiteral("a.fit")));
}

void TestFilePanel::selectionPersistsAcrossRefresh()
{
    // AG1: Markierung bleibt über Bildwechsel (refresh mit anderem current) erhalten.
    FilePanelWidget panel;
    panel.refresh({ QStringLiteral("a.fit"), QStringLiteral("b.fit"), QStringLiteral("c.fit") },
                  QStringLiteral("a.fit"));
    panel.toggleFileSelected(QStringLiteral("a.fit"));
    panel.toggleFileSelected(QStringLiteral("c.fit"));
    panel.refresh({ QStringLiteral("a.fit"), QStringLiteral("b.fit"), QStringLiteral("c.fit") },
                  QStringLiteral("b.fit")); // Bildwechsel
    QVERIFY(panel.isFileSelected(QStringLiteral("a.fit")));
    QVERIFY(panel.isFileSelected(QStringLiteral("c.fit")));
    QVERIFY(!panel.isFileSelected(QStringLiteral("b.fit")));
    QCOMPARE(panel.selectedFiles(),
             (QStringList{ QStringLiteral("a.fit"), QStringLiteral("c.fit") }));
    // deselectFile entfernt die Markierung (z. B. nach Löschen/Verschieben)
    panel.deselectFile(QStringLiteral("a.fit"));
    QVERIFY(!panel.isFileSelected(QStringLiteral("a.fit")));
    QCOMPARE(panel.selectedFiles(), QStringList{ QStringLiteral("c.fit") });
}

void TestFilePanel::selectionClearedOnWorkingDirChange()
{
    // Ergänzung 2026-12-29: Beim Wechsel des Arbeitsverzeichnisses müssen alle
    // Markierungen in der Bilddateiliste demarkiert werden; innerhalb desselben
    // Arbeitsverzeichnisses (Bildwechsel < / >) bleibt die Markierung erhalten.
    QSettings settings;
    settings.clear();
    QTemporaryDir dirA;
    QVERIFY(dirA.isValid());
    QTemporaryDir dirB;
    QVERIFY(dirB.isValid());
    const QString src = testImagePath();
    QVERIFY(QFile::copy(src, dirA.filePath(QStringLiteral("a.fit"))));
    QVERIFY(QFile::copy(src, dirA.filePath(QStringLiteral("b.fit"))));
    QVERIFY(QFile::copy(src, dirB.filePath(QStringLiteral("x.fit"))));

    MainWindow w;
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QVERIFY(w.openFile(dirA.filePath(QStringLiteral("a.fit")), false, true));
    auto *panel = w.findChild<FilePanelWidget *>(QStringLiteral("filePanel"));
    QVERIFY(panel != nullptr);

    // Markierung in dirA setzen
    panel->toggleFileSelected(QStringLiteral("a.fit"));
    panel->toggleFileSelected(QStringLiteral("b.fit"));
    QCOMPARE(panel->selectedFiles().size(), 2);

    // Bildwechsel innerhalb von dirA: Markierung bleibt erhalten
    QVERIFY(w.openFile(dirA.filePath(QStringLiteral("b.fit")), false, true));
    QCOMPARE(panel->selectedFiles(),
             (QStringList{ QStringLiteral("a.fit"), QStringLiteral("b.fit") }));

    // Wechsel des Arbeitsverzeichnisses (Datei aus dirB öffnen): alle demarkiert
    QVERIFY(w.openFile(dirB.filePath(QStringLiteral("x.fit")), false, true));
    QVERIFY(panel->selectedFiles().isEmpty());
    QVERIFY(!panel->isFileSelected(QStringLiteral("a.fit")));
    auto *tree = panel->tree();
    QCOMPARE(tree->topLevelItemCount(), 1); // Liste = neues Arbeitsverzeichnis
    QVERIFY(!findItem(tree, QStringLiteral("x.fit"))->font(0).bold());
}

void TestFilePanel::selectionHighlightedInList()
{
    // AG1/AG3: markierte Einträge sind in der Liste sichtbar hervorgehoben (fett).
    FilePanelWidget panel;
    panel.refresh({ QStringLiteral("a.fit"), QStringLiteral("b.fit") }, QStringLiteral("a.fit"));
    auto *tree = panel.tree();
    QTreeWidgetItem *itemA = findItem(tree, QStringLiteral("a.fit"));
    QTreeWidgetItem *itemB = findItem(tree, QStringLiteral("b.fit"));
    QVERIFY(itemA != nullptr && itemB != nullptr);
    QVERIFY(!itemA->font(0).bold());
    panel.toggleFileSelected(QStringLiteral("a.fit"));
    QVERIFY(itemA->font(0).bold());   // hervorgehoben
    QVERIFY(!itemB->font(0).bold());  // nicht markiert: normal
    // Hervorhebung überdauert auch den Neuaufbau der Liste (refresh)
    panel.refresh({ QStringLiteral("a.fit"), QStringLiteral("b.fit") }, QStringLiteral("b.fit"));
    QVERIFY(findItem(tree, QStringLiteral("a.fit"))->font(0).bold());
}

void TestFilePanel::selectionDistinctFromCurrentImage()
{
    // Ergänzung 2026-12-29: Die Markierung markierter Dateien muss sich deutlich
    // von der Markierung des aktuell angezeigten Bildes (QTreeWidget-CurrentItem,
    // Style-Highlight QPalette::Highlight) unterscheiden. Umsetzung: markierte
    // Dateien = fett + Hintergrund QPalette::ToolTipBase (eigener Farbton).
    FilePanelWidget panel;
    panel.refresh({ QStringLiteral("a.fit"), QStringLiteral("b.fit") }, QStringLiteral("a.fit"));
    auto *tree = panel.tree();
    QTreeWidgetItem *itemA = findItem(tree, QStringLiteral("a.fit")); // aktuelles Bild
    QTreeWidgetItem *itemB = findItem(tree, QStringLiteral("b.fit"));
    QVERIFY(itemA != nullptr && itemB != nullptr);
    QCOMPARE(tree->currentItem(), itemA); // Markierung „angezeigtes Bild"

    panel.toggleFileSelected(QStringLiteral("b.fit"));
    // markierte Datei: fett + ToolTipBase-Hintergrund (NICHT Highlight wie CurrentItem)
    QVERIFY(itemB->font(0).bold());
    QCOMPARE(itemB->background(0).color(), panel.palette().color(QPalette::ToolTipBase));
    QVERIFY(itemB->background(0).color() != panel.palette().color(QPalette::Highlight));
    // nicht markierte Datei: weder fett noch eingefärbt
    QVERIFY(!itemA->font(0).bold());
    QVERIFY(itemA->background(0).style() == Qt::NoBrush);
}

void TestFilePanel::removeFilesWithAndWithoutSelection()
{
    // AG4: QFile::remove löscht die markierten Dateien; leere Markierung löscht nichts.
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString src = testImagePath();
    QVERIFY(QFile::copy(src, dir.filePath(QStringLiteral("a.fit"))));
    QVERIFY(QFile::copy(src, dir.filePath(QStringLiteral("b.fit"))));
    QVERIFY(QFile::copy(src, dir.filePath(QStringLiteral("c.fit"))));

    // ohne Markierung: nichts tun
    QCOMPARE(FilePanelWidget::removeFiles(dir.path(), {}), 0);
    QVERIFY(QFile::exists(dir.filePath(QStringLiteral("a.fit"))));

    // mit Markierung: nur die markierten Dateien löschen
    QCOMPARE(FilePanelWidget::removeFiles(dir.path(),
                                          { QStringLiteral("a.fit"), QStringLiteral("c.fit") }),
             2);
    QVERIFY(!QFile::exists(dir.filePath(QStringLiteral("a.fit"))));
    QVERIFY(QFile::exists(dir.filePath(QStringLiteral("b.fit"))));
    QVERIFY(!QFile::exists(dir.filePath(QStringLiteral("c.fit"))));
}

void TestFilePanel::moveFilesToTargetDir()
{
    // AG5: QFile::rename verschiebt (nicht kopieren) in den Zielordner.
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QTemporaryDir target;
    QVERIFY(target.isValid());
    const QString src = testImagePath();
    QVERIFY(QFile::copy(src, dir.filePath(QStringLiteral("a.fit"))));
    QVERIFY(QFile::copy(src, dir.filePath(QStringLiteral("b.fit"))));

    QCOMPARE(FilePanelWidget::moveFiles(dir.path(), target.path(),
                                         { QStringLiteral("a.fit") }),
             1);
    QVERIFY(!QFile::exists(dir.filePath(QStringLiteral("a.fit"))));        // Quelle weg
    QVERIFY(QFile::exists(target.filePath(QStringLiteral("a.fit"))));       // Ziel da (verschoben)
    QVERIFY(QFile::exists(dir.filePath(QStringLiteral("b.fit"))));          // nicht markiert: bleibt
}

void TestFilePanel::toolbarOrderAndDisabledStates()
{
    // Ergänzung 2026-12-29: Reihenfolge der Panel-Buttons = Arbeitsverzeichnis-
    // Auswahl, Verschieben, Löschen; Verschiebe-/Lösch-Button sind ausgegraut,
    // solange keine Bilddatei markiert ist.
    FilePanelWidget panel;
    panel.refresh({ QStringLiteral("a.fit"), QStringLiteral("b.fit") }, QStringLiteral("a.fit"));
    auto *bar = panel.toolBar();
    QVERIFY(bar != nullptr);
    const auto actions = bar->actions();
    QCOMPARE(actions.size(), 3);
    QCOMPARE(actions.at(0)->objectName(), QStringLiteral("chooseWorkingDirAction")); // 1. Auswahl Arbeitsverzeichnis
    QCOMPARE(actions.at(1)->objectName(), QStringLiteral("moveSelectedAction"));     // 2. Verschieben
    QCOMPARE(actions.at(2)->objectName(), QStringLiteral("deleteSelectedAction"));   // 3. Löschen
    QVERIFY(!actions.at(0)->icon().isNull()); // Ordner-Icon

    auto *moveAction = actions.at(1);
    auto *delAction = actions.at(2);
    // keine Markierung -> Verschieben und Löschen ausgegraut
    QVERIFY(!moveAction->isEnabled());
    QVERIFY(!delAction->isEnabled());
    QVERIFY(actions.at(0)->isEnabled()); // Arbeitsverzeichnis-Auswahl immer aktiv

    // Markierung setzen -> Buttons aktiv
    panel.toggleFileSelected(QStringLiteral("a.fit"));
    QVERIFY(moveAction->isEnabled());
    QVERIFY(delAction->isEnabled());

    // demarkieren -> wieder ausgegraut
    panel.toggleFileSelected(QStringLiteral("a.fit"));
    QVERIFY(!moveAction->isEnabled());
    QVERIFY(!delAction->isEnabled());

    // clearSelection (Arbeitsverzeichnis-Wechsel) graut ebenfalls aus
    panel.toggleFileSelected(QStringLiteral("b.fit"));
    QVERIFY(moveAction->isEnabled());
    panel.clearSelection();
    QVERIFY(!moveAction->isEnabled());
    QVERIFY(!delAction->isEnabled());

    // refresh ohne Markierung hält die Buttons ausgegraut
    panel.refresh({ QStringLiteral("a.fit"), QStringLiteral("b.fit") }, QStringLiteral("b.fit"));
    QVERIFY(!moveAction->isEnabled());
}

void TestFilePanel::chooseWorkingDirButton()
{
    // Ergänzung 2026-12-29: Arbeitsverzeichnis-Auswahl-Button im Bilddateifenster
    // emittiert chooseWorkingDirRequested; MainWindow::setWorkingDirectory wechselt
    // das Verzeichnis (Liste neu, Markierungen demarkiert, Bild bleibt geladen).
    QSettings settings;
    settings.clear();
    QTemporaryDir dirA;
    QVERIFY(dirA.isValid());
    QTemporaryDir dirB;
    QVERIFY(dirB.isValid());
    const QString src = testImagePath();
    QVERIFY(QFile::copy(src, dirA.filePath(QStringLiteral("a.fit"))));
    QVERIFY(QFile::copy(src, dirA.filePath(QStringLiteral("b.fit"))));
    QVERIFY(QFile::copy(src, dirB.filePath(QStringLiteral("x.fit"))));
    QVERIFY(QFile::copy(src, dirB.filePath(QStringLiteral("y.fit"))));

    // Phase 17 AG9: Unterverzeichnis innerhalb des Root anlegen — dorthin darf
    // das Arbeitsverzeichnis gewechselt werden (nicht außerhalb des Root).
    QVERIFY(QDir(dirA.path()).mkpath(QStringLiteral("sub")));
    QVERIFY(QFile::copy(src, dirA.filePath(QStringLiteral("sub/x.fit"))));

    MainWindow w;
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QVERIFY(w.openFile(dirA.filePath(QStringLiteral("a.fit")), false, true));
    // Datei/Öffnen: Root = Arbeitsverzeichnis = Verzeichnis der Datei
    QCOMPARE(w.rootDirectory(), dirA.path());
    QCOMPARE(w.workingDirectory(), dirA.path());
    w.setFilePanelVisible(true, /*persist=*/false);
    auto *panel = w.findChild<FilePanelWidget *>(QStringLiteral("filePanel"));
    QVERIFY(panel != nullptr);
    auto *tree = panel->tree();
    QCOMPARE(tree->topLevelItemCount(), 3); // a.fit, b.fit, sub (Ordner) — im Root KEIN „.."

    // Button-Klick emittiert das Signal (an einem eigenständigen Panel getestet,
    // damit der an MainWindow gekoppelte Dialog-Pfad nicht modal blockiert)
    FilePanelWidget standalone;
    QSignalSpy spy(&standalone, &FilePanelWidget::chooseWorkingDirRequested);
    QVERIFY(standalone.toolBar() != nullptr);
    standalone.toolBar()->actions().at(0)->trigger();
    QCOMPARE(spy.count(), 1);

    auto *bar = panel->toolBar();
    QVERIFY(bar != nullptr);

    // Arbeitsverzeichnis wechseln (in Unterverzeichnis des Root): Liste = neues
    // Verzeichnis inkl. „.."-Eintrag, Markierung demarkiert, Bild bleibt geladen
    panel->toggleFileSelected(QStringLiteral("a.fit"));
    QVERIFY(!panel->selectedFiles().isEmpty());
    w.setWorkingDirectory(dirA.filePath(QStringLiteral("sub")));
    QCOMPARE(QDir(w.workingDirectory()).canonicalPath(), QDir(dirA.filePath(QStringLiteral("sub"))).canonicalPath());
    QCOMPARE(tree->topLevelItemCount(), 2); // x.fit + „..“ (sub hat kein Unterverzeichnis)
    QVERIFY(findItem(tree, QStringLiteral("x.fit")) != nullptr);
    QVERIFY(findItem(tree, QStringLiteral("..")) != nullptr); // „..“ nur außerhalb des Root
    QVERIFY(panel->selectedFiles().isEmpty()); // demarkiert beim Verzeichniswechsel
    QCOMPARE(QFileInfo(w.document()->sourcePath()).fileName(), QStringLiteral("a.fit")); // Bild unverändert
    // Wechsel außerhalb des Root → abgelehnt (DirGuard)
    w.setWorkingDirectory(dirB.path());
    QCOMPARE(QDir(w.workingDirectory()).canonicalPath(), QDir(dirA.filePath(QStringLiteral("sub"))).canonicalPath());
    // Zurück ins Root: „.."-Eintrag verschwindet wieder
    w.setWorkingDirectory(dirA.path());
    QCOMPARE(tree->topLevelItemCount(), 3);
    QVERIFY(findItem(tree, QStringLiteral("..")) == nullptr); // im Root kein „.."
    // Verschiebe-/Lösch-Button wieder ausgegraut (keine Markierung im neuen Verzeichnis)
    QVERIFY(!bar->actions().at(1)->isEnabled());
    QVERIFY(!bar->actions().at(2)->isEnabled());
}

// Hilfsfunktion: Mausbewegung mit gedrückter linker Maustaste + Strg an den Viewport senden
static void ctrlDragMove(QWidget *viewport, const QPoint &pos)
{
    QMouseEvent move(QEvent::MouseMove, QPointF(pos), viewport->mapToGlobal(pos),
                     Qt::LeftButton, Qt::LeftButton, Qt::ControlModifier);
    QApplication::sendEvent(viewport, &move);
}

// Hilfsfunktion: Kontextmenü an Position pos aufbauen (ohne modales exec) und
// die Action mit dem Text-Fragment triggern; Rückgabe = ob die Action gefunden wurde
static bool triggerContextMenuAction(FilePanelWidget &panel, const QPoint &pos, const QString &actionText)
{
    QMenu *menu = panel.buildContextMenu(pos); // non-modal: direkt testbar
    bool found = false;
    for (QAction *a : menu->actions()) {
        if (a->text().contains(actionText)) {
            found = true;
            a->trigger();
            break;
        }
    }
    delete menu;
    return found;
}

void TestFilePanel::ctrlDragMarksHoveredFiles()
{
    // Ergänzung 2026-12-29: Strg + linke Maustaste + Überfahren (Ziehen) über
    // Bilddateinamen markiert alle überfahrenen Einträge (hinzufügen, nicht toggeln).
    FilePanelWidget panel;
    panel.resize(300, 400);
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));
    panel.refresh({ QStringLiteral("a.fit"), QStringLiteral("b.fit"), QStringLiteral("c.fit"),
                    QStringLiteral("d.fit") },
                  QStringLiteral("a.fit"));
    auto *tree = panel.tree();
    auto *viewport = tree->viewport();
    QTreeWidgetItem *itemA = findItem(tree, QStringLiteral("a.fit"));
    QTreeWidgetItem *itemC = findItem(tree, QStringLiteral("c.fit"));
    QVERIFY(itemA != nullptr && itemC != nullptr);

    // Strg + linke Maustaste auf a.fit drücken, dann über b.fit nach c.fit ziehen
    QTest::mousePress(viewport, Qt::LeftButton, Qt::ControlModifier,
                      tree->visualItemRect(itemA).center());
    ctrlDragMove(viewport, tree->visualItemRect(findItem(tree, QStringLiteral("b.fit"))).center());
    ctrlDragMove(viewport, tree->visualItemRect(itemC).center());
    QTest::mouseRelease(viewport, Qt::LeftButton, Qt::ControlModifier,
                        tree->visualItemRect(itemC).center());

    // alle überfahrenen Dateinamen (a, b, c) sind markiert, d.fit nicht
    QVERIFY(panel.isFileSelected(QStringLiteral("a.fit")));
    QVERIFY(panel.isFileSelected(QStringLiteral("b.fit")));
    QVERIFY(panel.isFileSelected(QStringLiteral("c.fit")));
    QVERIFY(!panel.isFileSelected(QStringLiteral("d.fit")));
    QCOMPARE(panel.selectedFiles().size(), 3);
    // Strg am Release -> itemClicked toggelt nur (lädt nicht): a.fit/c.fit bleiben markiert
    QVERIFY(panel.isFileSelected(QStringLiteral("a.fit")));
}

void TestFilePanel::contextMenuSelectAllDeselectAll()
{
    // Ergänzung 2026-12-29: Kontextmenü (rechte Maustaste) — „Alle markieren“
    // markiert alle Dateinamen der Liste, „Demarkiere alle“ demarkiert alle.
    FilePanelWidget panel;
    panel.resize(300, 400);
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));
    panel.refresh({ QStringLiteral("a.fit"), QStringLiteral("b.fit"), QStringLiteral("c.fit") },
                  QStringLiteral("a.fit"));
    auto *tree = panel.tree();
    QTreeWidgetItem *itemB = findItem(tree, QStringLiteral("b.fit"));
    QVERIFY(itemB != nullptr);
    const QPoint pos = tree->visualItemRect(itemB).center();

    QVERIFY(panel.selectedFiles().isEmpty());
    QVERIFY(triggerContextMenuAction(panel, pos, QStringLiteral("Alle markieren")));
    QCOMPARE(panel.selectedFiles().size(), 3); // alle markiert
    QVERIFY(panel.isFileSelected(QStringLiteral("a.fit")));
    QVERIFY(panel.isFileSelected(QStringLiteral("c.fit")));

    QVERIFY(triggerContextMenuAction(panel, pos, QStringLiteral("Alle entmarkieren")));
    QVERIFY(panel.selectedFiles().isEmpty()); // alle demarkiert
}

void TestFilePanel::contextMenuSingleFileSignals()
{
    // Ergänzung 2026-12-29: Kontextmenü — „Löschen…“/„Verschieben…“ beziehen sich
    // auf die Einzeldatei unter dem Cursor (Signal mit Dateiname).
    FilePanelWidget panel;
    panel.resize(300, 400);
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));
    panel.refresh({ QStringLiteral("a.fit"), QStringLiteral("b.fit"), QStringLiteral("c.fit") },
                  QStringLiteral("a.fit"));
    auto *tree = panel.tree();
    QTreeWidgetItem *itemB = findItem(tree, QStringLiteral("b.fit"));
    QVERIFY(itemB != nullptr);
    const QPoint pos = tree->visualItemRect(itemB).center();

    QSignalSpy delSpy(&panel, &FilePanelWidget::deleteFileRequested);
    QSignalSpy moveSpy(&panel, &FilePanelWidget::moveFileRequested);
    QVERIFY(triggerContextMenuAction(panel, pos, QStringLiteral("Löschen")));
    QCOMPARE(delSpy.count(), 1);
    QCOMPARE(delSpy.takeFirst().at(0).toString(), QStringLiteral("b.fit")); // unter dem Cursor
    QVERIFY(triggerContextMenuAction(panel, pos, QStringLiteral("Verschieben")));
    QCOMPARE(moveSpy.count(), 1);
    QCOMPARE(moveSpy.takeFirst().at(0).toString(), QStringLiteral("b.fit"));
}

void TestFilePanel::deleteSingleFileWithConfirmation()
{
    // Ergänzung 2026-12-29: Kontextmenü „Löschen…“ — Einzeldatei unter dem Cursor
    // wird nach Rückfrage gelöscht (Ja) bzw. bleibt bei „Nein“ erhalten.
    QSettings settings;
    settings.clear();
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString src = testImagePath();
    QVERIFY(QFile::copy(src, dir.filePath(QStringLiteral("a.fit"))));
    QVERIFY(QFile::copy(src, dir.filePath(QStringLiteral("b.fit"))));

    MainWindow w;
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QVERIFY(w.openFile(dir.filePath(QStringLiteral("b.fit")), false, true));
    w.setFilePanelVisible(true, /*persist=*/false);
    auto *panel = w.findChild<FilePanelWidget *>(QStringLiteral("filePanel"));
    QVERIFY(panel != nullptr);
    auto *tree = panel->tree();
    QCOMPARE(tree->topLevelItemCount(), 2);

    // „Nein“ in der Rückfrage -> Datei bleibt erhalten
    QTimer::singleShot(300, [] {
        if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget()))
            box->button(QMessageBox::No)->click();
    });
    w.deleteSingleFile(QStringLiteral("a.fit"));
    QVERIFY(QFile::exists(dir.filePath(QStringLiteral("a.fit"))));
    QCOMPARE(tree->topLevelItemCount(), 2);

    // „Ja“ in der Rückfrage -> Datei gelöscht, Liste aktualisiert
    QTimer::singleShot(300, [] {
        if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget()))
            box->button(QMessageBox::Yes)->click();
    });
    w.deleteSingleFile(QStringLiteral("a.fit"));
    QVERIFY(!QFile::exists(dir.filePath(QStringLiteral("a.fit"))));
    QCOMPARE(tree->topLevelItemCount(), 1);
}

void TestFilePanel::mainWindowShortcutsAndButtons()
{
    // AG2/AG3/AG4/AG5: Menüleiste des Panels mit Lösch-/Verschiebe-Button;
    // Shortcuts Strg+M (fensterweit), Strg+V (fensterweit), Entf (nur im Panel).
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
    w.setFilePanelVisible(true, /*persist=*/false);

    auto *panel = w.findChild<FilePanelWidget *>(QStringLiteral("filePanel"));
    QVERIFY(panel != nullptr);

    // AG2: eigene Menüleiste (QToolBar) mit Icon-Buttons
    auto *bar = panel->toolBar();
    QVERIFY(bar != nullptr);
    auto *delAction = bar->findChild<QAction *>(QStringLiteral("deleteSelectedAction"));
    auto *moveAction = bar->findChild<QAction *>(QStringLiteral("moveSelectedAction"));
    QVERIFY(delAction != nullptr);
    QVERIFY(moveAction != nullptr);
    QVERIFY(!delAction->icon().isNull());  // Lösch-Icon
    QVERIFY(!moveAction->icon().isNull()); // Verschiebe-Icon

    // Entf-Action hängt am Panel (WidgetWithChildrenShortcut)
    bool foundDelete = false;
    for (QAction *a : panel->actions())
        if (a->shortcut() == QKeySequence(Qt::Key_Delete)
            && a->shortcutContext() == Qt::WidgetWithChildrenShortcut)
            foundDelete = true;
    QVERIFY(foundDelete);

    // Strg+Leertaste (Markieren, Phase 18 AG5; zuvor Strg+M) und Strg+V als fensterweite Actions
    bool foundCtrlSpace = false, foundCtrlV = false;
    for (QAction *a : w.actions()) {
        if (a->shortcut() == QKeySequence(Qt::CTRL | Qt::Key_Space))
            foundCtrlSpace = true;
        if (a->shortcut() == QKeySequence(Qt::CTRL | Qt::Key_V))
            foundCtrlV = true;
    }
    QVERIFY(foundCtrlSpace);
    QVERIFY(foundCtrlV);

    // Strg+Leertaste toggelt die Markierung des Dateinamens unter dem Marker (b.fit)
    QVERIFY(!panel->isFileSelected(QStringLiteral("b.fit")));
    QTest::keyClick(panel->tree(), Qt::Key_Space, Qt::ControlModifier);
    QVERIFY(panel->isFileSelected(QStringLiteral("b.fit")));
    QTest::keyClick(panel->tree(), Qt::Key_Space, Qt::ControlModifier);
    QVERIFY(!panel->isFileSelected(QStringLiteral("b.fit")));

    // Korrektur 2026-12-29: Marker per Pfeiltaste bewegen (unabhängig vom
    // angezeigten Bild), Strg+Leertaste markiert den Dateinamen UNTER DEM MARKER
    QTest::keyClick(panel->tree(), Qt::Key_Down); // Marker: b.fit -> c.fit
    QCOMPARE(panel->tree()->currentItem()->text(0), QStringLiteral("c.fit"));
    QTest::keyClick(panel->tree(), Qt::Key_Space, Qt::ControlModifier);
    QVERIFY(panel->isFileSelected(QStringLiteral("c.fit")));   // unter dem Marker
    QVERIFY(!panel->isFileSelected(QStringLiteral("b.fit")));  // nicht das angezeigte Bild
    QCOMPARE(QFileInfo(w.document()->sourcePath()).fileName(),
             QStringLiteral("b.fit")); // angezeigtes Bild unverändert
    QTest::keyClick(panel->tree(), Qt::Key_Space, Qt::ControlModifier); // demarkieren
    QVERIFY(!panel->isFileSelected(QStringLiteral("c.fit")));

    // Strg+Klick auf a.fit markiert (und lädt nicht)
    auto *tree = panel->tree();
    QTreeWidgetItem *itemA = findItem(tree, QStringLiteral("a.fit"));
    QVERIFY(itemA != nullptr);
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, Qt::ControlModifier,
                      tree->visualItemRect(itemA).center());
    QVERIFY(panel->isFileSelected(QStringLiteral("a.fit")));
    QCOMPARE(QFileInfo(w.document()->sourcePath()).fileName(), QStringLiteral("b.fit"));

    // Markierung bleibt über Bildwechsel (< / >) erhalten: nächster Klick lädt
    // c.fit (b.fit -> c.fit, da jetzt drei Dateien), Markierung a.fit bleibt
    auto *nextBtn = w.findChild<QPushButton *>(QStringLiteral("nextBtn"));
    QVERIFY(nextBtn != nullptr);
    nextBtn->click();
    QTRY_COMPARE(QFileInfo(w.document()->sourcePath()).fileName(), QStringLiteral("c.fit"));
    QVERIFY(panel->isFileSelected(QStringLiteral("a.fit")));
}

void TestFilePanel::deleteSelectedWithConfirmation()
{
    // AG4: Löschen mit Rückfrage (positive Bestätigung) — Dateien weg, Liste aktualisiert.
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
    w.setFilePanelVisible(true, /*persist=*/false);
    auto *panel = w.findChild<FilePanelWidget *>(QStringLiteral("filePanel"));
    QVERIFY(panel != nullptr);
    auto *tree = panel->tree();
    QCOMPARE(tree->topLevelItemCount(), 3);

    panel->toggleFileSelected(QStringLiteral("a.fit"));
    panel->toggleFileSelected(QStringLiteral("c.fit"));

    // Rückfrage positiv bestätigen (Yes), sobald der modale Dialog erscheint
    QTimer::singleShot(300, [] {
        auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        QVERIFY(box != nullptr);
        QVERIFY(box->text().contains(QStringLiteral("a.fit"))); // Namen in der Rückfrage
        QVERIFY(box->text().contains(QStringLiteral("c.fit")));
        QVERIFY(box->button(QMessageBox::Yes) != nullptr);
        box->button(QMessageBox::Yes)->click();
    });
    w.deleteSelectedFiles(); // Entf / Lösch-Button

    QVERIFY(!QFile::exists(dir.filePath(QStringLiteral("a.fit"))));
    QVERIFY(!QFile::exists(dir.filePath(QStringLiteral("c.fit"))));
    QVERIFY(QFile::exists(dir.filePath(QStringLiteral("b.fit"))));
    // Liste aktualisiert + Markierung der gelöschten Einträge entfernt
    QCOMPARE(tree->topLevelItemCount(), 1);
    QCOMPARE(panel->selectedFiles(), QStringList{});
}

void TestFilePanel::deleteNothingSelectedShowsHint()
{
    // AG4 (User-Entscheid 2026-12-28): keine Datei markiert -> kurzer Hinweis, nichts tun.
    QSettings settings;
    settings.clear();
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString src = testImagePath();
    QVERIFY(QFile::copy(src, dir.filePath(QStringLiteral("a.fit"))));

    MainWindow w;
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QVERIFY(w.openFile(dir.filePath(QStringLiteral("a.fit")), false, true));
    w.setFilePanelVisible(true, /*persist=*/false);
    auto *panel = w.findChild<FilePanelWidget *>(QStringLiteral("filePanel"));
    QVERIFY(panel != nullptr);
    QVERIFY(panel->selectedFiles().isEmpty());

    // Hinweis-Dialoge (modal) automatisch schließen
    for (int ms : { 300, 800 }) {
        QTimer::singleShot(ms, [] {
            if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget()))
                box->accept();
        });
    }
    w.deleteSelectedFiles();
    w.moveSelectedFiles(); // ebenso: nichts markiert -> Hinweis, nichts verschoben

    QVERIFY(QFile::exists(dir.filePath(QStringLiteral("a.fit")))); // unverändert
    QCOMPARE(panel->tree()->topLevelItemCount(), 1);
}

void TestFilePanel::ag9DirActivatedNavigates()
{
    // Phase 17 AG9: Doppelklick/Enter (itemActivated) auf einen Verzeichniseintrag
    // emittiert dirSelected(name) — „..“ für den Aufwärts-Eintrag, sonst Ordnername.
    // (Die eigentliche Navigation übernimmt MainWindow::setWorkingDirectory.)
    FilePanelWidget panel;
    panel.refresh({QStringLiteral("a.fit")}, QStringLiteral("a.fit"),
                  {QStringLiteral("sub")}, /*showUpEntry=*/true);
    auto *tree = panel.tree();
    QVERIFY(findItem(tree, QStringLiteral("..")) != nullptr);
    QVERIFY(FilePanelWidget::isUpEntry(findItem(tree, QStringLiteral(".."))));
    QVERIFY(findItem(tree, QStringLiteral("sub")) != nullptr);
    QVERIFY(FilePanelWidget::isDirEntry(findItem(tree, QStringLiteral("sub"))));

    QSignalSpy spy(&panel, &FilePanelWidget::dirSelected);
    emit tree->itemActivated(findItem(tree, QStringLiteral("sub")), 0);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.takeFirst().at(0).toString(), QStringLiteral("sub"));
    emit tree->itemActivated(findItem(tree, QStringLiteral("..")), 0);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.takeFirst().at(0).toString(), QStringLiteral(".."));
    // Datei-Eintrag: kein dirSelected (lädt stattdessen über fileSelected)
    emit tree->itemActivated(findItem(tree, QStringLiteral("a.fit")), 0);
    QCOMPARE(spy.count(), 0);
    // im Root (showUpEntry=false) gibt es keinen „..“-Eintrag
    panel.refresh({QStringLiteral("a.fit")}, QStringLiteral("a.fit"), {}, /*showUpEntry=*/false);
    QVERIFY(findItem(tree, QStringLiteral("..")) == nullptr);
}

QTEST_MAIN(TestFilePanel)
#include "tst_filepanel.moc"
