#include "HistoryDialog.h"

#include <QDialogButtonBox>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

HistoryDialog::HistoryDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Historie"));
    auto *layout = new QVBoxLayout(this);
    m_list = new QListWidget(this);
    layout->addWidget(m_list);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Apply | QDialogButtonBox::Close, this);
    layout->addWidget(buttons);
    // „Anwenden" (Apply) links, „Schließen" (Close) rechts
    connect(buttons->button(QDialogButtonBox::Apply), &QPushButton::clicked, this, [this] {
        const int index = selectedIndex();
        if (index >= 0) {
            emit applyRequested(index);
            accept(); // Phase 11: nach „Anwenden" (Änderung) Dialog schließen
        }
    });
    connect(buttons->button(QDialogButtonBox::Close), &QPushButton::clicked, this, &QDialog::reject);

    m_list->setSelectionMode(QAbstractItemView::SingleSelection);
    if (!m_list->count())
        return;
    m_list->setCurrentRow(0);
}

void HistoryDialog::setHistory(const QList<Manipulation> &history)
{
    // Phase 11: umgekehrte Chronologie — jüngster Eintrag oben (Zeile 0).
    // UserRole speichert den echten History-Index (count-1-row).
    m_list->clear();
    for (int i = history.size() - 1; i >= 0; --i) {
        auto *item = new QListWidgetItem(
            QStringLiteral("#%1: %2").arg(i + 1).arg(history.at(i).description()));
        item->setData(Qt::UserRole, i);
        m_list->addItem(item);
    }
    if (m_list->count())
        m_list->setCurrentRow(0); // jüngster Stand vorausgewählt

    // Größe: alle Infos lesbar (Mindestbreite) und maximal 10 Zeilen sichtbar,
    // erst danach Rollbalken.
    m_list->setMinimumWidth(480);
    if (m_list->count()) {
        const int rowH = m_list->sizeHintForRow(0);
        m_list->setMaximumHeight(10 * rowH + 2 * m_list->frameWidth());
    }
}

int HistoryDialog::selectedIndex() const
{
    const QList<QListWidgetItem *> sel = m_list->selectedItems();
    if (sel.isEmpty())
        return -1;
    return sel.first()->data(Qt::UserRole).toInt(); // echter History-Index
}
