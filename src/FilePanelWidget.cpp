#include "FilePanelWidget.h"

#include <QFileInfo>
#include <QHeaderView>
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

    // Klick auf einen Eintrag -> Datei laden (Voller Dateiname in UserRole)
    connect(m_tree, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem *item, int) {
        if (item)
            emit fileSelected(item->data(0, Qt::UserRole).toString());
    });
}

void FilePanelWidget::refresh(const QStringList &fileNames, const QString &currentFileName)
{
    // Markierung und Signale beim Neuaufbau unterdrücken
    const QSignalBlocker blocker(m_tree);
    m_tree->clear();
    QTreeWidgetItem *currentItem = nullptr;
    for (const QString &name : fileNames) {
        const QString suffix = QFileInfo(name).suffix().toUpper();
        auto *item = new QTreeWidgetItem({ name, suffix });
        item->setData(0, Qt::UserRole, name);
        item->setToolTip(0, name);
        m_tree->addTopLevelItem(item);
        if (name == currentFileName)
            currentItem = item;
    }
    m_tree->sortItems(0, Qt::AscendingOrder);
    if (currentItem) {
        m_tree->setCurrentItem(currentItem); // Markierung = aktuell angezeigtes Bild
        m_tree->scrollToItem(currentItem);
    }
}
