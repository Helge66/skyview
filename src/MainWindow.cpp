#include "MainWindow.h"

#include <QAction>
#include <QCloseEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QWidgetAction>
#include <QMessageBox>
#include <QScrollArea>
#include <QScreen>
#include <functional>
#include <QSettings>
#include <QTimer>
#include <QToolBar>

#include "ErrorDialog.h"
#include "Histogram.h"
#include "HistogramWidget.h"
#include "IImageLoader.h"
#include "ImageDocument.h"
#include "ImageIO.h"
#include "ImageView.h"
#include "MtfStretch.h"
#include "SkyviewError.h"
#include "StretchDialog.h"

namespace {
constexpr double kDefaultSizeFactor = 0.8; // 80 % der Bildschirmbreite/-höhe (Querschnitt)
const char *kGeometryKey = "mainWindowGeometry";

// Busy-Cursor (Querschnitt): während automatischer Aktivitäten (Lesen,
// Schreiben, Prozessieren), in denen der Anwender das Programm nicht bedienen
// kann, zeigt der Mauszeiger „beschäftigt" an. RAII: stellt den Cursor beim
// Verlassen des Blocks (auch bei Exception) wieder her.
class BusyCursor
{
public:
    BusyCursor() { QGuiApplication::setOverrideCursor(Qt::WaitCursor); }
    ~BusyCursor() { QGuiApplication::restoreOverrideCursor(); }
};
} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_view(new ImageView)
{
    setWindowTitle(QStringLiteral("skyview"));

    // AG2 (Phase 3): Bildanzeige in QScrollArea — bei nicht passendem Bild
    // zentriert (Qt::AlignCenter) und Scrollbalken nur an den Überstands-Achsen.
    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setObjectName(QStringLiteral("imageScrollArea"));
    scrollArea->setWidgetResizable(false);
    scrollArea->setAlignment(Qt::AlignCenter);
    scrollArea->setBackgroundRole(QPalette::Dark);
    scrollArea->setWidget(m_view);
    setCentralWidget(scrollArea);
    m_scrollArea = scrollArea;

    // Phase 6 AG2: persistierte Overlay-Einstellungen laden (Defaults: aus / linear)
    {
        QSettings settings;
        m_histogramVisible = settings.value(QStringLiteral("overlay/histogramVisible"), false).toBool();
        m_histogramLog = settings.value(QStringLiteral("overlay/histogramLog10"), false).toBool();
    }

    setupMenuBar();
    setupToolBar();
    setupViewShortcuts();
    setupHistogramOverlay();
    applyInitialGeometry();
    updateHistogramOverlay();
}

MainWindow::~MainWindow() = default;

