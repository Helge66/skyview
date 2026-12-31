#include "FilePanelWidget.h"

#include <QAction>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QHeaderView>
#include <QMenu>
#include <QMouseEvent>
#include <QStyle>
#include <QToolBar>
#include <QTreeWidget>
#include <QVBoxLayout>

FilePanelWidget::FilePanelWidget(QWidget *parent)
    : QWidget(parent)
{
    // User-Entscheid 2026-12-27: Hintergrund = Farbe der Letterbox-/Pillarbox-
    // Balken, d. h. System-Palette Window (wie Histogramm-Leiste und Viewport-
    // Balken; nur die Bildfläche ImageView ist schwarz).
    setAutoFillBackground(true);
    setBackgroundRole(QPalette::Window);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // Phase 12 AG2: eigene Menüleiste des Bilddateifensters. Reihenfolge der
    // Buttons (Ergänzung 2026-12-29): 1. Verzeichnis wählen (Ordner-Icon),
    // 2. Verschieben (Verschiebe-Icon), 3. Löschen (Lösch-Icon).
    // Phase 17 AG9: Button 1 wählt das ROOT-Arbeitsverzeichnis (User-only) —
    // das Arbeitsverzeichnis wechselt per Doppelklick/Enter auf Ordner/„..".
    m_toolBar = new QToolBar(this);
    m_toolBar->setObjectName(QStringLiteral("filePanelToolBar"));
    m_toolBar->setMovable(false);
    m_toolBar->setFloatable(false);
    m_toolBar->setIconSize(QSize(16, 16));
    m_chooseDirAction = m_toolBar->addAction(style()->standardIcon(QStyle::SP_DirOpenIcon),
                                              tr("Root-Verzeichnis wählen"));
    m_chooseDirAction->setObjectName(QStringLiteral("chooseWorkingDirAction"));
    m_chooseDirAction->setToolTip(tr("Root-Verzeichnis wählen (nur durch User; Arbeitsverzeichnis wechselt per Doppelklick im Panel)"));
    m_moveAction = m_toolBar->addAction(style()->standardIcon(QStyle::SP_ArrowForward),
                                       tr("Markierte Dateien verschieben"));
    m_moveAction->setObjectName(QStringLiteral("moveSelectedAction"));
    m_moveAction->setToolTip(tr("Markierte Dateien verschieben (Strg+V)"));
    m_deleteAction = m_toolBar->addAction(style()->standardIcon(QStyle::SP_TrashIcon),
                                          tr("Markierte Dateien löschen"));
    m_deleteAction->setObjectName(QStringLiteral("deleteSelectedAction"));
    m_deleteAction->setToolTip(tr("Markierte Dateien löschen (Entf)"));
    connect(m_chooseDirAction, &QAction::triggered, this, &FilePanelWidget::chooseWorkingDirRequested);
    connect(m_moveAction, &QAction::triggered, this, &FilePanelWidget::moveSelectedRequested);
    connect(m_deleteAction, &QAction::triggered, this, &FilePanelWidget::deleteSelectedRequested);
    layout->addWidget(m_toolBar);
    updateActionStates(); // Verschiebe-/Lösch-Button ausgegraut, solange nichts markiert ist

    m_tree = new QTreeWidget(this);
    m_tree->setObjectName(QStringLiteral("filePanelTree"));
    m_tree->setColumnCount(2);
    m_tree->setHeaderLabels({ tr("Name"), tr("Typ") });
    m_tree->setRootIsDecorated(false);   // flache Liste
    m_tree->setSortingEnabled(true);     // sortierbar nach Name und Dateityp
    m_tree->sortByColumn(0, Qt::AscendingOrder);
    m_tree->setUniformRowHeights(true);
    // Baum samt Viewport in derselben Balken-Farbe (System-Palette Window)
    m_tree->setAutoFillBackground(true);
    m_tree->setBackgroundRole(QPalette::Window);
    m_tree->viewport()->setAutoFillBackground(true);
    m_tree->viewport()->setBackgroundRole(QPalette::Window);
    m_tree->header()->setStretchLastSection(false);
    m_tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_tree->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    layout->addWidget(m_tree);

    // Klick auf einen Eintrag -> Datei laden (Voller Dateiname in UserRole).
    // Phase 12 AG3: Strg + linke Maustaste toggelt nur die Markierung (lädt nicht).
    connect(m_tree, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem *item, int) {
        if (!item || isDirEntry(item)) // Verzeichnisse weder laden noch markieren
            return;
        const QString name = item->data(0, Qt::UserRole).toString();
        if (QGuiApplication::keyboardModifiers() & Qt::ControlModifier) {
            // Nach einem Strg-Ziehen (Drag) darf der Release-Klick nicht toggeln
            if (m_ctrlDragSuppressToggle)
                m_ctrlDragSuppressToggle = false;
            else
                toggleFileSelected(name); // Strg + Klick: Toggle markiert/demarkiert
        } else {
            emit fileSelected(name);
        }
    });
    // Phase 17 AG9: Doppelklick/Enter (itemActivated) auf Verzeichniseintrag
    // wechselt das Arbeitsverzeichnis — „..“ eine Ebene höher, Ordner hinein.
    connect(m_tree, &QTreeWidget::itemActivated, this, [this](QTreeWidgetItem *item, int) {
        if (!item || !isDirEntry(item))
            return;
        emit dirSelected(item->data(0, Qt::UserRole).toString());
    });
    // Ergänzung 2026-12-29: Kontextmenü per rechter Maustaste über der Liste
    m_tree->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_tree, &QTreeWidget::customContextMenuRequested, this, &FilePanelWidget::showContextMenu);
    // Ergänzung 2026-12-29: Strg + linke Maustaste + Ziehen markiert die überfahrenen Dateinamen
    m_tree->viewport()->installEventFilter(this);
}

