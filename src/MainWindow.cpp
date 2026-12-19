#include "MainWindow.h"

#include <QAction>
#include <QCloseEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QFont>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QSpinBox>
#include <QWidgetAction>
#include <QMessageBox>
#include <QScrollArea>
#include <QScreen>
#include <QVBoxLayout>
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

// Menü-Sektion: deaktivierte, fettgedruckte und ZENTRIERTE Kurzüberschrift
// (als QLabel in einem QWidgetAction — QAction selbst hat keine Textausrichtung).
// Querschnitt (User-Entscheid 2026-12-17): alle Sektionen im Menü
// „Einstellungen" sind sichtbar getrennt (Separator) und tragen eine
// kurze, zentrierte Überschrift.
QAction *menuHeading(QMenu *menu, const QString &text)
{
    auto *label = new QLabel(text, menu);
    label->setAlignment(Qt::AlignHCenter);
    QFont font = label->font();
    font.setBold(true);
    label->setFont(font);
    auto *heading = new QWidgetAction(menu);
    heading->setDefaultWidget(label);
    heading->setEnabled(false);
    menu->addAction(heading);
    return heading;
}
} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_view(new ImageView)
{
    setWindowTitle(QStringLiteral("skyview"));

    // AG2 (Phase 3): Bildanzeige in QScrollArea — bei nicht passendem Bild
    // zentriert (Qt::AlignCenter) und Scrollbalken nur an den Überstands-Achsen.
    // Phase 6 AG2: zentrales Layout [Bildanzeige | Histogramm-Leiste]; die
    // Werkzeugleiste liegt darunter (addToolBar, BottomToolBarArea).
    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setObjectName(QStringLiteral("imageScrollArea"));
    scrollArea->setWidgetResizable(false);
    scrollArea->setAlignment(Qt::AlignCenter);
    scrollArea->setBackgroundRole(QPalette::Dark);
    scrollArea->setFrameShape(QFrame::NoFrame); // flach: kein 3D-Rahmen, nahtloser Übergang zur Histogramm-Leiste
    scrollArea->setWidget(m_view);
    m_scrollArea = scrollArea;

    auto *central = new QWidget(this);
    auto *centralLayout = new QVBoxLayout(central);
    centralLayout->setContentsMargins(0, 0, 0, 0);
    centralLayout->setSpacing(0);
    centralLayout->addWidget(scrollArea, 1);
    setCentralWidget(central);

    // Phase 6 AG2: Histogramm-Leiste zwischen Bildanzeige und Werkzeugleiste.
    m_histogramBar = new HistogramWidget(central);
    m_histogramBar->setObjectName(QStringLiteral("histogramBar"));
    centralLayout->addWidget(m_histogramBar);

    // Phase 6 AG2: persistierte Einstellungen laden (Defaults: aus / linear / 120 px)
    {
        QSettings settings;
        m_histogramVisible = settings.value(QStringLiteral("overlay/histogramVisible"), false).toBool();
        m_histogramLog = settings.value(QStringLiteral("overlay/histogramLog10"), false).toBool();
        m_histogram16Bit = settings.value(QStringLiteral("overlay/histogram16Bit"), false).toBool(); // 2026-12-18
        m_histogramCombFilter = settings.value(QStringLiteral("overlay/histogramCombFilter"), false).toBool(); // 2026-12-18
        m_histogramHeight = qBound(40, settings.value(QStringLiteral("overlay/histogramHeight"), 120).toInt(), 480);
        m_autoStretch = settings.value(QStringLiteral("autostretch/enabled"), false).toBool();
        m_linkedAutoStretch = settings.value(QStringLiteral("autostretch/linked"), false).toBool();
        m_clippingVisible = settings.value(QStringLiteral("overlay/clippingVisible"), false).toBool();
        m_clipBlackPct = settings.value(QStringLiteral("overlay/clippingBlackPct"), 0.05).toDouble();
        m_clipWhitePct = settings.value(QStringLiteral("overlay/clippingWhitePct"), 99.0).toDouble();
        m_pixelValuesVisible = settings.value(QStringLiteral("overlay/pixelValuesVisible"), true).toBool(); // Phase 7, Default an (User-Entscheid 2026-12-18)
    }

    setupMenuBar();
    setupToolBar();
    setupViewShortcuts();
    setupHistogramBar();
    setupZoomLabel();
    applyClippingToView(); // Phase 6 AG5: gespeicherte Clipping-Einstellungen anwenden
    applyInitialGeometry();
    updateHistogramBar();
}