void MainWindow::setupMenuBar()
{
    QMenu *fileMenu = menuBar()->addMenu(tr("Datei"));
    QAction *openAction = fileMenu->addAction(tr("Öffnen…"));
    connect(openAction, &QAction::triggered, this, [this] {
        const QString path = QFileDialog::getOpenFileName(
            this, tr("Bilddatei öffnen"), m_workingDir, openFileFilter());
        if (!path.isEmpty())
            openFile(path);
    });
    fileMenu->addSeparator();
    QAction *saveAction = fileMenu->addAction(tr("Speichern"));
    connect(saveAction, &QAction::triggered, this, &MainWindow::save);
    QAction *saveAsAction = fileMenu->addAction(tr("Speichern unter…"));
    connect(saveAsAction, &QAction::triggered, this, &MainWindow::saveAs);
    fileMenu->addSeparator();
    QAction *quitAction = fileMenu->addAction(tr("Beenden"));
    connect(quitAction, &QAction::triggered, this, &QWidget::close);

    // Phase 4: Menü „Funktionen" mit Submenü „Transformation" verdrahten
    // (provisorisch; finale Menü-Verdrahtung in Phase 7).
    QMenu *functionsMenu = menuBar()->addMenu(tr("Funktionen"));
    QMenu *transformationMenu = functionsMenu->addMenu(tr("Transformation"));
    QAction *histoAction = transformationMenu->addAction(tr("Histogrammtransformation…"));
    connect(histoAction, &QAction::triggered, this, &MainWindow::openStretchDialog);

    // Menüleisten-Grundgerüst: Platzhalter-Einträge, Verdrahtung in Phasen 2–11.
    QMenu *infoMenu = menuBar()->addMenu(tr("Information"));
    // Phase 6 AG2: an/aus-Schalter für das Histogramm-Overlay (Menü Information → Histogramm)
    m_histogramToggleAction = infoMenu->addAction(tr("Histogramm"));
    m_histogramToggleAction->setCheckable(true);
    m_histogramToggleAction->setChecked(m_histogramVisible);
    connect(m_histogramToggleAction, &QAction::toggled, this, &MainWindow::setHistogramOverlayVisible);
    QAction *placeholder = infoMenu->addAction(tr("(Platzhalter)"));
    placeholder->setEnabled(false);

    // Einstellungen: eine Zeile „Autostretch <Checkbox an/aus> linked <Checkbox
    // gekettet>" (Spec Phase 8 — unbedingt in einer Zeile, aus Funktionen hierher
    // verschoben). Default: Autostretch aus, linked aus = ungerkettet.
    QMenu *settingsMenu = menuBar()->addMenu(tr("Einstellungen"));
    auto *autoStretchRow = new QWidget(settingsMenu);
    auto *rowLayout = new QHBoxLayout(autoStretchRow);
    rowLayout->setContentsMargins(6, 2, 6, 2);
    auto *autoLabel = new QLabel(tr("Autostretch"), autoStretchRow);
    auto *autoCheck = new QCheckBox(autoStretchRow);
    autoCheck->setChecked(m_autoStretch);
    m_autoStretchCheck = autoCheck;
    auto *linkedLabel = new QLabel(tr("linked"), autoStretchRow);
    auto *linkedCheck = new QCheckBox(autoStretchRow);
    linkedCheck->setChecked(m_linkedAutoStretch);
    rowLayout->addWidget(autoLabel);
    rowLayout->addWidget(autoCheck);
    rowLayout->addWidget(linkedLabel);
    rowLayout->addWidget(linkedCheck);
    rowLayout->addStretch(1);
    auto *autoStretchAction = new QWidgetAction(settingsMenu);
    autoStretchAction->setDefaultWidget(autoStretchRow);
    settingsMenu->addAction(autoStretchAction);
    connect(autoCheck, &QCheckBox::toggled, this, &MainWindow::setAutoStretch);
    connect(linkedCheck, &QCheckBox::toggled, this, &MainWindow::setLinkedAutoStretch);

    // Phase 6 AG2: Einstellungen → Overlay → Sektion „Histogramm" (globale
    // Default-Einstellungen der Overlays, persistiert via QSettings;
    // roadmap.md Querschnitt „Einstellungen → Overlay").
    QMenu *overlayMenu = settingsMenu->addMenu(tr("Overlay"));
    auto *histRow = new QWidget(overlayMenu);
    auto *histRowLayout = new QHBoxLayout(histRow);
    histRowLayout->setContentsMargins(6, 2, 6, 2);
    histRowLayout->addWidget(new QLabel(tr("Histogramm"), histRow));
    m_histogramVisibleCheck = new QCheckBox(tr("an/aus"), histRow);
    m_histogramVisibleCheck->setChecked(m_histogramVisible); // Default aus
    m_histogramLogCheck = new QCheckBox(tr("log10"), histRow);
    m_histogramLogCheck->setChecked(m_histogramLog); // Default linear
    histRowLayout->addWidget(m_histogramVisibleCheck);
    histRowLayout->addWidget(m_histogramLogCheck);
    histRowLayout->addStretch(1);
    auto *histAction = new QWidgetAction(overlayMenu);
    histAction->setDefaultWidget(histRow);
    overlayMenu->addAction(histAction);
    connect(m_histogramVisibleCheck, &QCheckBox::toggled, this, &MainWindow::setHistogramOverlayVisible);
    connect(m_histogramLogCheck, &QCheckBox::toggled, this, &MainWindow::setHistogramLogScale);

    // Hilfe (AG6): „Über skyview" mit Programminformation und Versionsnummer.
    QMenu *helpMenu = menuBar()->addMenu(tr("Hilfe"));
    QAction *aboutAction = helpMenu->addAction(tr("Über skyview"));
    connect(aboutAction, &QAction::triggered, this, &MainWindow::showAbout);
}

