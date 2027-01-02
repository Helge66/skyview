#pragma once

#include <QDialog>
#include <QMap>
#include <QString>

class ImageDocument;
class QLabel;
class QScrollArea;
class QFormLayout;

// Phase 18 AG3: Metadaten-Dialog (Information → Metadaten, Strg+M).
// Nicht-modal (Aufrufer: show()), nur lesend.
// Sektion „Info" (oben): Dateiname, relativer Pfad, Dateigröße (human-readable),
// Zeitstempel (lastModified). Sektion „Header": alle Header-Daten aus
// m_current->metadata() in einer scrollbaren Liste (QScrollArea + QFormLayout).
class MetadataDialog : public QDialog
{
    Q_OBJECT

public:
    explicit MetadataDialog(QWidget *parent = nullptr);

    // Befüllt den Dialog mit den Daten des Dokuments (Info aus sourcePath,
    // relativer Pfad gegen workingDir; Header aus metadata()).
    void setDocument(const ImageDocument *doc, const QString &workingDir);

    // Für Tests: Anzahl der Header-Zeilen und Info-Texte.
    int headerRowCount() const;
    QString headerKeyAt(int row) const;
    QString headerValueAt(int row) const;
    QString infoText(const QString &key) const;
    QScrollArea *headerScrollArea() const { return m_headerScroll; }

private:
    QLabel *m_fileNameLabel = nullptr;
    QLabel *m_relPathLabel = nullptr;
    QLabel *m_sizeLabel = nullptr;
    QLabel *m_modifiedLabel = nullptr;
    QScrollArea *m_headerScroll = nullptr;
    QWidget *m_headerContainer = nullptr;
    QFormLayout *m_headerLayout = nullptr;
};