void MainWindow::setupZoomLabel()
{
    // Phase 6 AG4: Zoom-Prozentanzeige als Overlay-Label zentral im Anzeigefenster.
    // Kind des Viewports, damit es nicht mit dem Bild scrollt; Textfarbe =
    // plattformübliche Palette (Text) — kein eigenes Styling.
    m_zoomLabel = new QLabel(m_scrollArea->viewport());
    m_zoomLabel->setObjectName(QStringLiteral("zoomLabel"));
    m_zoomLabel->setAlignment(Qt::AlignCenter);
    m_zoomLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    QFont f = m_zoomLabel->font();
    f.setBold(true);
    f.setPointSize(qMax(10, f.pointSize() + 4));
    m_zoomLabel->setFont(f);
    m_zoomLabel->hide();

    // Debounce 300 ms nach Zoom (Querschnitt), dann Label für 1 s anzeigen.
    m_zoomDebounceTimer = new QTimer(this);
    m_zoomDebounceTimer->setSingleShot(true);
    m_zoomDebounceTimer->setInterval(300);
    connect(m_zoomDebounceTimer, &QTimer::timeout, this, &MainWindow::showZoomPercent);
    m_zoomLabelTimer = new QTimer(this);
    m_zoomLabelTimer->setSingleShot(true);
    m_zoomLabelTimer->setInterval(1000);
    connect(m_zoomLabelTimer, &QTimer::timeout, m_zoomLabel, &QWidget::hide);
    connect(m_view, &ImageView::zoomChanged, this, [this](qreal) { m_zoomDebounceTimer->start(); });
    // Phase 7: Pixelanzeige (Messen) — Farbwerte des Bildpunkts unter dem Cursor
    connect(m_view, &ImageView::pixelHovered, this, &MainWindow::onPixelHovered);
}

