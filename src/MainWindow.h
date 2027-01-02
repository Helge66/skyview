#pragma once

#include <memory>

#include <QHash>
#include <QList>
#include <QMainWindow>
#include <QPointer>

#include "MtfStretch.h" // Phase 4: MTF-Parameter
#include "IImageWriter.h" // Phase 10 AG11: PixelFormat für saveTo
#include "OriginalDocument.h" // Phase 11 AG1: Originalbild + Manipulationshistorie

class IImageLoader;
class ImageDocument;
class ImageView;
class StretchDialog;
class HistoryDialog;
class MetadataDialog; // Phase 18 AG3
class QAction;
class QCheckBox;
class QComboBox;
class QMenu;
class QDoubleSpinBox;
class QLineEdit;
class QLabel;
class QPushButton;
class QScrollArea;
class QSpinBox;
class QSplitter;
class QTimer;
class QToolBar;
class QTranslator;
class HistogramWidget;
class FilePanelWidget;
class McpServer; // Phase 16 AG2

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
    // Phase 17 AG9: fromMcp=true (nur MCP-Tool skyview_open_image) — dann wird
    // dirguard/lastRoot NICHT persistiert (harte Regel: MCP ändert nie QSettings).
    // 2027-01-01: setRoot=true nur für Menü Datei → Öffnen und CLI-Dateiargument
    // ("Öffnen mit" aus dem Dateibrowser) — Root = Arbeitsverzeichnis = Dateiverzeichnis,
    // lastRoot wird persistiert. Klick im Bilddateifenster, Bildwechsel < / > und MCP
    // (setRoot=false) laden nur die Datei und ändern Root/lastRoot NICHT.
    bool openFile(const QString &path, bool fromMcp = false, bool setRoot = false);

    // Speichert das aktuelle Bild (AG3/AG6). saveTo(path) mit Überschreib-Rückfrage.
    // Phase 10 AG11: pixelFormat = Ziel-Pixelformat (Default Source = Einlese-Pixelformat).
    bool save();
    bool saveAs();
    bool saveTo(const QString &path, PixelFormat pixelFormat = PixelFormat::Source);

    // Arbeitsverzeichnis (AG4): Verzeichnis der zuletzt geöffneten Datei.
    QString workingDirectory() const { return m_workingDir; }
    // Phase 17 AG9: Root-Arbeitsverzeichnis — nur per GUI durch den User setzbar
    // (Button „Root-Verzeichnis wählen" / Datei → Öffnen), nie per MCP (DirGuard).
    QString rootDirectory() const { return m_rootDir; }
    QString rootDirectoryMcp() const { return m_rootDir; }   // Phase 17 AG9: Lesezugriff für skyview_get_root_dir
    void setRootDirectory(const QString &dir);             // User-only (DirGuard::checkSetRoot); setzt Root UND Arbeitsverzeichnis
    void chooseRootDirectory();                              // Ordner-Dialog „Root-Verzeichnis wählen" (ersetzt den früheren Arbeitsverzeichnis-Dialog)
    bool setWorkingDirectoryMcp(const QString &relPath);     // Phase 17 AG9: MCP-Tool skyview_set_working_dir (nur innerhalb Root)

    // Formatfilter des Öffnen-Dialogs: unterstützte Bildformate (Extension),
    // während der Auswahl auf alle Formate (*) umstellbar (mission.md Kernprinzip 4).
    static QString openFileFilter();

    // Rückfrage-Logik AG5 (testbar): true, wenn ungespeicherte Manipulationen vorliegen.
    static bool hasUnsavedChanges(const ImageDocument *document);

    // Hilfe → Über skyview (AG6): Versionsnummer und Programminformation.
    static QString versionString();
    static QString aboutText();
    void showAbout();
    // Phase 14: Hilfe → Handbuch (erster Eintrag) — zeigt manual.md gerendert an.
    void showManual();
    static QString manualFilePath();      // installiertes Lieferartefakt, Fallback Repo-Datei (für Tests)
    static QString licenseFileUrl();      // file://-Link auf die installierte Lizenzdatei

    // Phase 9 AG3: Sprachwahl (Einstellungen → Allgemein → Sektion „Sprache“).
    // Default = Systemsprache (Fallback Deutsch); explizite Wahl persistiert (QSettings).
    static void initLanguage(const QString &lang);   // Start: Translatoren installieren (nicht persistiert)
    static void applyLanguage(const QString &lang, bool persist); // Translatoren live tauschen (+persistieren)
    static QString language();                     // aktuelle UI-Sprache („de“/„en“)
    void onLanguageChanged();                       // UI live neu übersetzen (Menüleiste/Werkzeugleiste)
    void retranslateUi();                           // Menüleiste + Werkzeugleiste neu aufbauen (tr-Texte)

    // Phase 4: Manueller Stretch / Autostretch (testbar ohne modalen Dialog).
    void openStretchDialog();
    void applyManualStretch(const MtfStretch::Parameters &p, int channelMask); // Live-Vorschau ab Arbeitsbild
    void applyIterativeStretch(const MtfStretch::Parameters &p, int channelMask); // „Anwenden": kumulativ
    void recordAutostretchIfNeeded(); // Phase 11: Autostretch als History-Eintrag, sobald auf gestrecktem Bild angewendet wird
    void setAutoStretch(bool on, bool persist = true);
    bool autoStretch() const { return m_autoStretch; }
    void setLinkedAutoStretch(bool on); // „Linked": Autostretch verkettet (an) / ungerkettet (aus)
    bool linkedAutoStretch() const { return m_linkedAutoStretch; }
    bool histogram16Bit() const { return m_histogram16Bit; } // 2026-12-18: für Tests
    bool histogramCombFilter() const { return m_histogramCombWindow > 0; } // Phase 18 AG1: für Tests (0 = aus)
    int histogramCombWindow() const { return m_histogramCombWindow; } // Phase 18 AG1: 0/3/7
    void setHistogramXLabels(bool on); // Phase 12: X-Achse in Helligkeitsstufen beschriftet
    bool histogramXLabels() const { return m_histogramXLabels; } // Phase 12: für Tests
    void setPixelValuesVisible(bool on); // Phase 7: Pixelanzeige (Messen) an/aus
    bool pixelValuesVisible() const { return m_pixelValuesVisible; } // Phase 7: für Tests
    void setStarsVisible(bool on); // Phase 8 AG2: Sterne-Detection Toggle (UI only, keine Funktion bis Phase 10)
    bool starsVisible() const { return m_starsVisible; } // Phase 8 AG2: für Tests
    QStringList imageFilesInWorkingDir() const; // Phase 8 AG3: lesbare Bilder im Arbeitsverzeichnis (sortiert)
    QStringList dirNamesInWorkingDir() const;   // Unterverzeichnisse des Arbeitsverzeichnisses (sortiert) — Anzeige im Bilddateifenster
    void loadAdjacentImage(int direction);      // Phase 8 AG3: Bildwechsel < / > mit Wrap-Around
    void setHqMode(bool on, bool persist = true); // Phase 10 AG1: HQ Mode (Einstellungen → Allgemein)
    bool hqMode() const { return m_hqMode; }    // Phase 10: für Tests
    // Phase 15 AG3/AG4: Debayer-Einstellungen (Einstellungen → Allgemein → Sektion „Debayer")
    // + Toolbar-Toggle (Strg+B). Menü-Einstellungen persistiert via QSettings;
    // Toolbar-Toggle nicht-persistent (Startwert aus Menü-Einstellung).
    void setDebayerEnabled(bool on, bool persist = true);   // Menü-Checkbox Autodebayering an/aus
    bool debayerEnabled() const { return m_debayerEnabled; } // für Tests
    void setDebayerPattern(int index, bool persist = true);  // Dropdown Pattern (0=Auto, 1=RGGB, …)
    int debayerPattern() const { return m_debayerPattern; } // für Tests
    void setDebayerAlgorithm(int index, bool persist = true); // Dropdown Algorithmus (Index in Debayer::algorithms())
    int debayerAlgorithm() const { return m_debayerAlgorithm; } // für Tests
    void setDebayerActive(bool on);                          // Toolbar-Toggle: Datei neu laden mit neuer Debayer-Vorgabe
    bool debayerActive() const { return m_debayerActive; }   // für Tests
    void setDebayerAsk(bool on, bool persist = true);         // Checkbox: Rückfrage bei aktivem Debayer, ob Bild debayert werden soll
    bool debayerAsk() const { return m_debayerAsk; }         // für Tests
    void updateDebayerButtonState();                         // ausgrauen, wenn kein Debayering möglich oder Manipulation läuft
    BayerPattern effectiveDebayerPattern() const;            // Auto→Metadaten, manuell überschreibt
    bool loadFileUnchecked(const QString &path, bool fromMcp = false, bool setRoot = false); // Laden ohne Dirty-Rückfrage (intern für Debayer-Neuladen; fromMcp: kein QSettings-Schreibzugriff; setRoot: siehe openFile)
    // Phase 12 AG6 (Kernprinzip 9): Bilddatei-Fenster rechts (Einstellungen → Allgemein,
    // Toolbar-Toggle, Strg+F); Default aus, persistiert via QSettings filepanel/visible.
    void setFilePanelVisible(bool on, bool persist = true);
    bool filePanelVisible() const { return m_filePanelVisible; } // für Tests
    void setFilePanelWidth(int px, bool persist = true); // Phase 12 AG6: Breite des Panels (in X änderbar via Splitter)
    int filePanelWidth() const { return m_filePanelWidth; } // für Tests
    void refreshFilePanel(); // Liste + Markierung nach Bildwechsel aktualisieren
    // Phase 12 (Kernprinzip 10): Markieren/Löschen/Verschieben im Bilddatei-Fenster
    void toggleCurrentFileSelected(); // Strg+M: Markierung des Dateinamens unter dem Listen-Marker toggeln (Korrektur 2026-12-29)
    void deleteSelectedFiles(); // Entf / Lösch-Button: markierte Dateien nach Rückfrage löschen (AG4)
    void moveSelectedFiles();   // Strg+V / Verschiebe-Button: markierte Dateien in Zielordner verschieben (AG5)
    // Ergänzung 2026-12-29: Auswahl-Button im Bilddatei-Fenster.
    // Phase 17 AG9: Der Button wählt jetzt das ROOT-Verzeichnis (User-only);
    // das Arbeitsverzeichnis wechselt per Doppelklick/Enter im Panel (dirSelected)
    // oder per MCP-Tool skyview_set_working_dir — beides nur innerhalb des Root.
    void setWorkingDirectory(const QString &dir); // Arbeitsverzeichnis wechseln (testbar): Markierungen demarkieren, Liste neu; DirGuard-Regel (User)
    // Ergänzung 2026-12-29 (Kontextmenü): Einzeldatei unter dem Cursor löschen/verschieben
    void deleteSingleFile(const QString &fileName);   // mit Rückfrage
    void moveSingleFile(const QString &fileName);       // mit Zielordner-Dialog
    const ImageDocument *document() const { return m_current.get(); } // für Tests
    // Phase 11 AG2 (für Tests): Anzahl der History-Einträge des Originalbilds.
    int historyCount() const { return m_original ? m_original->history().size() : 0; }
    // Phase 11 (für Tests): History-Eintrag an Position i (leer, wenn kein Bild geladen).
    Manipulation historyEntryAt(int i) const
    {
        static const Manipulation kEmpty{};
        return (m_original && i >= 0 && i < m_original->history().size()) ? m_original->history().at(i)
                                                                          : kEmpty;
    }
    void openHistoryDialog(); // Phase 11 AG5: Funktionen → Historie (erster Eintrag)
    void openMetadataDialog(); // Phase 18 AG3: Information → Metadaten (Strg+M, nicht-modal)

    // Phase 16 AG2: MCP-Server (stdio) — Start über persistierte Checkbox
    // Einstellungen → MCP → Sektion „MCP Server“ (Default aus) oder CLI --mcp.
    // Der MCP-Server ändert nie persistierte Einstellungen (Kernprinzip 13).
    void startMcpServer();                          // idempotent
    void stopMcpServer();
    // 2027-01-01 (Verzeichnisregeln, User-Entscheid 2027-01-01): leeres
    // Standard-Verzeichnis + aktiver MCP-Server → User-Prompt + Dialog zum
    // Setzen des Standard-Verzeichnisses (Aufruf aus main.cpp nach MCP-Start).
    void promptStandardDirAtStartup(bool mcpActive);
    void updateWindowTitle();                      // Titel: skyview — <n> : <datei>
    bool mcpServerRunning() const;                  // für Tests
    McpServer *mcpServer() const { return m_mcpServer; } // für Tests (AG9)
    void setMcpServerEnabled(bool on, bool persist = true); // Menü-Checkbox (persistiert)
    bool mcpServerEnabled() const { return m_mcpServerEnabled; } // für Tests
    // Phase 16 AG3: MCP-Handler-Schnittstelle — ausschließlich nicht-persistierend.
    void setClippingVisibleMcp(bool on) { setClippingVisible(on, /*persist=*/false); }
    bool clippingVisibleMcp() const { return m_clippingVisible; } // für Toggle/Rückgabe
    void setViewChannelMcp(const QString &channel); // "rgb"|"r"|"g"|"b"
    QString viewChannelMcp() const;                 // für Rückgabe/Tests
    // Phase 16 AG4: Lesezugriff auf die Bilddokumente für skyview_get_image.
    const OriginalDocument *originalDocumentMcp() const { return m_original.get(); }
    const ImageDocument *processDocumentMcp() const { return m_Process.get(); }
    // Phase 17 AG1: MTF (Histogrammtransformation) über MCP — nicht-persistierend.
    // applyMtfMcp: false bei keinem Bild, Dirty-Flag (User-Entscheid 2026-12-30 (3.):
    // Dirty → Fehler, keine GUI-Rückfrage), laufender MTF-Sitzung oder ungültigen
    // Parametern; sonst Manipulation auf m_current + History-Eintrag + Dirty-Flag (wie OK).
    bool applyMtfMcp(double s, double m, double h, const QString &channel = QStringLiteral("rgb"));
    MtfStretch::Parameters mtfParametersMcp(bool *applied) const; // letzter MtfStretch-History-Eintrag, sonst Identität
    int mtfChannelMaskMcp() const;
    // Phase 17 AG1 (User-Entscheid 2026-12-30 (4.)): MTF-Session wie GUI-Dialog —
    // „Anwenden" kumulativ auf m_Process (m_mtfBase), erst OK überträgt per Replay
    // nach m_current (Dirty-Flag); Abbrechen verwirft die Sitzung.
    bool mtfSessionActiveMcp() const { return m_mtfSessionActive; }
    bool applyMtfSessionMcp(double s, double m, double h, const QString &channel = QStringLiteral("rgb")); // „Anwenden"
    bool mtfSessionOkMcp();     // „OK": Replay nach m_current, Dirty-Flag
    bool mtfSessionCancelMcp(); // „Abbrechen": History zurücksetzen, Sitzung verwerfen
    // Phase 17 AG2: Markierung der Bilddateiliste über MCP (nur Sitzung, nicht persistiert).
    QStringList filePanelSelectedMcp() const;
    void setFilePanelSelectionMcp(const QStringList &files, bool on);