bool FilePanelWidget::isDirEntry(const QTreeWidgetItem *item)
{
    return item && item->data(0, IsDirRole).toBool();
}

bool FilePanelWidget::isUpEntry(const QTreeWidgetItem *item)
{
    // Phase 17 AG9: „..“-Eintrag (nur sichtbar, wenn Arbeitsverzeichnis ≠ Root).
    return item && item->data(0, IsUpRole).toBool();
}

bool FilePanelWidget::eventFilter(QObject *watched, QEvent *event)
{
    // Ergänzung 2026-12-29: Strg + linke Maustaste + Mauszeiger über Dateinamen
    // (Ziehen) markiert alle überfahrenen Einträge (hinzufügen, nicht toggeln).
    if (watched != m_tree->viewport())
        return QWidget::eventFilter(watched, event);
    if (event->type() == QEvent::MouseButtonPress) {
        auto *me = static_cast<QMouseEvent *>(event);
        m_ctrlDragging = (me->button() == Qt::LeftButton)
                         && (QGuiApplication::keyboardModifiers() & Qt::ControlModifier);
        m_ctrlDragMoved = false;
        m_ctrlDragPressFile.clear();
        if (m_ctrlDragging) {
            if (QTreeWidgetItem *item = m_tree->itemAt(me->pos()))
                if (!isDirEntry(item))
                    m_ctrlDragPressFile = item->data(0, Qt::UserRole).toString();
            // Press selbst markiert NICHT — sonst würde ein reiner Strg+Klick
            // (Press + Release-Toggle) die Markierung sofort wieder aufheben.
        }
    } else if (event->type() == QEvent::MouseMove) {
        auto *me = static_cast<QMouseEvent *>(event);
        if (m_ctrlDragging && (me->buttons() & Qt::LeftButton)) {
            if (!m_ctrlDragMoved) {
                m_ctrlDragMoved = true; // erst ab echter Zug-Bewegung: Release toggelt nicht
                // Startpunkt des Ziehens gehört zur Auswahl
                if (!m_ctrlDragPressFile.isEmpty()) {
                    m_selectedFiles.insert(m_ctrlDragPressFile);
                    for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
                        QTreeWidgetItem *it = m_tree->topLevelItem(i);
                        if (it && !isDirEntry(it) && it->data(0, Qt::UserRole).toString() == m_ctrlDragPressFile)
                            applySelectionLook(it);
                    }
                }
            }
            if (QTreeWidgetItem *item = m_tree->itemAt(me->pos())) {
                if (isDirEntry(item))
                    return QWidget::eventFilter(watched, event); // Verzeichnisse nicht markieren
                const QString name = item->data(0, Qt::UserRole).toString();
                if (!name.isEmpty() && !m_selectedFiles.contains(name)) {
                    m_selectedFiles.insert(name);
                    applySelectionLook(item);
                }
            }
            if (m_ctrlDragMoved)
                updateActionStates();
        }
    } else if (event->type() == QEvent::MouseButtonRelease) {
        // Erst nach echter Zug-Bewegung den Toggle beim Release unterdrücken;
        // ein reiner Strg+Klick toggelt weiterhin normal.
        m_ctrlDragSuppressToggle = m_ctrlDragMoved;
        m_ctrlDragging = false;
        m_ctrlDragMoved = false;
    }
    return QWidget::eventFilter(watched, event);
}