void MainWindow::showZoomPercent()
{
    if (!m_zoomLabel || !m_view)
        return;
    // Prozent auf Monitor-Pixel bezogen (Spec AG4, Ergänzung 2026-12-16):
    // 100 % = 1 Bildpixel auf 1 Monitorpixel (m_scale = 1,0).
    const int pct = qRound(m_view->scale() * 100.0);
    m_zoomLabel->setText(tr("%1 %").arg(pct));
    const QWidget *vp = m_scrollArea->viewport();
    const QSize sz = m_zoomLabel->sizeHint();
    m_zoomLabel->setGeometry((vp->width() - sz.width()) / 2, (vp->height() - sz.height()) / 2,
                              sz.width(), sz.height());
    m_zoomLabel->show();
    m_zoomLabel->raise();
    m_zoomLabelTimer->start(); // 1 Sekunde sichtbar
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
    QAction *placeholder = infoMenu->addAction(tr("(Platzhalter)"));
    placeholder->setEnabled(false);

    // Einstellungen: eine Zeile „Autostretch <Checkbox an/aus> linked <Checkbox
    // gekettet>" (Spec Phase 8 — unbedingt in einer Zeile, aus Funktionen hierher
    // verschoben). Default: Autostretch aus, linked aus = ungerkettet.
    QMenu *settingsMenu = menuBar()->addMenu(tr("Einstellungen"));
    // Menü „Stretch" mit darinliegender Sektion „Stretch" (User-Entscheid
    // 2026-12-17): auto + linked in einer Zeile; „Autostretch" heißt hier
    // „auto". Steuert nur den Autostretch.
    QMenu *stretchMenu = settingsMenu->addMenu(tr("Stretch"));
    menuHeading(stretchMenu, tr("Stretch")); // zentrierte Kurzüberschrift der Sektion
    auto *autoStretchRow = new QWidget(stretchMenu);
    auto *rowLayout = new QHBoxLayout(autoStretchRow);
    rowLayout->setContentsMargins(6, 2, 6, 2);
    auto *autoLabel = new QLabel(tr("auto"), autoStretchRow);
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
    auto *autoStretchAction = new QWidgetAction(stretchMenu);
    autoStretchAction->setDefaultWidget(autoStretchRow);
    stretchMenu->addAction(autoStretchAction);
    connect(autoCheck, &QCheckBox::toggled, this, [this](bool on) { setAutoStretch(on, /*persist=*/true); }); // Menü persistiert (Querschnitt)
    connect(linkedCheck, &QCheckBox::toggled, this, &MainWindow::setLinkedAutoStretch);
    settingsMenu->addSeparator(); // nächste Sektion (Overlay) sichtbar getrennt

    // Phase 6 AG2: Einstellungen → Overlay → Sektion „Histogramm" (globale
    // Default-Einstellungen der Overlays, persistiert via QSettings;
    // roadmap.md Querschnitt „Einstellungen → Overlay").
    QMenu *overlayMenu = settingsMenu->addMenu(tr("Overlay"));
    menuHeading(overlayMenu, tr("Histogramm")); // Sektions-Kurzüberschrift (weitere Sektionen per Separator getrennt)
    auto *histRow = new QWidget(overlayMenu);
    // User-Entscheid 2026-12-17: Einträge der Sektion untereinander (vertikal)
    auto *histRowLayout = new QVBoxLayout(histRow);
    histRowLayout->setContentsMargins(6, 2, 6, 2);
    m_histogramVisibleCheck = new QCheckBox(tr("an/aus"), histRow);
    m_histogramVisibleCheck->setChecked(m_histogramVisible); // Default aus
    m_histogramLogCheck = new QCheckBox(tr("Log10"), histRow); // linear/log10 (Korrektur 2026-12-17, zuvor „Skalierung“)
    m_histogramLogCheck->setChecked(m_histogramLog); // Default linear (log10 aus)
    m_histogram16BitCheck = new QCheckBox(tr("16Bit"), histRow); // 2026-12-18: 65536 Bins statt 256
    m_histogram16BitCheck->setChecked(m_histogram16Bit); // Default aus (256 Bins)
    m_histogramCombCheck = new QCheckBox(tr("Kammfilter"), histRow); // 2026-12-18: Medianfilter Anzeige
    m_histogramCombCheck->setChecked(m_histogramCombFilter); // Default aus
    histRowLayout->addWidget(m_histogramVisibleCheck);
    histRowLayout->addWidget(m_histogramLogCheck);
    histRowLayout->addWidget(m_histogram16BitCheck);
    histRowLayout->addWidget(m_histogramCombCheck);
    auto *heightRow = new QHBoxLayout();
    heightRow->setContentsMargins(0, 0, 0, 0);
    heightRow->addWidget(new QLabel(tr("Höhe"), histRow));
    m_histogramHeightSpin = new QSpinBox(histRow);
    m_histogramHeightSpin->setRange(40, 480); // Phase 6 AG2: Höhe 40–480 px
    m_histogramHeightSpin->setSuffix(QStringLiteral(" px"));
    m_histogramHeightSpin->setValue(m_histogramHeight); // Default 120 px
    heightRow->addWidget(m_histogramHeightSpin);
    heightRow->addStretch(1);
    histRowLayout->addLayout(heightRow);
    auto *histAction = new QWidgetAction(overlayMenu);
    histAction->setDefaultWidget(histRow);
    overlayMenu->addAction(histAction);
    connect(m_histogramVisibleCheck, &QCheckBox::toggled, this, [this](bool on) { setHistogramBarVisible(on, /*persist=*/true); }); // Menü persistiert
    connect(m_histogramLogCheck, &QCheckBox::toggled, this, &MainWindow::setHistogramLogScale);
    connect(m_histogram16BitCheck, &QCheckBox::toggled, this, &MainWindow::setHistogram16Bit); // 2026-12-18
    connect(m_histogramCombCheck, &QCheckBox::toggled, this, &MainWindow::setHistogramCombFilter); // 2026-12-18
    connect(m_histogramHeightSpin, &QSpinBox::valueChanged, this, &MainWindow::setHistogramHeight);

    // Phase 6 AG5: Sektion „Clipping" (sichtbar getrennt + zentrierte Kurzüberschrift)
    overlayMenu->addSeparator();
    menuHeading(overlayMenu, tr("Clipping"));
    auto *clipRow = new QWidget(overlayMenu);
    auto *clipLayout = new QVBoxLayout(clipRow); // Einträge untereinander
    clipLayout->setContentsMargins(6, 2, 6, 2);
    m_clippingVisibleCheck = new QCheckBox(tr("an/aus"), clipRow);
    m_clippingVisibleCheck->setChecked(m_clippingVisible); // Default aus
    clipLayout->addWidget(m_clippingVisibleCheck);
    auto addPctRow = [clipRow, clipLayout](const QString &label, double value, QDoubleSpinBox **spin) {
        auto *row = new QHBoxLayout();
        row->setContentsMargins(0, 0, 0, 0);
        row->addWidget(new QLabel(label, clipRow));
        *spin = new QDoubleSpinBox(clipRow);
        (*spin)->setRange(0.0, 100.0);
        (*spin)->setDecimals(2);
        (*spin)->setSingleStep(0.05);
        (*spin)->setSuffix(QStringLiteral(" %"));
        (*spin)->setValue(value);
        row->addWidget(*spin);
        row->addStretch(1);
        clipLayout->addLayout(row);
    };
    addPctRow(tr("Schwarzpunkt <"), m_clipBlackPct, &m_clipBlackSpin); // Default 0,05 %
    addPctRow(tr("Weißpunkt >"), m_clipWhitePct, &m_clipWhiteSpin);       // Default 99 %
    auto *clipAction = new QWidgetAction(overlayMenu);
    clipAction->setDefaultWidget(clipRow);
    overlayMenu->addAction(clipAction);
    connect(m_clippingVisibleCheck, &QCheckBox::toggled, this, [this](bool on) { setClippingVisible(on, /*persist=*/true); }); // Menü persistiert
    connect(m_clipBlackSpin, &QDoubleSpinBox::valueChanged, this, &MainWindow::setClippingBlackPct);
    connect(m_clipWhiteSpin, &QDoubleSpinBox::valueChanged, this, &MainWindow::setClippingWhitePct);

    // Phase 7: Sektion „Messen" (Pixelanzeige an/aus)
    overlayMenu->addSeparator();
    menuHeading(overlayMenu, tr("Messen"));
    auto *measureRow = new QWidget(overlayMenu);
    auto *measureLayout = new QVBoxLayout(measureRow);
    measureLayout->setContentsMargins(6, 2, 6, 2);
    m_pixelValuesCheck = new QCheckBox(tr("Pixel"), measureRow); // User-Entscheid 2026-12-18: Benennung „Pixel“
    m_pixelValuesCheck->setChecked(m_pixelValuesVisible); // Default an (User-Entscheid 2026-12-18)
    measureLayout->addWidget(m_pixelValuesCheck);
    auto *measureAction = new QWidgetAction(overlayMenu);
    measureAction->setDefaultWidget(measureRow);
    overlayMenu->addAction(measureAction);
    connect(m_pixelValuesCheck, &QCheckBox::toggled, this, &MainWindow::setPixelValuesVisible);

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
    // Einpassen Letterbox/Pillarbox: Strg+L (User-Entscheid 2026-12-18; zuvor
    // Strg+P, das jetzt die Pixelanzeige belegt — keine Doppelbelegung möglich).
    addShortcut(QKeySequence(Qt::CTRL | Qt::Key_L), [this] {
        m_view->setFitMode(m_view->fitMode() == ImageView::FitMode::Letterbox
                               ? ImageView::FitMode::Pillarbox
                               : ImageView::FitMode::Letterbox);
    });
    addShortcut(QKeySequence(Qt::CTRL | Qt::Key_A), [this] { setAutoStretch(!m_autoStretch); });
    // 2026-12-18: Histogramm-Leiste an/aus auf Strg+H (zuvor F2 geplant, User-Entscheid)
    addShortcut(QKeySequence(Qt::CTRL | Qt::Key_H), [this] { setHistogramBarVisible(!m_histogramVisible); });
    // Phase 8 AG2: Clipping an/aus auf Strg+C (User-Entscheid 2026-12-18)
    addShortcut(QKeySequence(Qt::CTRL | Qt::Key_C), [this] { setClippingVisible(!m_clippingVisible); });
    // Phase 8 AG2: Sterne-Detection an/aus auf Strg+Shift+S (User-Entscheid 2026-12-18;
    // zuvor Strg+S — Kollision mit Speichern, Speichern unter wechselt auf Strg+Alt+S)
    addShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S), [this] { setStarsVisible(!m_starsVisible); });
    // Phase 7: Pixelanzeige (Messen) an/aus auf Strg+P (User-Entscheid 2026-12-18;
    // zuvor Strg+M, da Strg+P zuvor Einpassen belegte — Entscheid 2026-12-18: Strg+P
    // geht an die Pixelanzeige, Einpassen wechselt auf Strg+L)
    addShortcut(QKeySequence(Qt::CTRL | Qt::Key_P), [this] { setPixelValuesVisible(!m_pixelValuesVisible); });
}