QString MainWindow::versionString()
{
#ifdef SKYVIEW_VERSION
    return QStringLiteral(SKYVIEW_VERSION);
#else
    return QStringLiteral("0.0.0");
#endif
}

QString MainWindow::aboutText()
{
    return tr("skyview — Bilddatei-Viewer für Astronomiebilder\n\nVersion %1")
        .arg(versionString());
}

void MainWindow::showAbout()
{
    QMessageBox::about(this, tr("Über skyview"), aboutText());
}

QString MainWindow::openFileFilter()
{
    // Alle unterstützten Formate; der zweite Eintrag erlaubt im Dialog die
    // Umschaltung auf alle Formate (*) (mission.md Kernprinzip 4).
    return tr("Bilddateien (%1)").arg(ImageIO::supportedPatterns())
           + QStringLiteral(";;") + tr("Alle Dateien (*)");
}

bool MainWindow::hasUnsavedChanges(const ImageDocument *document)
{
    // AG5: Rückfrage nur bei ungespeicherten Manipulationen (Dirty-Flag);
    // Autostretch zählt nie als Manipulation (mission.md Kernprinzip 2).
    return document && document->isDirty();
}

void MainWindow::setupViewShortcuts()
{
    // Phase 6 AG1: Shortcut-Migration auf regelkonforme Tasten gemäß globaler
    // Shortcut-Regel (roadmap.md Querschnitt: nur Strg/Alt/Shift + Buchstabe/Zahl
    // oder F1–F12). Dauerhafte Verdrahtung in Menü/Werkzeugleiste folgt in Phase 8.
    auto addShortcut = [this](const QKeySequence &key, const std::function<void()> &fn) {
        QAction *action = new QAction(this);
        action->setShortcut(key);
        connect(action, &QAction::triggered, this, fn);
        addAction(action); // fensterweit wirksam, ohne Menü-Eintrag
    };
    addShortcut(QKeySequence(Qt::CTRL | Qt::Key_1), [this] { m_view->setChannel(ImageView::Channel::RGB); });
    addShortcut(QKeySequence(Qt::CTRL | Qt::Key_2), [this] { m_view->setChannel(ImageView::Channel::R); });
    addShortcut(QKeySequence(Qt::CTRL | Qt::Key_3), [this] { m_view->setChannel(ImageView::Channel::G); });
    addShortcut(QKeySequence(Qt::CTRL | Qt::Key_4), [this] { m_view->setChannel(ImageView::Channel::B); });
    addShortcut(QKeySequence(Qt::CTRL | Qt::Key_P), [this] {
        m_view->setFitMode(m_view->fitMode() == ImageView::FitMode::Letterbox
                               ? ImageView::FitMode::Pillarbox
                               : ImageView::FitMode::Letterbox);
    });
    addShortcut(QKeySequence(Qt::CTRL | Qt::Key_A), [this] { setAutoStretch(!m_autoStretch); });
}

void MainWindow::setupToolBar()
{
    QToolBar *toolBar = new QToolBar(tr("Werkzeuge"), this);
    toolBar->setObjectName(QStringLiteral("toolsToolBar"));
    addToolBar(Qt::BottomToolBarArea, toolBar); // Werkzeugleiste unten (AG2)
    QAction *placeholder = toolBar->addAction(tr("(Platzhalter)"));
    placeholder->setEnabled(false);
}