QMenu *FilePanelWidget::buildContextMenu(const QPoint &pos)
{
    // Kontextmenü der Bilddateiliste (rechte Maustaste): Alle markieren /
    // Demarkiere alle / Löschen… / Verschieben… (jeweils Einzeldatei unter dem Cursor).
    // Rückgabe: Menü (Aufrufer zeigt es per exec an bzw. testet es direkt).
    QTreeWidgetItem *item = m_tree->itemAt(pos);
    m_contextFile = item ? item->data(0, Qt::UserRole).toString() : QString();
    auto *menu = new QMenu(this);
    menu->setObjectName(QStringLiteral("filePanelContextMenu"));
    QAction *selectAllAction = menu->addAction(tr("Alle markieren"));
    QAction *deselectAllAction = menu->addAction(tr("Alle entmarkieren")); // Korrektur 2026-12-29
    menu->addSeparator();
    QAction *deleteAction = menu->addAction(tr("Löschen…"));
    QAction *moveAction = menu->addAction(tr("Verschieben…"));
    deleteAction->setEnabled(item != nullptr); // Einzeldatei nur unter dem Cursor
    moveAction->setEnabled(item != nullptr);
    connect(selectAllAction, &QAction::triggered, this, [this] { selectAllFiles(); });
    connect(deselectAllAction, &QAction::triggered, this, [this] { clearSelection(); });
    connect(deleteAction, &QAction::triggered, this, [this] {
        if (!m_contextFile.isEmpty())
            emit deleteFileRequested(m_contextFile);
    });
    connect(moveAction, &QAction::triggered, this, [this] {
        if (!m_contextFile.isEmpty())
            emit moveFileRequested(m_contextFile);
    });
    return menu;
}

void FilePanelWidget::showContextMenu(const QPoint &pos)
{
    QMenu *menu = buildContextMenu(pos);
    menu->exec(m_tree->viewport()->mapToGlobal(pos));
    menu->deleteLater();
}

void FilePanelWidget::refresh(const QStringList &fileNames, const QString &currentFileName,
                              const QStringList &dirNames, bool showUpEntry)
{
    // Markierung und Signale beim Neuaufbau unterdrücken
    const QSignalBlocker blocker(m_tree);
    m_tree->clear();
    m_currentFile = currentFileName;
    // Phase 17 AG9: „.."-Eintrag ganz oben, nur wenn das Arbeitsverzeichnis nicht
    // das Root ist (im Root wird „.." nicht angezeigt).
    if (showUpEntry) {
        auto *up = new QTreeWidgetItem({ QStringLiteral(".."), tr("Ordner") });
        up->setData(0, Qt::UserRole, QStringLiteral(".."));
        up->setData(0, IsDirRole, true);
        up->setData(0, IsUpRole, true);
        up->setIcon(0, style()->standardIcon(QStyle::SP_FileDialogToParent));
        up->setToolTip(0, tr("Eine Ebene höher (nur innerhalb des Root-Verzeichnisses)"));
        m_tree->addTopLevelItem(up);
    }
    QTreeWidgetItem *currentItem = nullptr;
    for (const QString &name : fileNames) {
        const QString suffix = QFileInfo(name).suffix().toUpper();
        auto *item = new QTreeWidgetItem({ name, suffix });
        item->setData(0, Qt::UserRole, name);
        item->setData(0, IsDirRole, false);
        item->setToolTip(0, name);
        applySelectionLook(item); // Phase 12 AG1: Markierung über Bildwechsel erhalten
        m_tree->addTopLevelItem(item);
        if (name == currentFileName)
            currentItem = item;
    }
    for (const QString &name : dirNames) {
        auto *item = new QTreeWidgetItem({ name, tr("Ordner") });
        item->setData(0, Qt::UserRole, name);
        item->setData(0, IsDirRole, true);
        item->setIcon(0, style()->standardIcon(QStyle::SP_DirIcon));
        item->setToolTip(0, name);
        m_tree->addTopLevelItem(item);
    }
    m_tree->sortItems(0, Qt::AscendingOrder);
    if (currentItem) {
        m_tree->setCurrentItem(currentItem); // Markierung = aktuell angezeigtes Bild
        m_tree->scrollToItem(currentItem);
    }
    updateActionStates();
}

void FilePanelWidget::toggleFileSelected(const QString &fileName)
{
    // Phase 12 AG3: Toggle — Eintrag in m_selectedFiles hinzufügen/entfernen.
    // Verzeichnisse (IsDirRole) sind nicht markierbar.
    if (fileName.isEmpty())
        return;
    for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
        QTreeWidgetItem *item = m_tree->topLevelItem(i);
        if (item && item->data(0, Qt::UserRole).toString() == fileName && isDirEntry(item))
            return;
    }
    if (m_selectedFiles.contains(fileName))
        m_selectedFiles.remove(fileName);
    else
        m_selectedFiles.insert(fileName);
    for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
        QTreeWidgetItem *item = m_tree->topLevelItem(i);
        if (item && item->data(0, Qt::UserRole).toString() == fileName)
            applySelectionLook(item);
    }
    updateActionStates();
}