void MainWindow::setupToolBar()
{
    // Phase 8 AG1: Werkzeugleisten-Grundgerüst — Layout von links nach rechts:
    // Toggle-Gruppe (A/H/Clipping/Sterne) | stretch | < > | stretch | Werkzeugmenü | Pixelanzeige
    m_toolBar = new QToolBar(tr("Werkzeuge"), this);
    m_toolBar->setObjectName(QStringLiteral("toolsToolBar"));
    addToolBar(Qt::BottomToolBarArea, m_toolBar); // Werkzeugleiste unten

    // Toggle-Buttons links (checkable; Funktion/Verknüpfung in AG2)
    m_autoStretchBtn = new QPushButton(tr("A"), m_toolBar);
    m_autoStretchBtn->setObjectName(QStringLiteral("autoStretchBtn"));
    m_autoStretchBtn->setCheckable(true);
    m_autoStretchBtn->setToolTip(tr("Autostretch an/aus (Strg+A)"));
    m_toolBar->addWidget(m_autoStretchBtn);

    m_histogramBtn = new QPushButton(tr("H"), m_toolBar);
    m_histogramBtn->setObjectName(QStringLiteral("histogramBtn"));
    m_histogramBtn->setCheckable(true);
    m_histogramBtn->setToolTip(tr("Histogramm an/aus (Strg+H)"));
    m_toolBar->addWidget(m_histogramBtn);

    // Clipping: Icon roter Punkt
    m_clippingBtn = new QPushButton(m_toolBar);
    m_clippingBtn->setObjectName(QStringLiteral("clippingBtn"));
    m_clippingBtn->setCheckable(true);
    QPixmap redDot(12, 12);
    redDot.fill(Qt::transparent);
    {
        QPainter p(&redDot);
        p.setRenderHint(QPainter::Antialiasing);
        p.setBrush(Qt::red);
        p.setPen(Qt::NoPen);
        p.drawEllipse(1, 1, 10, 10);
    }
    m_clippingBtn->setIcon(QIcon(redDot));
    m_clippingBtn->setToolTip(tr("Clipping an/aus (Strg+C)"));
    m_toolBar->addWidget(m_clippingBtn);

    // Sterne-Detection: Icon Stern
    m_starsBtn = new QPushButton(QStringLiteral("★"), m_toolBar);
    m_starsBtn->setObjectName(QStringLiteral("starsBtn"));
    m_starsBtn->setCheckable(true);
    m_starsBtn->setToolTip(tr("Sterne-Detection an/aus (Strg+Shift+S)"));
    m_toolBar->addWidget(m_starsBtn);

    // Zentriert: Bildwechsel < > (Funktion in AG3)
    auto *leftStretch = new QWidget(m_toolBar);
    leftStretch->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_toolBar->addWidget(leftStretch);
    m_prevBtn = new QPushButton(QStringLiteral("<"), m_toolBar);
    m_prevBtn->setObjectName(QStringLiteral("prevBtn"));
    m_prevBtn->setToolTip(tr("Vorheriges Bild im Arbeitsverzeichnis"));
    m_toolBar->addWidget(m_prevBtn);
    m_nextBtn = new QPushButton(QStringLiteral(">"), m_toolBar);
    m_nextBtn->setObjectName(QStringLiteral("nextBtn"));
    m_nextBtn->setToolTip(tr("Nächstes Bild im Arbeitsverzeichnis"));
    m_toolBar->addWidget(m_nextBtn);
    auto *rightStretch = new QWidget(m_toolBar);
    rightStretch->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_toolBar->addWidget(rightStretch);

    // Werkzeugmenü (AG4: reiner Platzhalter ohne Popup, User-Entscheid 2026-12-19)
    m_toolsMenuBtn = new QPushButton(QStringLiteral("🖌"), m_toolBar);
    m_toolsMenuBtn->setObjectName(QStringLiteral("toolsMenuBtn"));
    m_toolsMenuBtn->setToolTip(tr("Werkzeugmenü"));
    m_toolBar->addWidget(m_toolsMenuBtn);

    // Phase 7: Pixelanzeige — Label rechts in der Werkzeugleiste
    m_pixelLabel = new QLabel(m_toolBar);
    m_pixelLabel->setObjectName(QStringLiteral("pixelLabel"));
    // User-Entscheid 2026-12-18: R/G/B übereinander (3 Zeilen), Schrift klein (8 pt)
    m_pixelLabel->setMinimumWidth(70);
    m_pixelLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    QFont pixelFont = m_pixelLabel->font();
    pixelFont.setPointSize(8);
    m_pixelLabel->setFont(pixelFont);
    m_pixelAction = m_toolBar->addWidget(m_pixelLabel);
    // Sichtbarkeit über die Action steuern — QToolBar zeigt Widgets beim
    // Anzeigen der Leiste sonst unabhängig von setVisible() erneut an.
    m_pixelAction->setVisible(m_pixelValuesVisible);
    m_pixelLabel->setVisible(m_pixelValuesVisible);

    // Phase 8 AG2: Toggle-Buttons mit Zustand verknüpfen. Button-Klick persistiert
    // NICHT (User-Entscheid 2026-12-19), Shortcut/Menu persistiert (Default true).
    connect(m_autoStretchBtn, &QPushButton::toggled, this, [this](bool on) { setAutoStretch(on, /*persist=*/false); });
    connect(m_histogramBtn, &QPushButton::toggled, this, [this](bool on) { setHistogramBarVisible(on, /*persist=*/false); });
    connect(m_clippingBtn, &QPushButton::toggled, this, [this](bool on) { setClippingVisible(on, /*persist=*/false); });
    connect(m_starsBtn, &QPushButton::toggled, this, [this](bool on) { setStarsVisible(on); });
    connect(m_prevBtn, &QPushButton::clicked, this, [this] { loadAdjacentImage(-1); });
    connect(m_nextBtn, &QPushButton::clicked, this, [this] { loadAdjacentImage(+1); });

    // Initialer Zustand: Default aus Overlay-Einstellungen (nicht persistiert in Toolbar)
    m_autoStretchBtn->setChecked(m_autoStretch);
    m_histogramBtn->setChecked(m_histogramVisible);
    m_clippingBtn->setChecked(m_clippingVisible);
    m_starsBtn->setChecked(false); // Sterne-Detection: immer aus beim Start
}