void MainWindow::setupHistogramOverlay()
{
    // Phase 6 AG2: halbtransparentes Histogramm-Overlay mit geringer Höhe zwischen
    // Werkzeugleiste und unterem Rand des Hauptfensters (Kind der ScrollArea,
    // unten verankert — siehe resizeEvent). User-Entscheid: WA_TranslucentBackground.
    m_histogramOverlay = new HistogramWidget(m_scrollArea);
    m_histogramOverlay->setObjectName(QStringLiteral("histogramOverlay"));
    m_histogramOverlay->setOverlayMode(true);
    m_histogramOverlay->setLogScale(m_histogramLog);
    m_histogramOverlay->setFixedHeight(80);
    m_histogramOverlay->hide(); // Default an/aus = aus

    // Debounce 300 ms (Querschnitt): Neuberechnung erst nach Stillstand.
    m_histogramTimer = new QTimer(this);
    m_histogramTimer->setSingleShot(true);
    m_histogramTimer->setInterval(300);
    connect(m_histogramTimer, &QTimer::timeout, this, &MainWindow::updateHistogramOverlay);

    // Overlay folgt der Anzeige-Umschaltung (Strg+1–4) und dem Bildwechsel.
    connect(m_view, &ImageView::channelChanged, this, [this](ImageView::Channel) { scheduleHistogramUpdate(); });
    repositionHistogramOverlay();
}

void MainWindow::repositionHistogramOverlay()
{
    if (m_histogramOverlay && m_scrollArea)
        m_histogramOverlay->setGeometry(0, m_scrollArea->height() - m_histogramOverlay->height(),
                                         m_scrollArea->width(), m_histogramOverlay->height());
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    repositionHistogramOverlay(); // Phase 6 AG2: Overlay bleibt unten verankert
}

void MainWindow::scheduleHistogramUpdate()
{
    if (m_histogramTimer)
        m_histogramTimer->start(); // Debounce 300 ms (Querschnitt)
}

void MainWindow::updateHistogramOverlay()
{
    // Phase 6 AG2: Histogramm des aktuell angezeigten Bildes (gesamtes Bild,
    // unabhängig vom Zoom). Keine Kanalauswahl im Overlay: je nach angezeigtem
    // Bild (RGB/Mono) bzw. Anzeige-Kanal (Strg+1–4) die jeweilige Darstellung.
    if (!m_histogramOverlay)
        return;
    if (!m_document || !m_histogramVisible) {
        m_histogramOverlay->hide();
        return;
    }
    const QImage &img = m_document->image();
    const bool gray = img.format() == QImage::Format_Grayscale16
                      || img.format() == QImage::Format_Grayscale8;
    int mask = 0; // 0 = Mono (eine Linie)
    if (!gray) {
        switch (m_view->channel()) {
        case ImageView::Channel::RGB: mask = 0x7; break;
        case ImageView::Channel::R:   mask = 0x1; break;
        case ImageView::Channel::G:   mask = 0x2; break;
        case ImageView::Channel::B:   mask = 0x4; break;
        }
    }
    m_histogramOverlay->setChannelMask(mask);
    m_histogramOverlay->setLogScale(m_histogramLog); // Default linear; Umstellung nur via Menü
    m_histogramOverlay->setHistogram(Histogram::computeAll(img));
    m_histogramOverlay->show();
}

void MainWindow::setHistogramOverlayVisible(bool on)
{
    m_histogramVisible = on;
    QSettings settings;
    settings.setValue(QStringLiteral("overlay/histogramVisible"), on); // persistiert (Querschnitt)
    // Beide Schalter synchronisieren (signals blockiert gegen Rekursion).
    if (m_histogramToggleAction && m_histogramToggleAction->isChecked() != on) {
        const QSignalBlocker b(m_histogramToggleAction);
        m_histogramToggleAction->setChecked(on);
    }
    if (m_histogramVisibleCheck && m_histogramVisibleCheck->isChecked() != on) {
        const QSignalBlocker b(m_histogramVisibleCheck);
        m_histogramVisibleCheck->setChecked(on);
    }
    updateHistogramOverlay(); // Sichtbarkeitswechsel sofort, Inhalt ggf. per Debounce
}

void MainWindow::setHistogramLogScale(bool on)
{
    m_histogramLog = on;
    QSettings settings;
    settings.setValue(QStringLiteral("overlay/histogramLog10"), on); // persistiert (Querschnitt)
    if (m_histogramLogCheck && m_histogramLogCheck->isChecked() != on) {
        const QSignalBlocker b(m_histogramLogCheck);
        m_histogramLogCheck->setChecked(on);
    }
    if (m_histogramOverlay)
        m_histogramOverlay->setLogScale(on);
    scheduleHistogramUpdate();
}

