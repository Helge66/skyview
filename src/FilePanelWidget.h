#pragma once

#include <QSet>
#include <QStringList>
#include <QWidget>

class QAction;
class QMenu;
class QToolBar;
class QTreeWidget;
class QTreeWidgetItem;

// Phase 12 (Kernprinzip 9/10): Bilddatei-Fenster rechts — Liste der Bilddateien
// im Arbeitsverzeichnis, sortierbar nach Name und Dateityp, Klick lädt die Datei.
// Markieren per Strg + linker Maustaste (Toggle) oder Strg+M (aktuelles Bild),
// Löschen (Entf / Lösch-Button) und Verschieben (Strg+V / Verschiebe-Button)
// der markierten Dateien über die eigene Menüleiste des Panels.
class FilePanelWidget : public QWidget
{
    Q_OBJECT

public:
    explicit FilePanelWidget(QWidget *parent = nullptr);

    // Liste neu aufbauen (Dateinamen relativ zum Arbeitsverzeichnis) und den
    // aktuell angezeigten Eintrag markieren (leer = keine Markierung).
    // Die Markierung markierter Dateien (m_selectedFiles) bleibt erhalten.
    // dirNames: Unterverzeichnisse des Arbeitsverzeichnisses — werden als Einträge
    // mit Typ „Ordner“ angezeigt, sind aber weder klickbar (laden nicht) noch
    // markierbar/löschbar/verschiebbar (IsDirRole = true).
    // Phase 17 AG9: showUpEntry = true fügt einen „.."-Eintrag hinzu (nur wenn das
    // Arbeitsverzeichnis NICHT das Root ist); Doppelklick/Enter auf „.." oder
    // einen Ordner emittiert dirSelected(name) — „..“ = eine Ebene höher.
    void refresh(const QStringList &fileNames, const QString &currentFileName,
                 const QStringList &dirNames = QStringList(), bool showUpEntry = false);

    static constexpr int IsDirRole = Qt::UserRole + 1; // Item-Daten-Rolle: Eintrag ist ein Verzeichnis
    static constexpr int IsUpRole = Qt::UserRole + 2;  // Phase 17 AG9: Eintrag ist der „..“-Eintrag
    static bool isDirEntry(const QTreeWidgetItem *item); // true, wenn Verzeichnis-Eintrag
    static bool isUpEntry(const QTreeWidgetItem *item);  // Phase 17 AG9: true, wenn „..“-Eintrag

    QTreeWidget *tree() const { return m_tree; }     // für Tests
    QToolBar *toolBar() const { return m_toolBar; }     // für Tests (Menüleiste des Panels)
    QMenu *buildContextMenu(const QPoint &pos);      // Kontextmenü aufbauen (für Tests, ohne exec)

    // AG1/AG3: Markierungszustand (nur Sitzung, nicht QSettings-persistiert)
    void toggleFileSelected(const QString &fileName);  // Toggle markiert/demarkiert
    bool isFileSelected(const QString &fileName) const;
    QStringList selectedFiles() const;                 // sortiert
    void deselectFile(const QString &fileName);
    void clearSelection();                             // alle Markierungen demarkieren (Arbeitsverzeichnis-Wechsel)
    void selectAllFiles();                             // alle Dateinamen der Liste markieren (Kontextmenü, Ergänzung 2026-12-29)
    void toggleCurrentFileSelected();                   // Datei unter dem Marker toggeln (Strg+M, Korrektur 2026-12-29)
    QString currentFileName() const { return m_currentFile; }

    // AG4/AG5 (testbar, ohne Dialog/Rückfrage): Dateien löschen bzw. verschieben
    // (nicht kopieren); Rückgabe = Anzahl der erfolgreich bearbeiteten Dateien.
    static int removeFiles(const QString &workingDir, const QStringList &fileNames);
    static int moveFiles(const QString &workingDir, const QString &targetDir,
                         const QStringList &fileNames);

signals:
    void fileSelected(const QString &fileName); // Klick auf einen Eintrag
    void chooseWorkingDirRequested();           // Root-Auswahl-Button (Ergänzung 2026-12-29; Phase 17 AG9: wählt das ROOT-Verzeichnis)
    void dirSelected(const QString &name);     // Phase 17 AG9: Doppelklick/Enter auf Verzeichniseintrag („..“ oder Ordnername)
    void deleteSelectedRequested();            // Lösch-Button / Entf (AG4)
    void moveSelectedRequested();              // Verschiebe-Button / Strg+V (AG5)
    // Kontextmenü (rechte Maustaste, Ergänzung 2026-12-29): Einzeldatei unter dem Cursor
    void deleteFileRequested(const QString &fileName);
    void moveFileRequested(const QString &fileName);

private:
    bool eventFilter(QObject *watched, QEvent *event) override; // Strg+Ziehen markiert Überfahrene
    void applySelectionLook(QTreeWidgetItem *item) const; // sichtbare Hervorhebung
    void updateActionStates(); // Verschiebe-/Lösch-Button ausgrauen, solange nichts markiert ist
    void showContextMenu(const QPoint &pos);   // Kontextmenü der Bilddateiliste

    QString m_contextFile; // Datei unter dem Cursor beim Kontextmenü
    bool m_ctrlDragging = false;         // Strg+linke Maustaste gedrückt (Ziehen)
    bool m_ctrlDragMoved = false;        // es gab eine Zug-Bewegung (kein reiner Klick)
    bool m_ctrlDragSuppressToggle = false; // nach Strg-Ziehen kein Toggle beim Release
    QString m_ctrlDragPressFile;         // Dateiname unter dem Cursor beim Strg+Press

    QTreeWidget *m_tree = nullptr;
    QToolBar *m_toolBar = nullptr;   // AG2: eigene Menüleiste des Bilddateifensters
    QAction *m_chooseDirAction = nullptr; // Ergänzung 2026-12-29: Arbeitsverzeichnis wählen (erster Button)
    QAction *m_moveAction = nullptr;      // AG2/AG5: Verschiebe-Button
    QAction *m_deleteAction = nullptr;    // AG2/AG4: Lösch-Button
    QSet<QString> m_selectedFiles;   // AG1: markierte Dateinamen (relativ zum Arbeitsverzeichnis)
    QString m_currentFile;           // aktuell angezeigtes Bild (in der Liste mitgeführt)
};