void MainWindow::setupHistogramBar()
{
    // Phase 6 AG2: Histogramm-Leiste zwischen Bildanzeige und Werkzeugleiste
    // (im zentralen Layout verankert). Kein Overlay im Bild: Overlay-Modus aus.
    // Hintergrund = Farbe der sichtbaren Letterbox-/Pillarbox-Balken des
    // Viewports (nicht die des Hauptfensters).
    m_histogramBar->setOverlayMode(false);
    QPalette barPal = m_histogramBar->palette();
    barPal.setColor(QPalette::Window,
                    m_scrollArea->viewport()->palette().color(m_scrollArea->viewport()->backgroundRole()));
    m_histogramBar->setPalette(barPal);
    m_histogramBar->setAutoFillBackground(true);
    m_histogramBar->setLogScale(m_histogramLog);
    m_histogramBar->setFixedHeight(m_histogramHeight); // Default 120 px, 40–480 px
    m_histogramBar->hide(); // Default an/aus = aus

    // Debounce 300 ms (Querschnitt): Neuberechnung erst nach Stillstand.
    m_histogramTimer = new QTimer(this);
    m_histogramTimer->setSingleShot(true);
    m_histogramTimer->setInterval(300);
    connect(m_histogramTimer, &QTimer::timeout, this, &MainWindow::updateHistogramBar);

    // Leiste folgt der Anzeige-Umschaltung (Strg+1–4) und dem Bildwechsel.
    connect(m_view, &ImageView::channelChanged, this, [this](ImageView::Channel) { scheduleHistogramUpdate(); });
}