bool FilePanelWidget::isFileSelected(const QString &fileName) const
{
    return m_selectedFiles.contains(fileName);
}

QStringList FilePanelWidget::selectedFiles() const
{
    QStringList list = m_selectedFiles.values();
    list.sort();
    return list;
}

void FilePanelWidget::deselectFile(const QString &fileName)
{
    if (m_selectedFiles.remove(fileName)) {
        for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
            QTreeWidgetItem *item = m_tree->topLevelItem(i);
            if (item && item->data(0, Qt::UserRole).toString() == fileName)
                applySelectionLook(item);
        }
        updateActionStates();
    }
}

void FilePanelWidget::clearSelection()
{
    // Phase 12 (Ergänzung 2026-12-29): Beim Wechsel des Arbeitsverzeichnisses
    // müssen alle Markierungen in der Bilddateiliste demarkiert werden.
    m_selectedFiles.clear();
    for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
        QTreeWidgetItem *item = m_tree->topLevelItem(i);
        if (item)
            applySelectionLook(item);
    }
    updateActionStates();
}

void FilePanelWidget::selectAllFiles()
{
    // Ergänzung 2026-12-29 (Kontextmenü „Alle markieren"): alle Dateinamen der Liste markieren — Verzeichnisse ausgenommen (nicht markierbar).
    for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
        QTreeWidgetItem *item = m_tree->topLevelItem(i);
        if (item && !isDirEntry(item))
            m_selectedFiles.insert(item->data(0, Qt::UserRole).toString());
    }
    for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
        QTreeWidgetItem *item = m_tree->topLevelItem(i);
        if (item)
            applySelectionLook(item);
    }
    updateActionStates();
}

void FilePanelWidget::toggleCurrentFileSelected()
{
    // Phase 12 AG3 + Korrektur 2026-12-29: Strg+M toggelt die Markierung des
    // Dateinamens UNTER DEM MARKER (CurrentItem der Liste) — der Marker kann
    // per Pfeiltasten Hoch/Runter oder Maus unabhängig vom angezeigten Bild
    // bewegt werden. Fallback (kein CurrentItem): das angezeigte Bild.
    QString name;
    if (const QTreeWidgetItem *cur = m_tree->currentItem())
        name = cur->data(0, Qt::UserRole).toString();
    if (name.isEmpty())
        name = m_currentFile;
    toggleFileSelected(name);
}

int FilePanelWidget::removeFiles(const QString &workingDir, const QStringList &fileNames)
{
    // Phase 12 AG4: Dateien via QFile::remove löschen; Rückgabe = Anzahl gelöscht.
    int removed = 0;
    for (const QString &name : fileNames)
        if (QFile::remove(QDir(workingDir).absoluteFilePath(name)))
            ++removed;
    return removed;
}

int FilePanelWidget::moveFiles(const QString &workingDir, const QString &targetDir,
                               const QStringList &fileNames)
{
    // Phase 12 AG5: Dateien via QFile::rename in den Zielordner verschieben
    // (nicht kopieren); Rückgabe = Anzahl verschoben.
    int moved = 0;
    for (const QString &name : fileNames) {
        const QString src = QDir(workingDir).absoluteFilePath(name);
        const QString dst = QDir(targetDir).absoluteFilePath(name);
        if (QFile::rename(src, dst))
            ++moved;
    }
    return moved;
}

void FilePanelWidget::updateActionStates()
{
    // Ergänzung 2026-12-29: Solange keine Bilddatei markiert ist, sind der
    // Verschiebe-Button und der Lösch-Button ausgegraut (disabled).
    const bool anySelected = !m_selectedFiles.isEmpty();
    m_moveAction->setEnabled(anySelected);
    m_deleteAction->setEnabled(anySelected);
}

void FilePanelWidget::applySelectionLook(QTreeWidgetItem *item) const
{
    // Phase 12 AG1/AG3: markierte Einträge sichtbar hervorheben — fett und mit
    // EIGENEM Hintergrund (ToolTipBase/ToolTipText), damit sich die Markierung
    // markierter Dateien (Ergänzung 2026-12-29) deutlich von der Markierung des
    // aktuell angezeigten Bildes (QTreeWidget-CurrentItem = Style-Highlight)
    // unterscheidet.
    const bool selected = m_selectedFiles.contains(item->data(0, Qt::UserRole).toString());
    QFont font = item->font(0);
    font.setBold(selected);
    item->setFont(0, font);
    if (selected) {
        item->setBackground(0, palette().color(QPalette::ToolTipBase));
        item->setForeground(0, palette().color(QPalette::ToolTipText));
    } else {
        item->setBackground(0, QBrush());
        item->setForeground(0, QBrush());
    }
}
