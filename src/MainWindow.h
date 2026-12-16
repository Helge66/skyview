#pragma once

#include <memory>

#include <QMainWindow>

#include "MtfStretch.h" // Phase 4: MTF-Parameter

class IImageLoader;
class ImageDocument;
class ImageView;
class StretchDialog;
class QAction;
class QCheckBox;
class QScrollArea;
class QTimer;
class HistogramWidget;

// Hauptfenster: Menüleiste oben, Werkzeugleiste unten (Platzhalter),
// Bildanzeigebereich zentral (AG2, plan.md).
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    // Lädt eine Bilddatei über die Dateizugriff-Schnittstelle.
    // Bei Fehler erscheint der Klartext-Fehlerdialog (AG1); Rückgabe false.
    // Ist das aktuelle Bild dirty, wird vorher bestätigungspflichtig gefragt (AG5).
    bool openFile(const QString &path);

    // Speichert das aktuelle Bild (AG3/AG6). saveTo(path) mit Überschreib-Rückfrage.
    bool save();
    bool saveAs();
    bool saveTo(const QString &path);

    // Arbeitsverzeichnis (AG4): Verzeichnis der zuletzt geöffneten Datei.
    QString workingDirectory() const { return m_workingDir; }

    // Formatfilter des Öffnen-Dialogs: unterstützte Bildformate (Extension),
    // während der Auswahl auf alle Formate (*) umstellbar (mission.md Kernprinzip 4).
    static QString openFileFilter();

    // Rückfrage-Logik AG5 (testbar): true, wenn ungespeicherte Manipulationen vorliegen.
    static bool hasUnsavedChanges(const ImageDocument *document);

    // Hilfe → Über skyview (AG6): Versionsnummer und Programminformation.
    static QString versionString();
    static QString aboutText();
    void showAbout();

    // Phase 4: Manueller Stretch / Autostretch (testbar ohne modalen Dialog).
    void openStretchDialog();
    void applyManualStretch(const MtfStretch::Parameters &p, int channelMask); // Live-Vorschau ab Arbeitsbild
    void applyIterativeStretch(const MtfStretch::Parameters &p, int channelMask); // „Anwenden": kumulativ
    void setAutoStretch(bool on);
    bool autoStretch() const { return m_autoStretch; }
    void setLinkedAutoStretch(bool on); // „Linked": Autostretch verkettet (an) / ungerkettet (aus)
    bool linkedAutoStretch() const { return m_linkedAutoStretch; }
    const ImageDocument *document() const { return m_document.get(); } // für Tests

protected:
    void closeEvent(QCloseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override; // Phase 6 AG2: Overlay unten verankern

private:
    void setupMenuBar();
    void setupToolBar();
    void setupViewShortcuts(); // Phase 6 AG1: Kurzbefehle regelkonform Strg+1–4/Strg+P/Strg+A
    void setupHistogramOverlay(); // Phase 6 AG2: Histogramm-Overlay im Hauptfenster
    void applyInitialGeometry();
    void refreshView();
    void scheduleHistogramUpdate(); // Phase 6 AG2: Debounce 300 ms (Querschnitt)
    void updateHistogramOverlay();   // Phase 6 AG2: Histogramm des angezeigten Bildes
    void setHistogramOverlayVisible(bool on);
    void setHistogramLogScale(bool on);
    void repositionHistogramOverlay();

    ImageView *m_view = nullptr;
    std::unique_ptr<ImageDocument> m_document; // temporäres Bild (GUI-Schnittstelle)
    QString m_workingDir;                        // Arbeitsverzeichnis (AG4)
    QImage m_pristine;                           // Phase 4: unverändertes Bild (Autostretch-Abschaltung)
    QImage m_stretchBase;                        // Phase 4: kumulatives Arbeitsbild der MTF-Sitzung
    bool m_iterativeApplied = false;             // Phase 4: mindestens eine „Anwenden"-Runde
    bool m_autoStretch = false;                  // Phase 4: Autostretch aktiv
    QCheckBox *m_autoStretchCheck = nullptr;      // Phase 6 AG1: Checkbox Einstellungen → Autostretch (Sync mit Strg+A)
    bool m_linkedAutoStretch = false;             // Einstellungen „Linked": Default aus = ungerkettet
    StretchDialog *m_stretchDialog = nullptr;     // Phase 5: MTF-Fenster (Histogramm-Preview)

    // Phase 6 AG2: Histogramm-Overlay im Hauptfenster (Einstellungen → Overlay → Histogramm)
    QScrollArea *m_scrollArea = nullptr;
    HistogramWidget *m_histogramOverlay = nullptr;
    QAction *m_histogramToggleAction = nullptr;    // Information → Histogramm (an/aus)
    QCheckBox *m_histogramVisibleCheck = nullptr;  // Einstellungen → Overlay → Histogramm
    QCheckBox *m_histogramLogCheck = nullptr;
    QTimer *m_histogramTimer = nullptr;            // Debounce 300 ms
    bool m_histogramVisible = false;               // Default aus (persistiert QSettings)
    bool m_histogramLog = false;                   // Default linear (persistiert QSettings)
};