void MainWindow::scheduleHistogramUpdate()
{
    if (m_histogramTimer)
        m_histogramTimer->start(); // Debounce 300 ms (Querschnitt)
}

void MainWindow::updateHistogramBar()
{
    // Phase 6 AG2: Histogramm des aktuell angezeigten Bildes (gesamtes Bild,
    // unabhängig vom Zoom). Keine Kanalauswahl: je nach angezeigtem Bild
    // (RGB/Mono) bzw. Anzeige-Kanal (Strg+1–4) die jeweilige Darstellung.
    if (!m_histogramBar)
        return;
    if (!m_document || !m_histogramVisible) {
        m_histogramBar->hide();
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
    m_histogramBar->setChannelMask(mask);
    m_histogramBar->setLogScale(m_histogramLog); // Default linear; Umstellung nur via Menü
    m_histogramBar->setCombFilter(m_histogramCombFilter); // 2026-12-18: Kammfilter nur Anzeige
    // 2026-12-18: 16-Bit-Histogramm (65536 Bins) wählbar, sonst 256 Bins
    if (m_histogram16Bit)
        m_histogramBar->setHistogram(Histogram::computeAll16(img));
    else
        m_histogramBar->setHistogram(Histogram::computeAll(img));
    m_histogramBar->show();
}

void MainWindow::setHistogramBarVisible(bool on, bool persist)
{
    m_histogramVisible = on;
    if (persist) { // Phase 8 AG2 (User-Entscheid 2026-12-19): nur Menü/Shortcut persistiert,
                   // Toolbar-Button nicht (persist=false)
        QSettings settings;
        settings.setValue(QStringLiteral("overlay/histogramVisible"), on);
        // Menü-Checkbox nur bei Menü/Shortcut-Änderung syncen — Toolbar-Button
        // ändert die Menü-Checkbox NICHT (User-Entscheid 2026-12-19).
        if (m_histogramVisibleCheck && m_histogramVisibleCheck->isChecked() != on) {
            const QSignalBlocker b(m_histogramVisibleCheck);
            m_histogramVisibleCheck->setChecked(on);
        }
    }
    // Phase 8 AG2: Toolbar-Toggle synchronisieren (nicht persistiert, Default aus QSettings)
    if (m_histogramBtn && m_histogramBtn->isChecked() != on) {
        const QSignalBlocker b(m_histogramBtn);
        m_histogramBtn->setChecked(on);
    }
    updateHistogramBar(); // Sichtbarkeitswechsel sofort, Inhalt ggf. per Debounce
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
    if (m_histogramBar)
        m_histogramBar->setLogScale(on);
    scheduleHistogramUpdate();
}

void MainWindow::setHistogram16Bit(bool on)
{
    // 2026-12-18: 16-Bit-Histogramm (65536 Bins) statt 256 Bins — gilt für die
    // Histogramm-Leiste und das MTF-Funktionsfenster.
    m_histogram16Bit = on;
    QSettings settings;
    settings.setValue(QStringLiteral("overlay/histogram16Bit"), on); // persistiert (Querschnitt)
    if (m_histogram16BitCheck && m_histogram16BitCheck->isChecked() != on) {
        const QSignalBlocker b(m_histogram16BitCheck);
        m_histogram16BitCheck->setChecked(on);
    }
    if (m_stretchDialog)
        m_stretchDialog->setHistogram16Bit(on);
    scheduleHistogramUpdate();
}

void MainWindow::setHistogramCombFilter(bool on)
{
    // 2026-12-18: Kammfilter (D-Medianfilter, Fenster kCombFilterWindow) nur für
    // die Anzeige — Histogramm-Leiste und MTF-Funktionsfenster.
    m_histogramCombFilter = on;
    QSettings settings;
    settings.setValue(QStringLiteral("overlay/histogramCombFilter"), on); // persistiert (Querschnitt)
    if (m_histogramCombCheck && m_histogramCombCheck->isChecked() != on) {
        const QSignalBlocker b(m_histogramCombCheck);
        m_histogramCombCheck->setChecked(on);
    }
    if (m_histogramBar)
        m_histogramBar->setCombFilter(on);
    if (m_stretchDialog)
        m_stretchDialog->setCombFilter(on);
}

void MainWindow::setHistogramHeight(int px)
{
    m_histogramHeight = qBound(40, px, 480); // Phase 6 AG2: Bereich 40–480 px
    QSettings settings;
    settings.setValue(QStringLiteral("overlay/histogramHeight"), m_histogramHeight); // persistiert (Querschnitt)
    if (m_histogramHeightSpin && m_histogramHeightSpin->value() != m_histogramHeight) {
        const QSignalBlocker b(m_histogramHeightSpin);
        m_histogramHeightSpin->setValue(m_histogramHeight);
    }
    if (m_histogramBar)
        m_histogramBar->setFixedHeight(m_histogramHeight);
}

void MainWindow::setClippingVisible(bool on, bool persist)
{
    m_clippingVisible = on;
    if (persist) { // Phase 8 AG2 (User-Entscheid 2026-12-19): nur Menü/Shortcut persistiert
        QSettings settings;
        settings.setValue(QStringLiteral("overlay/clippingVisible"), on);
        // Menü-Checkbox nur bei Menü/Shortcut-Änderung syncen — Toolbar-Button
        // ändert die Menü-Checkbox NICHT (User-Entscheid 2026-12-19).
        if (m_clippingVisibleCheck && m_clippingVisibleCheck->isChecked() != on) {
            const QSignalBlocker b(m_clippingVisibleCheck);
            m_clippingVisibleCheck->setChecked(on);
        }
    }
    // Phase 8 AG2: Toolbar-Toggle synchronisieren
    if (m_clippingBtn && m_clippingBtn->isChecked() != on) {
        const QSignalBlocker b(m_clippingBtn);
        m_clippingBtn->setChecked(on);
    }
    applyClippingToView();
}

void MainWindow::setClippingBlackPct(double pct)
{
    m_clipBlackPct = qBound(0.0, pct, 100.0);
    QSettings settings;
    settings.setValue(QStringLiteral("overlay/clippingBlackPct"), m_clipBlackPct); // persistiert (Querschnitt)
    if (m_clipBlackSpin && !qFuzzyCompare(m_clipBlackSpin->value(), m_clipBlackPct)) {
        const QSignalBlocker b(m_clipBlackSpin);
        m_clipBlackSpin->setValue(m_clipBlackPct);
    }
    applyClippingToView();
}

void MainWindow::setClippingWhitePct(double pct)
{
    m_clipWhitePct = qBound(0.0, pct, 100.0);
    QSettings settings;
    settings.setValue(QStringLiteral("overlay/clippingWhitePct"), m_clipWhitePct); // persistiert (Querschnitt)
    if (m_clipWhiteSpin && !qFuzzyCompare(m_clipWhiteSpin->value(), m_clipWhitePct)) {
        const QSignalBlocker b(m_clipWhiteSpin);
        m_clipWhiteSpin->setValue(m_clipWhitePct);
    }
    applyClippingToView();
}

void MainWindow::setPixelValuesVisible(bool on)
{
    // Phase 7: Pixelanzeige (Messen) an/aus — persistiert, Default an (User-Entscheid 2026-12-18).
    m_pixelValuesVisible = on;
    QSettings settings;
    settings.setValue(QStringLiteral("overlay/pixelValuesVisible"), on); // persistiert (Querschnitt)
    if (m_pixelValuesCheck && m_pixelValuesCheck->isChecked() != on) {
        const QSignalBlocker b(m_pixelValuesCheck);
        m_pixelValuesCheck->setChecked(on);
    }
    if (m_pixelLabel) {
        if (m_pixelAction)
            m_pixelAction->setVisible(on);
        m_pixelLabel->setVisible(on);
        if (!on)
            m_pixelLabel->clear(); // außerhalb/bei „aus“: keine Anzeige
    }
}

void MainWindow::onPixelHovered(const QPoint &imagePos, double r, double g, double b)
{
    // Phase 7: Farbwerte R,G,B relativ (0,000–1,000, 3 Nachkommastellen) rechts in
    // der Werkzeugleiste; außerhalb des Bildes (imagePos.x < 0) Label leer.
    if (!m_pixelLabel || !m_pixelValuesVisible)
        return;
    if (imagePos.x() < 0 || imagePos.y() < 0) {
        m_pixelLabel->clear();
        return;
    }
    // User-Entscheid 2026-12-18: Werte übereinander (eine Zeile pro Kanal)
    m_pixelLabel->setText(QStringLiteral("R %1\nG %2\nB %3")
                              .arg(QString::number(r, 'f', 3),
                                   QString::number(g, 'f', 3),
                                   QString::number(b, 'f', 3)));
}

void MainWindow::applyClippingToView()
{
    // Phase 6 AG5: Clipping ist reine Anzeige — kein Dirty-Flag.
    // Schwellen als Anteil der 16-Bit-Max (65535) an den View durchreichen.
    if (m_view)
        m_view->setClipping(m_clippingVisible, m_clipBlackPct / 100.0, m_clipWhitePct / 100.0);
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
    if (m_autoStretch)
        m_document->setImage(autostretchedImage());
    m_view->setPristineImage(m_pristine); // Clipping-Overlay wertet das Original aus (2026-12-17)
    m_view->setDocument(m_document.get());
    setWindowTitle(QStringLiteral("skyview — %1").arg(QFileInfo(path).fileName()));
    // AG4: Arbeitsverzeichnis = Verzeichnis der geöffneten Datei.
    m_workingDir = QFileInfo(path).absolutePath();
    scheduleHistogramUpdate(); // Phase 6 AG2: Aktualisierung bei Bildwechsel
    return true;
}

QStringList MainWindow::imageFilesInWorkingDir() const
{
    // Phase 8 AG3: alle von skyview lesbaren Bilder im Arbeitsverzeichnis, sortiert.
    QStringList filters;
    for (const QString &ext : ImageIO::supportedExtensions())
        filters << QStringLiteral("*.") + ext;
    QDir dir(m_workingDir);
    return dir.entryList(filters, QDir::Files, QDir::Name);
}

void MainWindow::loadAdjacentImage(int direction)
{
    // Phase 8 AG3: Bildwechsel < / > im Arbeitsverzeichnis mit Wrap-Around
    // (User-Entscheid 2026-12-19). Dirty-Flag-Rückfrage + Busy-Cursor in openFile.
    if (m_workingDir.isEmpty() || !m_document)
        return;
    const QStringList files = imageFilesInWorkingDir();
    if (files.isEmpty())
        return;
    const QString current = QFileInfo(m_document->sourcePath()).fileName();
    int index = files.indexOf(current);
    if (index < 0)
        index = 0;
    // Wrap-Around: am Ende wieder zum Anfang, am Anfang zum Ende
    index = (index + direction + files.size()) % files.size();
    openFile(QDir(m_workingDir).absoluteFilePath(files.at(index)));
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
    dialog->setHistogram16Bit(m_histogram16Bit); // 2026-12-18: 16-Bit-Histogramm übernehmen
    dialog->setCombFilter(m_histogramCombFilter); // 2026-12-18: Kammfilter übernehmen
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
            // Regression-Fix: bei aktivem Autostretch das gestreckte Bild
            // wiederherstellen, nicht das lineare Original (User-Entscheid
            // 2026-12-17: Autostretch bleibt nach Abbrechen des MTF-Fensters aktiv).
            m_document->setImage(m_autoStretch ? autostretchedImage() : m_pristine);
            m_document->setDirty(false);
            refreshView();
        }
    });
    dialog->show();
    dialog->setPreviewImage(m_document->image()); // Phase 5: initiales Histogramm
}