void MainWindow::applyInitialGeometry()
{
    QSettings settings;
    if (settings.contains(QString::fromLatin1(kGeometryKey))) {
        // Beim Schließen gemerkte Größe wieder annehmen (Querschnitt).
        restoreGeometry(settings.value(QString::fromLatin1(kGeometryKey)).toByteArray());
        return;
    }
    if (QScreen *screen = QGuiApplication::primaryScreen()) {
        const QRect available = screen->availableGeometry();
        const int w = qRound(available.width() * kDefaultSizeFactor);
        const int h = qRound(available.height() * kDefaultSizeFactor);
        resize(w, h);
        move(available.x() + (available.width() - w) / 2,
             available.y() + (available.height() - h) / 2);
    }
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    QSettings settings;
    settings.setValue(QString::fromLatin1(kGeometryKey), saveGeometry());
    QMainWindow::closeEvent(event);
}

bool MainWindow::openFile(const QString &path)
{
    // AG5: Rückfrage bei ungespeicherten Manipulationen vor dem Laden eines neuen Bildes.
    if (hasUnsavedChanges(m_document.get())) {
        const auto answer = QMessageBox::question(
            this, tr("Ungespeicherte Änderungen"),
            tr("Das aktuelle Bild hat ungespeicherte Änderungen. Verwerfen und neue Datei laden?"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes)
            return false;
    }

    BusyCursor busy; // Lesen: Anwender kann das Programm nicht bedienen
    try {
        m_document = ImageIO::load(path);
    } catch (const SkyviewError &error) {
        ErrorDialog::show(this, error);
        return false;
    } catch (const std::exception &error) {
        ErrorDialog::show(this, SkyviewError(QStringLiteral("MainWindow::openFile"),
                                             QString::fromUtf8(error.what())));
        return false;
    }

    // Phase 4: unverändertes Bild merken (Autostretch-Abschaltung) und
    // Autostretch ggf. anwenden (keine Manipulation, kein Dirty-Flag).
    m_pristine = m_document->image();
    if (m_autoStretch) {
        // Autostretch sigma-/zielhelligkeits-basiert (konzept §6); verkettet
        // („Linked" an) oder ungerkettet (Default) je nach Einstellung.
        QImage stretched = m_pristine;
        if (m_linkedAutoStretch) {
            stretched = MtfStretch::applyToImage(m_pristine, MtfStretch::estimateAutoLinked(m_pristine),
                                                   MtfStretch::kChannelAll);
        } else {
            const MtfStretch::AutoParameters autoParams = MtfStretch::estimateAuto(m_pristine);
            const bool gray = m_pristine.format() == QImage::Format_Grayscale16
                              || m_pristine.format() == QImage::Format_Grayscale8;
            if (gray) {
                stretched = MtfStretch::applyToImage(m_pristine, autoParams.mono);
            } else {
                stretched = MtfStretch::applyToImage(m_pristine, autoParams.r, MtfStretch::kChannelR);
                stretched = MtfStretch::applyToImage(stretched, autoParams.g, MtfStretch::kChannelG);
                stretched = MtfStretch::applyToImage(stretched, autoParams.b, MtfStretch::kChannelB);
            }
        }
        m_document->setImage(stretched);
    }
    m_view->setDocument(m_document.get());
    setWindowTitle(QStringLiteral("skyview — %1").arg(QFileInfo(path).fileName()));
    // AG4: Arbeitsverzeichnis = Verzeichnis der geöffneten Datei.
    m_workingDir = QFileInfo(path).absolutePath();
    scheduleHistogramUpdate(); // Phase 6 AG2: Aktualisierung bei Bildwechsel
    return true;
}

void MainWindow::refreshView()
{
    // Zoom bleibt erhalten, solange sich die Bildgröße nicht ändert
    // (Roadmap Phase 4: während der MTF-Bearbeitung gewählter Zoom bleibt).
    if (m_document && m_view->document() && m_view->documentSize() == m_document->image().size())
        m_view->refreshContent(); // gleiche Bildgröße: nur neu zeichnen, Zoom bleibt
    else
        m_view->setDocument(m_document.get());
    scheduleHistogramUpdate(); // Phase 6 AG2: Aktualisierung bei Stretch-Vorschau
}

void MainWindow::applyManualStretch(const MtfStretch::Parameters &p, int channelMask)
{
    // Live-Vorschau: MTF auf das aktuelle Arbeitsbild der MTF-Sitzung anwenden
    // (mission.md Kernprinzip 1: temporär, erst OK setzt das Dirty-Flag).
    // channelMask: ausgewählte Farbbutton-Kanäle (konzept §5, verkettet).
    if (!m_document || m_stretchBase.isNull())
        return;
    BusyCursor busy; // Busy-Cursor auch während MTF-Berechnung im Funktionsfenster (Querschnitt)
    try {
        m_document->setImage(MtfStretch::applyToImage(m_stretchBase, p, channelMask));
    } catch (const SkyviewError &error) {
        ErrorDialog::show(this, error);
        // Histogramm trotzdem synchron halten (zeigt das aktuell angezeigte Bild)
        if (m_stretchDialog)
            m_stretchDialog->setPreviewImage(m_document->image());
        return;
    }
    refreshView();
    if (m_stretchDialog) // Phase 5: Histogramm des Preview-Bildes aktualisieren
        m_stretchDialog->setPreviewImage(m_document->image());
}

void MainWindow::applyIterativeStretch(const MtfStretch::Parameters &p, int channelMask)
{
    // „Anwenden" (Roadmap Phase 4): Streckung kumulativ auf das Arbeitsbild
    // anwenden — Basis für weitere iterative Runden und die Vorschau.
    if (!m_document || m_stretchBase.isNull())
        return;
    BusyCursor busy; // Busy-Cursor auch während MTF-Berechnung im Funktionsfenster (Querschnitt)
    try {
        m_stretchBase = MtfStretch::applyToImage(m_stretchBase, p, channelMask);
        m_iterativeApplied = true;
        m_document->setImage(m_stretchBase);
    } catch (const SkyviewError &error) {
        ErrorDialog::show(this, error);
        if (m_stretchDialog)
            m_stretchDialog->setPreviewImage(m_document->image());
        return;
    }
    refreshView();
    if (m_stretchDialog) // Phase 5: Histogramm des Preview-Bildes aktualisieren
        m_stretchDialog->setPreviewImage(m_document->image());
}

void MainWindow::openStretchDialog()
{
    if (!m_document)
        return;
    // Basis der MTF-Sitzung: aktuell angezeigtes Bild (bei Autostretch das
    // gestreckte, sonst das Original).
    m_stretchBase = m_document->image();
    m_iterativeApplied = false;
    // Nicht-modal (Roadmap Phase 4): Anzeigefenster bleibt bedienbar (Zoom,
    // Shortcutkeys), während das MTF-Fenster offen ist.
    // Startwerte voller Bereich ohne Clip (s=0, h=1, m=0,5) wie Siril;
    // Autostretch nutzt separat die perzentil-basierten Defaults.
    auto *dialog = new StretchDialog(StretchDialog::defaultParameters(), this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    m_stretchDialog = dialog;
    connect(dialog, &QDialog::destroyed, this, [this] { m_stretchDialog = nullptr; });
    // MTF-Fenster: 2,5-fache Breite der minimal durch die enthaltenen
    // Komponenten vorgegebenen Breite (Roadmap Phase 4).
    dialog->setMinimumWidth(qRound(dialog->minimumSizeHint().width() * 2.5));
    connect(dialog, &StretchDialog::parametersChanged, this,
            [this](double s, double m, double h, int mask) { applyManualStretch({s, m, h}, mask); });
    connect(dialog, &StretchDialog::applied, this, [this, dialog] {
        // kumulativ; Dialog resetet selbst
        applyIterativeStretch(dialog->parameters(), dialog->channelMask());
    });
    connect(dialog, &QDialog::accepted, this, [this] {
        // OK: alle iterativen Streckungen übernehmen -> Manipulation, Dirty-Flag.
        if (m_document) {
            m_document->setImage(m_stretchBase);
            m_document->setDirty(true);
            refreshView();
        }
    });
    connect(dialog, &QDialog::rejected, this, [this] {
        // Abbrechen: alle iterativen Streckungen nach Rückfrage verwerfen.
        if (!m_document)
            return;
        bool discard = true;
        if (m_iterativeApplied) {
            discard = QMessageBox::question(
                          this, tr("Streckung verwerfen"),
                          tr("verwerfen?"),
                          QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
                      == QMessageBox::Yes;
        }
        if (discard) {
            m_document->setImage(m_pristine);
            m_document->setDirty(false);
            refreshView();
        }
    });
    dialog->show();
    dialog->setPreviewImage(m_document->image()); // Phase 5: initiales Histogramm
}

void MainWindow::setAutoStretch(bool on)
{
    m_autoStretch = on;
    // Phase 6 AG1: Checkbox in Einstellungen → Autostretch synchronisieren
    // (signals blockiert, damit setChecked nicht erneut setAutoStretch feuert).
    if (m_autoStretchCheck && m_autoStretchCheck->isChecked() != on) {
        const QSignalBlocker blocker(m_autoStretchCheck);
        m_autoStretchCheck->setChecked(on);
    }
    if (!m_document)
        return;
    // Autostretch ist keine Manipulation (mission.md Kernprinzip 2):
    // kein Dirty-Flag, nie mitgespeichert, keine Rückfrage.
    BusyCursor busy; // Prozessieren: Anwender kann das Programm nicht bedienen (Querschnitt)
    if (on) {
        // Autostretch sigma-/zielhelligkeits-basiert (konzept §6); verkettet
        // („Linked" an) oder ungerkettet (Default) je nach Einstellung.
        QImage stretched = m_pristine;
        if (m_linkedAutoStretch) {
            stretched = MtfStretch::applyToImage(m_pristine, MtfStretch::estimateAutoLinked(m_pristine),
                                                   MtfStretch::kChannelAll);
        } else {
            const MtfStretch::AutoParameters autoParams = MtfStretch::estimateAuto(m_pristine);
            const bool gray = m_pristine.format() == QImage::Format_Grayscale16
                              || m_pristine.format() == QImage::Format_Grayscale8;
            if (gray) {
                stretched = MtfStretch::applyToImage(m_pristine, autoParams.mono);
            } else {
                stretched = MtfStretch::applyToImage(m_pristine, autoParams.r, MtfStretch::kChannelR);
                stretched = MtfStretch::applyToImage(stretched, autoParams.g, MtfStretch::kChannelG);
                stretched = MtfStretch::applyToImage(stretched, autoParams.b, MtfStretch::kChannelB);
            }
        }
        m_document->setImage(stretched);
    } else {
        m_document->setImage(m_pristine);
    }
    refreshView();
}

void MainWindow::setLinkedAutoStretch(bool on)
{
    // „Linked" wirkt nur auf den Autostretch (konzept §6); bei aktivem
    // Autostretch wird sofort neu gestreckt.
    m_linkedAutoStretch = on;
    if (m_autoStretch && m_document)
        setAutoStretch(true);
}

bool MainWindow::save()
{
    if (!m_document || m_document->sourcePath().isEmpty()) {
        // Noch keine Quelldatei — wie „Speichern unter“.
        return saveAs();
    }
    return saveTo(m_document->sourcePath());
}

bool MainWindow::saveAs()
{
    if (!m_document)
        return false;
    const QString path = QFileDialog::getSaveFileName(
        this, tr("Bilddatei speichern"), m_workingDir, ImageIO::loadFilter());
    if (path.isEmpty())
        return false;
    return saveTo(path);
}

bool MainWindow::saveTo(const QString &path)
{
    if (!m_document)
        return false;
    // AG3: Rückfrage beim Überschreiben vorhandener Dateien (mission.md Kernprinzip 3).
    if (QFileInfo::exists(path)) {
        const auto answer = QMessageBox::question(
            this, tr("Datei überschreiben"),
            tr("Die Datei existiert bereits. Überschreiben?"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes)
            return false;
    }
    BusyCursor busy; // Schreiben: Anwender kann das Programm nicht bedienen
    try {
        ImageIO::save(*m_document, path);
    } catch (const SkyviewError &error) {
        ErrorDialog::show(this, error);
        return false;
    }
    m_document->setDirty(false);
    return true;
}
