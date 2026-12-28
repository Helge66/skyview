#pragma once

#include <QWidget>

class QTreeWidget;
class QTreeWidgetItem;

// Phase 12 AG6 (Kernprinzip 9): Bilddatei-Fenster rechts — Liste der Bilddateien
// im Arbeitsverzeichnis, sortierbar nach Name und Dateityp, Markierung des
// aktuell angezeigten Bilds, Klick lädt die Datei.
class FilePanelWidget : public QWidget
{
    Q_OBJECT

public:
    explicit FilePanelWidget(QWidget *parent = nullptr);

    // Liste neu aufbauen (Dateinamen relativ zum Arbeitsverzeichnis) und den
    // aktuell angezeigten Eintrag markieren (leer = keine Markierung).
    void refresh(const QStringList &fileNames, const QString &currentFileName);

    QTreeWidget *tree() const { return m_tree; } // für Tests

signals:
    void fileSelected(const QString &fileName); // Klick auf einen Eintrag

private:
    QTreeWidget *m_tree = nullptr;
};