void MainWindow::setStarsVisible(bool on)
{
    // Phase 8 AG2: Sterne-Detection — nur Toggle-UI ohne Funktion (User-Entscheid
    // 2026-12-19; eigentliche Peak-Detection folgt in Phase 10). Nicht persistiert.
    m_starsVisible = on;
    if (m_starsBtn && m_starsBtn->isChecked() != on) {
        const QSignalBlocker b(m_starsBtn);
        m_starsBtn->setChecked(on);
    }
}

void MainWindow::setAutoStretch(bool on, bool persist)
{
    m_autoStretch = on;
    if (persist) { // Phase 8 AG2 (User-Entscheid 2026-12-19): nur Menü/Shortcut persistiert
        QSettings settings;
        settings.setValue(QStringLiteral("autostretch/enabled"), on);
        // Phase 6 AG1: Checkbox in Einstellungen → Autostretch nur bei Menü/Shortcut
        // syncen (signals blockiert) — Toolbar-Button ändert die Menü-Checkbox NICHT
        // (User-Entscheid 2026-12-19).
        if (m_autoStretchCheck && m_autoStretchCheck->isChecked() != on) {
            const QSignalBlocker blocker(m_autoStretchCheck);
            m_autoStretchCheck->setChecked(on);
        }
    }
    // Phase 8 AG2: Toolbar-Toggle synchronisieren
    if (m_autoStretchBtn && m_autoStretchBtn->isChecked() != on) {
        const QSignalBlocker blocker(m_autoStretchBtn);
        m_autoStretchBtn->setChecked(on);
    }
    if (!m_document)
        return;
    // Autostretch ist keine Manipulation (mission.md Kernprinzip 2):
    // kein Dirty-Flag, nie mitgespeichert, keine Rückfrage.
    BusyCursor busy; // Prozessieren: Anwender kann das Programm nicht bedienen (Querschnitt)
    m_document->setImage(on ? autostretchedImage() : m_pristine);
    refreshView();
}