protected:
    void closeEvent(QCloseEvent *event) override;
    // 2026-12-29: Lade-Busy-Cursor — beendet nach den Paint-Events von Bild und
    // (falls sichtbar) Histogramm, siehe startLoadBusyCursor()/eventFilter.
    bool eventFilter(QObject *obj, QEvent *ev) override;

private:
    void startLoadBusyCursor();   // Busy-Cursor ab Start (nach Debayer-Rückfrage) bis erste Anzeige
    void stopLoadBusyCursor();    // Busy-Cursor sofort beenden (Fehlerpfade, Destruktor)
    void checkLoadBusyFinished(); // beendet den Busy-Cursor, sobald Bild + ggf. Histogramm gezeichnet
    void setupMenuBar();
    void setupToolBar();
    void setupToolbarVisibilitySection(QMenu *generalMenu); // Phase 9 AG4
    void setupViewShortcuts(); // Phase 6 AG1: Kurzbefehle regelkonform Strg+1–4/Strg+P/Strg+A
    void setupHistogramBar();   // Phase 6 AG2: Histogramm-Leiste im Hauptfenster
    void applyInitialGeometry();
    void refreshView();
    void scheduleHistogramUpdate(); // Phase 6 AG2: Debounce 300 ms (Querschnitt)
    void updateHistogramBar();      // Phase 6 AG2: Histogramm des angezeigten Bildes
    void setHistogramBarVisible(bool on, bool persist = true);
    void setHistogramLogScale(bool on);
    void setHistogramHeight(int px);
    void setHistogram16Bit(bool on); // 2026-12-18: 65536 Bins statt 256 Bins
    void setHistogramCombFilter(int window); // Phase 18 AG1: Kammfilter-Fenster (0/3/7, Medianfilter Anzeige)
    QImage autostretchedImage() const; // Autostretch auf m_original (linked/unlinked)
    void updateHqBadge();               // Phase 10 AG5: HQ-Status der geladenen Datei (Werkzeugleiste)
    void updateImageFormatLabel();      // Phase 10 AG5: Bildformat-Anzeige (Auflösung + Bildpunkt-Format)
    void updateColorModelLabel();       // Phase 18 AG4: Farbmodell in der Anzeige-Kurzinfo
    void setClippingVisible(bool on, bool persist = true);       // Phase 6 AG5
    void setClippingBlackPct(double pct);    // Phase 6 AG5: Schwarzpunkt-Schwelle in %
    void setClippingWhitePct(double pct);    // Phase 6 AG5: Weißpunkt-Schwelle in %
    void applyClippingToView();             // Phase 6 AG5: an ImageView durchreichen
    void onPixelHovered(const QPoint &imagePos, double r, double g, double b); // Phase 7: Pixelanzeige
    void setupZoomLabel();        // Phase 6 AG4: Zoom-Prozentanzeige (Overlay-Label)
    void showZoomPercent();      // Phase 6 AG4: Label zentral 1 s anzeigen

    ImageView *m_view = nullptr;
    std::unique_ptr<ImageDocument> m_current;   // aktuelles Bild; bestätigte Manipulationen (OK/Anwenden) landen hier (Phase 11, Kernprinzip 7)
    QString m_colorModel;                       // Phase 18 AG4: Farbmodell der Quelldatei (vor Debayer/Autostretch)
    QString m_workingDir;                        // Arbeitsverzeichnis (AG4)
    QString m_rootDir;                           // Phase 17 AG9: Root-Arbeitsverzeichnis (nur User setzbar, DirGuard::checkSetRoot)
    std::unique_ptr<OriginalDocument> m_original; // Phase 10 AG6 / Phase 11 AG1: unverändertes Ladeergebnis + Manipulationshistorie (nullptr = kein Bild)
    std::unique_ptr<ImageDocument> m_Process;   // Phase 11 AG4: Bild während einer Manipulation (Vorschau), wird währenddessen im Bild-Fenster angezeigt
    QImage m_mtfBase;                           // Phase 11 AG4: unveränderte Basis der laufenden MTF-Sitzung (Vorschau rechnet ab dieser Basis)
    int m_historyAtDialogOpen = 0;             // Phase 11 AG2: History-Stand beim Öffnen des MTF-Fensters (Rollback bei Abbrechen)
    bool m_autostretchRecorded = false;        // Phase 11: Autostretch dieser MTF-Sitzung bereits als History-Eintrag aufgenommen
    bool m_paramsDirty = false;                // Phase 12 AG2: Schieberegler seit letztem „Anwenden" verändert (OK-Rückfrage)
    bool m_hqMode = false;                       // Phase 10: HQ Mode (Einstellungen → Allgemein, persistiert)
    QCheckBox *m_hqModeCheck = nullptr;          // Phase 10: Checkbox Einstellungen → Allgemein → HQ Mode
    bool m_iterativeApplied = false;             // Phase 4: mindestens eine „Anwenden"-Runde
    bool m_mtfSessionActive = false;            // Phase 17 AG1: MCP-MTF-Session (m_Process) aktiv
    bool m_autoStretch = false;                  // Phase 4: Autostretch aktiv
    QCheckBox *m_autoStretchCheck = nullptr;      // Phase 6 AG1: Checkbox Einstellungen → Autostretch (Sync mit Strg+A)
    bool m_linkedAutoStretch = false;             // Einstellungen „Linked": Default aus = ungerkettet
    StretchDialog *m_stretchDialog = nullptr;     // Phase 5: MTF-Fenster (Histogramm-Preview)
    QPointer<MetadataDialog> m_metadataDialog;    // Phase 18 AG3: Metadaten-Dialog (nicht-modal, QPointer gegen Dangling)

    // Phase 6 AG2: Histogramm-Leiste zwischen Bildanzeige und Werkzeugleiste
    // (Einstellungen → Overlay → Sektion „Histogramm")
    QScrollArea *m_scrollArea = nullptr;
    HistogramWidget *m_histogramBar = nullptr;
    QCheckBox *m_histogramVisibleCheck = nullptr;  // Einstellungen → Overlay → Histogramm
    QCheckBox *m_histogramLogCheck = nullptr;
    QCheckBox *m_histogram16BitCheck = nullptr;    // 2026-12-18: „16Bit" (65536 Bins)
    QComboBox *m_histogramCombCombo = nullptr;    // Phase 18 AG1: „Kammfilter"-Dropdown (kein/Median 3/Median 7)
    QCheckBox *m_histogramXLabelsCheck = nullptr; // Phase 12: „Helligkeitsstufen (X-Achse)“, Default aus, persistiert
    QSpinBox *m_histogramHeightSpin = nullptr;     // Einstellungen → Overlay → Histogramm (Höhe)
    QTimer *m_histogramTimer = nullptr;            // Debounce 300 ms
    bool m_histogramVisible = false;               // Default aus (persistiert QSettings)
    bool m_histogramLog = false;                   // Default linear (persistiert QSettings)
    bool m_histogram16Bit = false;                 // Default 256 Bins (persistiert QSettings, 2026-12-18)
    int m_histogramCombWindow = 0;                 // Phase 18 AG1: 0 = aus, 3 / 7 = Median (persistiert QSettings)
    bool m_histogramXLabels = false;              // Phase 12: X-Achsen-Beschriftung Helligkeitsstufen, Default AUS (persistiert)
    int m_histogramHeight = 120;                   // Default 120 px, Bereich 40–480 (persistiert QSettings)

    // 2026-12-29: Lade-Busy-Cursor (ereignisgetrieben bis nach den Draw-Events)
    bool m_loadBusy = false;        // Override-Cursor aktiv
    bool m_loadImageDrawn = false;  // Bild (inkl. Clipping) wurde gezeichnet
    bool m_loadHistDrawn = false;   // Histogramm-Leiste wurde gezeichnet (nur relevant, wenn sichtbar)
    bool m_loadHistArmed = false;    // Histogramm-Paint erst nach scheduleHistogramUpdate() werten

    // Phase 6 AG4: Zoom-Prozentanzeige
    QLabel *m_zoomLabel = nullptr;          // Overlay-Label im Viewport, zentral
    QTimer *m_zoomDebounceTimer = nullptr; // Debounce 300 ms (Querschnitt)
    QTimer *m_zoomLabelTimer = nullptr;      // Label 1 s sichtbar

    // Phase 6 AG5: Clipping-Overlay (Einstellungen → Overlay → Sektion „Clipping")
    QCheckBox *m_clippingVisibleCheck = nullptr;
    QDoubleSpinBox *m_clipBlackSpin = nullptr; // Schwarzpunkt in %
    QDoubleSpinBox *m_clipWhiteSpin = nullptr; // Weißpunkt in %
    bool m_clippingVisible = false;             // Default aus (persistiert QSettings)
    double m_clipBlackPct = 0.05;              // Default < 0,05 % von 65535 (persistiert)
    double m_clipWhitePct = 99.0;               // Default > 99 % von 65535 (persistiert)

    // Phase 7: Pixelanzeige (Messen) — Einstellungen → Overlay → Sektion „Messen"
    QCheckBox *m_pixelValuesCheck = nullptr; // „Pixel“ an/aus, persistiert QSettings
    QLabel *m_pixelLabel = nullptr;          // Anzeige rechts in der Werkzeugleiste
    QAction *m_pixelAction = nullptr;        // Toolbar-Action des Labels (Sichtbarkeit)
    bool m_pixelValuesVisible = true;        // Default an (persistiert QSettings, User-Entscheid 2026-12-18)

    // Phase 8 AG1: Werkzeugleisten-Grundgerüst (Layout, Funktion in AG2–AG4)
    QToolBar *m_toolBar = nullptr;
    QPushButton *m_autoStretchBtn = nullptr; // Toggle „A“ (Autostretch, AG2)
    QPushButton *m_histogramBtn = nullptr;   // Toggle „H“ (Histogramm, AG2)
    QPushButton *m_clippingBtn = nullptr;    // Toggle roter Punkt (Clipping, AG2)
    QPushButton *m_starsBtn = nullptr;       // Toggle Stern (Sterne-Detection, AG2)
    QPushButton *m_prevBtn = nullptr;        // Bildwechsel „<“ (AG3)
    QPushButton *m_nextBtn = nullptr;        // Bildwechsel „>“ (AG3)
    QPushButton *m_toolsMenuBtn = nullptr;   // Werkzeugmenü (AG4, Platzhalter)
    QLabel *m_hqBadge = nullptr;             // Phase 10 AG5: HQ-Status-Badge (geladene Datei)
    QLabel *m_resolutionLabel = nullptr;     // Phase 18 AG4: Auflösung des Bildes (grid1 Sp2/Zl1)
    QLabel *m_pixelFormatLabel = nullptr;    // Phase 18 AG4: Bildpunktformat (grid1 Sp2/Zl2)
    QLabel *m_colorModelLabel = nullptr;     // Phase 18 AG4: Farbmodell (grid1 Sp1/Zl2)

    bool m_starsVisible = false;             // Phase 8 AG2: Sterne-Detection Toggle (nicht persistiert)

    // Phase 9 AG2: Menü-Actions der fensterweiten Shortcuts (sichtbarer Menü-Hinweis)
    QMenu *m_viewMenu = nullptr;        // Menü „Anzeige“ (Farbkanal, Einpassen)
    QAction *m_channelRgbAction = nullptr;  // Strg+1
    QAction *m_channelRAction = nullptr;    // Strg+2
    QAction *m_channelGAction = nullptr;    // Strg+3
    QAction *m_channelBAction = nullptr;    // Strg+4
    QAction *m_fitModeAction = nullptr;     // Strg+L (Letterbox/Pillarbox umschalten)
    // An/Aus-Toggles (Strg+A/H/C/Shift+S/P) hängen an den Einstellungs-Zeilen in
    // Einstellungen → Stretch/Overlay (User-Entscheid 2026-12-19, keine Redundanz
    // unter „Funktionen“); Sterne-Sektion: Checkbox + Shortcut Strg+Shift+S.
    QCheckBox *m_starsVisibleCheck = nullptr; // Einstellungen → Overlay → Sektion „Sternanalyse“

    // Phase 9 AG3: Einstellungen → Allgemein → Sektion „Sprache“
    QComboBox *m_langCombo = nullptr; // Phase 12 AG5: Sprachauswahl als Dropdown (de/en)

    // Phase 12 AG6: Bilddatei-Fenster rechts (Kernprinzip 9), in X änderbar (QSplitter)
    FilePanelWidget *m_filePanel = nullptr;   // Panel rechts im Zentral-Widget
    QSplitter *m_splitter = nullptr;           // teilt linke Spalte / Panel (X-Größe änderbar)
    QPushButton *m_filePanelBtn = nullptr;    // Toolbar-Toggle 📁 (nur Sitzung, nicht persistiert; Anzeige des Buttons persistiert über Sektion „Werkzeugleiste“)
    // Phase 15 AG4: Toolbar-Toggle Debayer (Strg+B, nicht persistiert)
    QPushButton *m_debayerBtn = nullptr;
    QPointer<QPushButton> m_debayerBtnPtr; // null nach Zerstörung (z. B. ~MainWindow)
    QCheckBox *m_debayerCheck = nullptr;       // Phase 15 AG3: Checkbox Autodebayering (persistiert)
    QComboBox *m_debayerPatternCombo = nullptr; // Phase 15 AG3: Dropdown Pattern (persistiert)
    QComboBox *m_debayerAlgorithmCombo = nullptr; // Phase 15 AG3: Dropdown Algorithmus (persistiert)
    bool m_debayerEnabled = false;             // Phase 15 AG3: Default aus (persistiert debayer/enabled)
    int m_debayerPattern = 0;                  // Phase 15 AG3: 0=Auto, 1=RGGB, 2=BGGR, 3=GBRG, 4=GRBG (persistiert debayer/pattern)
    int m_debayerAlgorithm = 0;                // Phase 15 AG3: Index in Debayer::algorithms(), Default RCD (persistiert debayer/algorithm)
    bool m_debayerActive = false;              // Phase 15 AG4: Toolbar-Toggle-State (nicht persistiert; Start = Menü-Einstellung)
    bool m_debayerAsk = false;                 // Phase 15: persistierte Checkbox „Rückfrage bei aktivem Debayer" (debayer/ask, Default aus)
    QCheckBox *m_debayerAskCheck = nullptr;    // Phase 15 AG3: Checkbox in Sektion „Debayer"
    QCheckBox *m_filePanelCheck = nullptr;   // Einstellungen → Allgemein → Sektion „Bilddateien“: an/aus (persistiert filepanel/visible)
    QSpinBox *m_filePanelWidthSpin = nullptr; // Einstellungen → Allgemein → Sektion „Bilddateien“: Breite (persistiert filepanel/width)
    bool m_filePanelVisible = false;           // Default aus (persistiert QSettings filepanel/visible)
    int m_filePanelWidth = 200;                // Vorgabe beim Öffnen, persistiert QSettings filepanel/width
    // Phase 17 AG9: Default für Root-/Arbeitsverzeichnis beim Start — Feld in
    // Einstellungen → Allgemein → Sektion „Bilddateien“ (persistiert dirguard/defaultDir):
    // leer = keine Auswahl, "." = Verzeichnis der letzten Session (dirguard/lastRoot),
    // sonst direkter Pfad.
    QLineEdit *m_dirDefaultEdit = nullptr;
    void applyDirDefaultAtStartup();           // Default-Feld beim Start anwenden (User-Vorgabe)

    // Phase 9 AG4: Einstellungen → Allgemein → Sektion „Werkzeugleiste“ —
    // Sichtbarkeit einzelner Toolbar-Buttons (persistiert QSettings, Default sichtbar)
    void applyToolbarVisibility(const QString &key, bool on);
    QHash<QString, QCheckBox *> m_toolVisChecks;    // QSettings-Key -> Checkbox
    QHash<QString, QList<QAction *>> m_toolVisActions; // QSettings-Key -> Toolbar-Actions
    // Phase 16 AG2: MCP-Server (src/mcp/)
    McpServer *m_mcpServer = nullptr;
    QCheckBox *m_mcpServerCheck = nullptr; // Einstellungen → MCP → MCP Server
    bool m_mcpServerEnabled = false;         // Default aus, persistiert mcp/serverEnabled
    static QTranslator *s_appTranslator;  // skyview_<lang>.qm (App-Texte)
    static QTranslator *s_qtTranslator;   // qtbase_<lang>.qm (Qt-Standard-Buttons)
    static QString s_language;            // „de“/„en“
};
