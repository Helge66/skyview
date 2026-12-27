#pragma once

#include <QDialog>
#include <QList>

#include "OriginalDocument.h" // Manipulation

class QListWidget;
class QListWidgetItem;

// Phase 11 AG5: Dialog „Historie" (Menü Funktionen → erster Eintrag).
// Zeigt die chronologische Liste der Manipulationen (Typ + Parameter) des
// aktuellen Bildes. „Anwenden" am gewählten Stand -> applyRequested(index);
// „Schließen" schließt den Dialog.
class HistoryDialog : public QDialog
{
    Q_OBJECT

public:
    explicit HistoryDialog(QWidget *parent = nullptr);

    void setHistory(const QList<Manipulation> &history); // chronologisch
    int selectedIndex() const; // -1, wenn kein Eintrag gewählt

signals:
    void applyRequested(int index); // „Anwenden" am gewählten Änderungsstand

private:
    QListWidget *m_list = nullptr;
};