QImage MainWindow::autostretchedImage() const
{
    // Autostretch sigma-/zielhelligkeits-basiert (konzept §6); verkettet
    // („Linked" an) oder ungerkettet (Default) je nach Einstellung.
    if (m_linkedAutoStretch)
        return MtfStretch::applyToImage(m_pristine, MtfStretch::estimateAutoLinked(m_pristine),
                                        MtfStretch::kChannelAll);
    const MtfStretch::AutoParameters autoParams = MtfStretch::estimateAuto(m_pristine);
    const bool gray = m_pristine.format() == QImage::Format_Grayscale16
                      || m_pristine.format() == QImage::Format_Grayscale8;
    if (gray)
        return MtfStretch::applyToImage(m_pristine, autoParams.mono);
    QImage stretched = MtfStretch::applyToImage(m_pristine, autoParams.r, MtfStretch::kChannelR);
    stretched = MtfStretch::applyToImage(stretched, autoParams.g, MtfStretch::kChannelG);
    stretched = MtfStretch::applyToImage(stretched, autoParams.b, MtfStretch::kChannelB);
    return stretched;
}

void MainWindow::setLinkedAutoStretch(bool on)
{
    // „Linked" wirkt nur auf den Autostretch (konzept §6); bei aktivem
    // Autostretch wird sofort neu gestreckt.
    m_linkedAutoStretch = on;
    {
        QSettings settings;
        settings.setValue(QStringLiteral("autostretch/linked"), on); // persistiert (Querschnitt: alle Einstellungen)
    }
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
