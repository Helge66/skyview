#include "MainWindow.h"

#include <QAction>
#include <QActionGroup>
#include <QCloseEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFont>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QProxyStyle>
#include <QStyleOption>
#include <QPushButton>
#include <QSpinBox>
#include <QTextBrowser>
#include <QWidgetAction>
#include <QMessageBox>
#include <algorithm>
#include <QScrollArea>
#include <QSplitter>
#include <QScreen>
#include <QVBoxLayout>
#include <functional>
#include <optional>
#include <QSettings>
#include <QTimer>
#include <QFileSystemModel>
#include <QIdentityProxyModel>
#include <QLineEdit>
#include <QToolBar>
#include <QTranslator>
#include <QLocale>
#include <QLibraryInfo>
#include <QEvent>

#include "ErrorDialog.h"
#include "HistoryDialog.h" // Phase 11 AG5
#include "MetadataDialog.h" // Phase 18 AG3
#include "Histogram.h"
#include "DirGuard.h"      // Phase 17 AG9: zentrale Root-/Arbeitsverzeichnis-Prüfung
#include "FilePanelWidget.h"
#include "HistogramWidget.h"
#include "IImageLoader.h"
#include "ImageDocument.h"
#include "ImageIO.h"
#include "Debayer.h"
#include "ImageView.h"
#include "mcp/McpServer.h" // Phase 16 AG2
#include "MtfStretch.h"
#include "SkyviewError.h"
#include "StretchDialog.h"

namespace {
constexpr double kDefaultSizeFactor = 0.8; // 80 % der Bildschirmbreite/-höhe (Querschnitt)
const char *kGeometryKey = "mainWindowGeometry";

// 2026-12-29: Einfache Vektor-Icons für die Toggle-Buttons (alle als Icon, gleiche Größe).
// Autostretch: MTF-ähnliche S-Kurve in einem 16×16-Rahmen.
QIcon makeStretchIcon()
{
    QPixmap pm(16, 16);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(Qt::white, 1.6));
    p.drawLine(2, 14, 14, 2); // Diagonale
    p.setPen(QPen(QColor(80, 160, 255), 1.8));
    QPainterPath curve;
    curve.moveTo(2, 14);
    curve.cubicTo(5, 14, 6, 3, 14, 2); // S-Kurve
    p.drawPath(curve);
    return QIcon(pm);
}

// Phase 17 AG9: Proxy-Modell für den Root-Auswahldialog — Bilddateien werden
// SICHTBAR, aber deaktiviert (ausgegraut) angezeigt: für Nicht-Verzeichnisse
// wird das Flag Qt::ItemIsEnabled entfernt. (QFileDialog::ShowDirsOnly würde die
// Dateien im Directory-Modus komplett ausblenden statt auszugrauen — verifiziert
// gegen Qt 6.) Verzeichnisse bleiben voll wählbar.
class GreyFilesProxyModel : public QIdentityProxyModel
{
public:
    explicit GreyFilesProxyModel(QObject *parent) : QIdentityProxyModel(parent) {}
    Qt::ItemFlags flags(const QModelIndex &index) const override
    {
        Qt::ItemFlags f = QIdentityProxyModel::flags(index);
        if ((f & Qt::ItemIsEnabled) && sourceModel()) {
            const QModelIndex src = mapToSource(index);
            bool isDir = false;
            if (auto *fsm = qobject_cast<const QFileSystemModel *>(sourceModel()))
                isDir = fsm->isDir(src);
            else
                isDir = QFileInfo(sourceModel()->data(src, QFileSystemModel::FilePathRole).toString()).isDir();
            if (!isDir)
                f &= ~Qt::ItemIsEnabled;
        }
        return f;
    }
};

// Debayer: 2×2-Bayer-Raster (R G / G B) — Motiv für Entmosaikieren.
QIcon makeBayerIcon()
{
    QPixmap pm(16, 16);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setPen(Qt::NoPen);
    p.fillRect(1, 1, 7, 7, QColor(220, 60, 60));   // R
    p.fillRect(8, 1, 7, 7, QColor(80, 200, 80));   // G
    p.fillRect(1, 8, 7, 7, QColor(80, 200, 80));   // G
    p.fillRect(8, 8, 7, 7, QColor(60, 90, 220));   // B
    return QIcon(pm);
}

// Histogramm: drei Balken unterschiedlicher Höhe.
QIcon makeHistogramIcon()
{
    QPixmap pm(16, 16);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setPen(Qt::NoPen);
    p.fillRect(2, 9, 3, 5, Qt::white);
    p.fillRect(6, 5, 3, 9, Qt::white);
    p.fillRect(10, 2, 3, 12, Qt::white);
    return QIcon(pm);
}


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

// 2026-12-29: Hinttext für eine Einstellungs-Zeile (QWidgetAction mit eingebetteten
// Widgets). Die Action allein reicht nicht: QMainWindow legt erst auf ersten Aufruf
// eine Statusleiste an (statusTip sichtbar), und bei eingebetteten Widgets bekommt
// das Kind unter der Maus den Hover — Tooltip daher auf die Zeile UND alle Kinder setzen.
void setRowHint(QWidget *row, const QString &text)
{
    row->setToolTip(text);
    const auto children = row->findChildren<QWidget *>();
    for (QWidget *w : children)
        w->setToolTip(text);
}

// Menü-Sektion: deaktivierte, fettgedruckte und ZENTRIERTE Kurzüberschrift
// (als QLabel in einem QWidgetAction — QAction selbst hat keine Textausrichtung).
// Querschnitt (User-Entscheid 2026-12-17): alle Sektionen im Menü
// „Einstellungen" sind sichtbar getrennt (Separator) und tragen eine
// kurze, zentrierte Überschrift.
QAction *menuHeading(QMenu *menu, const QString &text)
{
    auto *label = new QLabel(text, menu);
    label->setAlignment(Qt::AlignHCenter);
    label->setContentsMargins(6, 6, 6, 2); // vernünftiger Abstand um die Überschrift
    QFont font = label->font();
    font.setBold(true);
    label->setFont(font);
    auto *heading = new QWidgetAction(menu);
    heading->setDefaultWidget(label);
    heading->setEnabled(false);
    menu->addAction(heading);
    return heading;
}

// Phase 9 AG2 (User-Entscheid 2026-12-19): Sektions-Zeilen in „Einstellungen“ sind
// QWidgetActions — Qt zeichnet dafür KEINEN Shortcut-Hinweis (nur bei Text-Actions).
// Damit die Regel „Sektion mit Shortcut zeigt den Hinweis grau rechts“ erfüllt ist,
// wird hier ein eigenes graues Label mit dem Shortcut-Text in die Zeile gesetzt.
QLabel *shortcutHintLabel(QWidget *parent, const QKeySequence &key)
{
    auto *label = new QLabel(key.toString(QKeySequence::NativeText), parent);
    // QLabel nutzt je nach Stil WindowText oder Text als foregroundRole — beide grau setzen,
    // damit der Hinweis garantiert grau gezeichnet wird (User-Entscheid 2026-12-19).
    label->setForegroundRole(QPalette::Text);
    QPalette pal = label->palette();
    pal.setColor(QPalette::Text, QColor(Qt::gray));
    pal.setColor(QPalette::WindowText, QColor(Qt::gray));
    label->setPalette(pal);
    return label;
}

// Grauen Shortcut-Hinweis in einer Zeile über die GANZE Breite des Parent-Widgets:
// Checkbox linksbündig, Shortcut-Text rechtsbündig (Stretch dazwischen).
void addShortcutHintBesideCheckBox(QVBoxLayout *boxLayout, QCheckBox *check, QWidget *parent,
                                   const QKeySequence &key)
{
    auto *row = new QHBoxLayout();
    row->setContentsMargins(0, 0, 0, 0);
    row->addWidget(check);                          // Checkbox links
    row->addStretch(1);                             // volle Breite des Parent-Widgets
    row->addWidget(shortcutHintLabel(parent, key)); // Shortcut-Text rechts, grau
    boxLayout->addLayout(row);
}

// Phase 9 AG2 (User-Entscheid 2026-12-19): Shortcut-Hinweis im Menü GRAU zeichnen.
// Qt-Standard (CE_MenuItem) zeichnet den Shortcut in Textfarbe (schwarz); hier wird
// nur der Shortcut-Teil (rechts, im Text nach Tab) grau gezeichnet — das restliche
// Painting delegiert der QProxyStyle an den Plattform-Stil (kein setStyle auf App-Ebene).
class GrayShortcutMenuStyle : public QProxyStyle
{
public:
    using QProxyStyle::QProxyStyle;
    void drawControl(ControlElement element, const QStyleOption *option,
                     QPainter *painter, const QWidget *widget = nullptr) const override
    {
        if (element == CE_MenuItem) {
            if (auto *mo = qstyleoption_cast<const QStyleOptionMenuItem *>(option)) {
                const int tab = mo->text.indexOf(QLatin1Char('\t'));
                if (tab >= 0) {
                    QStyleOptionMenuItem opt = *mo;
                    const QString shortcut = opt.text.mid(tab + 1);
                    opt.text = opt.text.left(tab); // Basis zeichnet nur den Label-Teil
                    QProxyStyle::drawControl(element, &opt, painter, widget);
                    painter->save();
                    painter->setPen(QColor(Qt::gray)); // grauer Hinweis (User-Entscheid 2026-12-19)
                    QRect r = opt.rect;
                    r.setRight(r.right() - 6);
                    painter->drawText(r, Qt::AlignRight | Qt::AlignVCenter, shortcut);
                    painter->restore();
                    return;
                }
            }
        }
        QProxyStyle::drawControl(element, option, painter, widget);
    }
};
// Phase 9 AG3: Default-Sprache = Systemspracheinstellung (de/en, Fallback Deutsch).
QString systemDefaultLanguage()
{
    const QString lang = QLocale::system().name().left(2); // z. B. "de_DE" -> "de"
    return lang == QStringLiteral("en") ? QStringLiteral("en") : QStringLiteral("de");
}
} // namespace

// Phase 9 AG3: Translatoren (app + qtbase) — static, leben bis App-Ende.
QTranslator *MainWindow::s_appTranslator = nullptr;
QTranslator *MainWindow::s_qtTranslator = nullptr;
QString MainWindow::s_language = QStringLiteral("de");

QString MainWindow::language()
{
    return s_language;
}

void MainWindow::initLanguage(const QString &lang)
{
    // Ressource :/i18n/skyview_i18n.qrc ist in skyview_core (statische Lib) —
    // ohne Q_INIT_RESOURCE würde der Linker das qrc-Objekt in Test-Binaries drop.
    Q_INIT_RESOURCE(skyview_i18n);
    applyLanguage(lang, /*persist=*/false);
}

void MainWindow::applyLanguage(const QString &lang, bool persist)
{
    // Phase 9 AG3 (User-Entscheid 2026-12-19): Default Systemsprache, Fallback
    // Deutsch; explizite Wahl persistiert (QSettings) und gewinnt gegenüber System.
    const QString l = (lang == QLatin1String("en")) ? QStringLiteral("en") : QStringLiteral("de");
    if (persist) {
        QSettings settings;
        settings.setValue(QStringLiteral("language"), l);
    }
    if (l == s_language && s_appTranslator)
        return; // nichts zu tun (beim Start bereits installiert)
    if (s_appTranslator) {
        QApplication::removeTranslator(s_appTranslator);
        delete s_appTranslator;
        s_appTranslator = nullptr;
    }
    if (s_qtTranslator) {
        QApplication::removeTranslator(s_qtTranslator);
        delete s_qtTranslator;
        s_qtTranslator = nullptr;
    }
    s_language = l;
    s_appTranslator = new QTranslator;
    if (s_appTranslator->load(QStringLiteral(":/i18n/skyview_%1.qm").arg(l)))
        QApplication::installTranslator(s_appTranslator);
    // Qt-Standard-Buttons (OK, Abbrechen, …) lokalisieren (tech-stack.md)
    s_qtTranslator = new QTranslator;
    const QString qtDir = QLibraryInfo::path(QLibraryInfo::TranslationsPath);
    if (s_qtTranslator->load(QStringLiteral("qtbase_%1.qm").arg(l), qtDir))
        QApplication::installTranslator(s_qtTranslator);
}

void MainWindow::onLanguageChanged()
{
    // Live-Wechsel (User-Entscheid 2026-12-19): Menüleiste + Werkzeugleiste neu
    // aufbauen (tr()-Texte), dann LanguageChange an alle Top-Level-Widgets
    // (offene Dialoge) senden.
    retranslateUi();
    QEvent ev(QEvent::LanguageChange);
    const auto tops = QApplication::topLevelWidgets();
    for (QWidget *w : tops)
        QCoreApplication::sendEvent(w, &ev);
}

void MainWindow::retranslateUi()
{
    const auto oldMenus = menuBar()->findChildren<QMenu *>();
    menuBar()->clear();
    for (QMenu *m : oldMenus)
        m->deleteLater(); // NICHT qDeleteAll: das löschende Action-Objekt hängt selbst in einem alten Menü (Signal läuft noch)
    setupMenuBar();
    if (m_toolBar)
        removeToolBar(m_toolBar);
    setupToolBar();
    if (m_current)
        updateWindowTitle();
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_view(new ImageView)
{
    updateWindowTitle();

    // AG2 (Phase 3): Bildanzeige in QScrollArea — bei nicht passendem Bild
    // zentriert (Qt::AlignCenter) und Scrollbalken nur an den Überstands-Achsen.
    // Phase 6 AG2: zentrales Layout [Bildanzeige | Histogramm-Leiste]; die
    // Werkzeugleiste liegt darunter (addToolBar, BottomToolBarArea).
    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setObjectName(QStringLiteral("imageScrollArea"));
    scrollArea->setWidgetResizable(false);
    scrollArea->setAlignment(Qt::AlignCenter);
    // Korrektur HGI 
 //   scrollArea->setBackgroundRole(QPalette::Dark);
    scrollArea->setFrameShape(QFrame::NoFrame); // flach: kein 3D-Rahmen, nahtloser Übergang zur Histogramm-Leiste
    scrollArea->setWidget(m_view);
    m_scrollArea = scrollArea;

    auto *central = new QWidget(this);
    auto *centralLayout = new QHBoxLayout(central);
    centralLayout->setContentsMargins(0, 0, 0, 0);
    centralLayout->setSpacing(0);
    auto *leftColumn = new QWidget(central);
    auto *leftLayout = new QVBoxLayout(leftColumn);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(0);
    leftLayout->addWidget(scrollArea, 1);
    // Phase 12 AG6: QSplitter — Bilddatei-Fenster rechts in X (Breite) änderbar
    m_splitter = new QSplitter(Qt::Horizontal, central);
    m_splitter->setObjectName(QStringLiteral("mainSplitter"));
    m_splitter->setChildrenCollapsible(false);
    m_splitter->addWidget(leftColumn);
    m_splitter->setStretchFactor(0, 1);
    m_splitter->setStretchFactor(1, 0);
    centralLayout->addWidget(m_splitter);
    setCentralWidget(central);

    // Phase 6 AG2: Histogramm-Leiste zwischen Bildanzeige und Werkzeugleiste.
    m_histogramBar = new HistogramWidget(leftColumn);
    m_histogramBar->setObjectName(QStringLiteral("histogramBar"));
    leftLayout->addWidget(m_histogramBar);
    // 2026-12-29: Paint-Events für Lade-Busy-Cursor abfangen (Bild + Histogramm „gezeichnet")
    m_view->installEventFilter(this);
    m_histogramBar->installEventFilter(this);

    // Phase 6 AG2: persistierte Einstellungen laden (Defaults: aus / linear / 120 px)
    {
        QSettings settings;
        m_histogramVisible = settings.value(QStringLiteral("overlay/histogramVisible"), false).toBool();
        m_histogramLog = settings.value(QStringLiteral("overlay/histogramLog10"), false).toBool();
        m_histogram16Bit = settings.value(QStringLiteral("overlay/histogram16Bit"), false).toBool(); // 2026-12-18
        m_histogramCombWindow = settings.value(QStringLiteral("overlay/histogramCombFilter"), 0).toInt(); // Phase 18 AG1: 0/3/7 (Default aus); vorher bool, kompatibel
        m_histogramXLabels = settings.value(QStringLiteral("overlay/histogramXLabels"), false).toBool(); // Phase 12: X-Achsen-Beschriftung, Default AUS
        m_histogramHeight = qBound(40, settings.value(QStringLiteral("overlay/histogramHeight"), 120).toInt(), 480);
        m_autoStretch = settings.value(QStringLiteral("autostretch/enabled"), false).toBool();
        m_linkedAutoStretch = settings.value(QStringLiteral("autostretch/linked"), false).toBool();
        m_clippingVisible = settings.value(QStringLiteral("overlay/clippingVisible"), false).toBool();
        m_clipBlackPct = settings.value(QStringLiteral("overlay/clippingBlackPct"), 0.05).toDouble();
        m_clipWhitePct = settings.value(QStringLiteral("overlay/clippingWhitePct"), 99.0).toDouble();
        m_pixelValuesVisible = settings.value(QStringLiteral("overlay/pixelValuesVisible"), true).toBool(); // Phase 7, Default an (User-Entscheid 2026-12-18)
        m_hqMode = settings.value(QStringLiteral("hqmode/enabled"), false).toBool(); // Phase 10 AG1, Default aus
        m_filePanelVisible = settings.value(QStringLiteral("filepanel/visible"), false).toBool(); // Phase 12 AG6, Default aus (persistierte Checkbox in Sektion „Bilddateien“)
        m_filePanelWidth = qBound(120, settings.value(QStringLiteral("filepanel/width"), 200).toInt(), 480); // Phase 12 AG6: Vorgabe beim Öffnen
        // Phase 15 AG3: Debayer-Einstellungen (Default: aus / Auto / RCD)
        m_debayerEnabled = settings.value(QStringLiteral("debayer/enabled"), false).toBool();
        m_debayerPattern = qBound(0, settings.value(QStringLiteral("debayer/pattern"), 0).toInt(), 4);
        m_debayerAlgorithm = qBound(0, settings.value(QStringLiteral("debayer/algorithm"), 0).toInt(),
                                    int(Debayer::algorithms().size()) - 1);
        m_debayerActive = m_debayerEnabled; // Phase 15 AG4: Startwert aus persistierter Menü-Einstellung
        m_debayerAsk = settings.value(QStringLiteral("debayer/ask"), false).toBool(); // Phase 15: Rückfrage-Checkbox, Default aus
        m_mcpServerEnabled = settings.value(QStringLiteral("mcp/serverEnabled"), false).toBool(); // Phase 16 AG2, Default aus
    }

    // Phase 12 AG6 (Kernprinzip 9): Bilddatei-Fenster rechts im Splitter (in X änderbar).
    m_filePanel = new FilePanelWidget(m_splitter);
    m_filePanel->setObjectName(QStringLiteral("filePanel"));
    m_filePanel->setMinimumWidth(120);
    m_filePanel->setVisible(m_filePanelVisible);
    m_splitter->addWidget(m_filePanel);
    // Klick auf einen Eintrag lädt die Datei (Arbeitsverzeichnis-Logik wie < / >)
    connect(m_filePanel, &FilePanelWidget::fileSelected, this, [this](const QString &name) {
        if (!m_workingDir.isEmpty())
            openFile(QDir(m_workingDir).absoluteFilePath(name));
    });
    // Phase 12 AG4/AG5: Lösch-/Verschiebe-Button in der Menüleiste des Bilddateifensters
    connect(m_filePanel, &FilePanelWidget::deleteSelectedRequested, this, [this] { deleteSelectedFiles(); });
    connect(m_filePanel, &FilePanelWidget::moveSelectedRequested, this, [this] { moveSelectedFiles(); });
    // Ergänzung 2026-12-29: Auswahl-Button im Bilddateifenster.
    // Phase 17 AG9: Der Button wählt das ROOT-Verzeichnis (User-only, DirGuard).
    connect(m_filePanel, &FilePanelWidget::chooseWorkingDirRequested, this, [this] { chooseRootDirectory(); });
    // Phase 17 AG9: Doppelklick/Enter auf Verzeichniseintrag („.." oder Unterordner)
    // wechselt das Arbeitsverzeichnis — nur innerhalb des Root (DirGuard, User).
    connect(m_filePanel, &FilePanelWidget::dirSelected, this, [this](const QString &name) {
        if (m_workingDir.isEmpty())
            return;
        const QString target = (name == QStringLiteral(".."))
                                   ? QDir(m_workingDir).absoluteFilePath(QStringLiteral(".."))
                                   : QDir(m_workingDir).absoluteFilePath(name);
        setWorkingDirectory(target);
    });
    // Ergänzung 2026-12-29: Kontextmenü — Einzeldatei unter dem Cursor löschen/verschieben
    connect(m_filePanel, &FilePanelWidget::deleteFileRequested, this, [this](const QString &name) { deleteSingleFile(name); });
    connect(m_filePanel, &FilePanelWidget::moveFileRequested, this, [this](const QString &name) { moveSingleFile(name); });
    // Phase 12 AG4: Entf (Löschtaste) im Bilddateifenster löscht die markierten Dateien
    auto *deleteAction = new QAction(m_filePanel);
    deleteAction->setObjectName(QStringLiteral("deleteSelectedKeyAction"));
    deleteAction->setShortcut(QKeySequence(Qt::Key_Delete));
    deleteAction->setShortcutContext(Qt::WidgetWithChildrenShortcut); // wirkt nur im Panel
    connect(deleteAction, &QAction::triggered, this, [this] { deleteSelectedFiles(); });
    m_filePanel->addAction(deleteAction);
    // Ziehen des Splitters ändert die Breite nur für die Programmlaufzeit
    // (NICHT persistiert — User-Entscheid 2026-12-27; persistiert wird nur
    // die über die Spinbox in „Bilddateien“ eingestellte Vorgabe).
    connect(m_splitter, &QSplitter::splitterMoved, this, [this](int, int) {
        if (m_filePanel && m_filePanel->isVisible())
            setFilePanelWidth(m_filePanel->width(), /*persist=*/false);
    });
    // Anfangsbreite (Vorgabe beim Öffnen) anwenden, sobald das Fenster Layout hat
    QTimer::singleShot(0, this, [this] {
        if (m_splitter && m_filePanel)
            m_splitter->setSizes({ qMax(1, m_splitter->width() - m_filePanelWidth), m_filePanelWidth });
    });

    // 2026-12-29: Statusleiste anlegen — erst dadurch werden QAction::statusTip-
    // Hinttexte in den Menüs (Einstellungen etc.) tatsächlich angezeigt.
    statusBar();

    setupMenuBar();
    setupToolBar();
    setupViewShortcuts();
    setupHistogramBar();
    setupZoomLabel();
    applyClippingToView(); // Phase 6 AG5: gespeicherte Clipping-Einstellungen anwenden
    applyInitialGeometry();
    updateHistogramBar();
    applyDirDefaultAtStartup(); // Phase 17 AG9: Default-Verzeichnis (leer/„.“/Pfad) anwenden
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

MainWindow::~MainWindow()
{
    // 2026-12-29: Sicherheit — falls der Lade-Busy-Cursor noch aktiv ist, Stack balancieren.
    stopLoadBusyCursor();
    stopMcpServer(); // Phase 16 AG2
}

// 2026-12-29: Lade-Busy-Cursor. Start nach der Debayer-Rückfrage (diese bleibt mit
// normalem Cursor bedienbar), Ende ereignisgetrieben: erst nachdem das Bild (inkl.
// Clipping-Overlay im selben paintEvent) UND — falls eingeblendet — die Histogramm-
// Leiste gezeichnet wurden. Sicherheitstimer, falls keine Paint-Events geliefert werden.
void MainWindow::startLoadBusyCursor()
{
    if (m_loadBusy)
        QGuiApplication::restoreOverrideCursor(); // überlappende Ladung: Override-Stack balancieren
    m_loadBusy = true;
    m_loadImageDrawn = false;
    m_loadHistArmed = false;
    m_loadHistDrawn = !m_histogramVisible; // Histogramm aus → kein Histogramm-Paint abzuwarten
    QGuiApplication::setOverrideCursor(Qt::WaitCursor);
    QTimer::singleShot(5000, this, [this] { stopLoadBusyCursor(); }); // Fallback (z. B. Fenster unsichtbar)
}

void MainWindow::stopLoadBusyCursor()
{
    if (!m_loadBusy)
        return;
    m_loadBusy = false;
    QGuiApplication::restoreOverrideCursor();
}

void MainWindow::checkLoadBusyFinished()
{
    if (m_loadBusy && m_loadImageDrawn && m_loadHistDrawn)
        stopLoadBusyCursor();
}

bool MainWindow::eventFilter(QObject *obj, QEvent *ev)
{
    // 2026-12-29: Paint-Events von Bildanzeige und Histogramm-Leiste als „fertig gezeichnet"
    // werten, um den Lade-Busy-Cursor zu beenden.
    if (m_loadBusy && ev->type() == QEvent::Paint) {
        if (obj == m_view) {
            m_loadImageDrawn = true; // Clipping-Overlay wird im selben paintEvent gezeichnet
        } else if (obj == m_histogramBar && m_loadHistArmed) {
            m_loadHistDrawn = true;
        }
        checkLoadBusyFinished();
    }
    return QMainWindow::eventFilter(obj, ev);
}

void MainWindow::setupMenuBar()
{
    QMenu *fileMenu = menuBar()->addMenu(tr("Datei"));
    QAction *openAction = fileMenu->addAction(tr("Öffnen…"));
    // Phase 9 AG1: Shortcut als grauer Hinweis rechts im Menü (Qt-Standard via
    // QAction::setShortcut); Belegung gemäß Shortcut-Tabelle README.md
    // (User-Entscheid 2026-12-18: Öffnen Strg+O).
    openAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_O));
    connect(openAction, &QAction::triggered, this, [this] {
        const QString path = QFileDialog::getOpenFileName(
            this, tr("Bilddatei öffnen"), m_workingDir, openFileFilter());
        if (!path.isEmpty())
            openFile(path, /*fromMcp=*/false, /*setRoot=*/true); // 2027-01-01: Menü Datei → Öffnen setzt Root
    });
    fileMenu->addSeparator();
    QAction *saveAction = fileMenu->addAction(tr("Speichern"));
    saveAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_S)); // Phase 9 AG1, User-Entscheid 2026-12-18
    connect(saveAction, &QAction::triggered, this, &MainWindow::save);
    QAction *saveAsAction = fileMenu->addAction(tr("Speichern unter…"));
    // Phase 9 AG1: Speichern unter Strg+Alt+S (zuvor Strg+Shift+S — seit
    // 2026-12-18 an Sterne-Detection vergeben, User-Entscheid 2026-12-18)
    saveAsAction->setShortcut(QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_S));
    connect(saveAsAction, &QAction::triggered, this, &MainWindow::saveAs);
    fileMenu->addSeparator();
    QAction *quitAction = fileMenu->addAction(tr("Beenden"));
    connect(quitAction, &QAction::triggered, this, &QWidget::close);

    // Phase 4: Menü „Funktionen" mit Submenü „Transformation" verdrahten
    // (provisorisch; finale Menü-Verdrahtung in Phase 7).
    QMenu *functionsMenu = menuBar()->addMenu(tr("Funktionen"));
    // Phase 11 AG5: erster Eintrag im Menü „Funktionen": „Historie…"
    QAction *historyAction = functionsMenu->addAction(tr("Historie…"));
    connect(historyAction, &QAction::triggered, this, &MainWindow::openHistoryDialog);
    QMenu *transformationMenu = functionsMenu->addMenu(tr("Transformation"));
    QAction *histoAction = transformationMenu->addAction(tr("Histogrammtransformation…"));
    connect(histoAction, &QAction::triggered, this, &MainWindow::openStretchDialog);

    // Phase 9 AG2: Menü „Anzeige“ — Farbkanäle (Strg+1–4) und Einpassen (Strg+L)
    // werden in setupViewShortcuts mit den Shortcut-Actions verdrahtet.
    m_viewMenu = menuBar()->addMenu(tr("Anzeige"));

    // Menüleisten-Grundgerüst: Platzhalter-Einträge, Verdrahtung in Phasen 2–11.
    QMenu *infoMenu = menuBar()->addMenu(tr("Information"));
    // Phase 18 AG3: Information → Metadaten… (Strg+M, nicht-modaler Dialog).
    // Hinweis: Strg+M ist bis Phase 18 AG5 noch mit „Markieren" (Phase 12 AG3)
    // doppelt belegt — AG5 migriert Markieren auf Strg+Leertaste.
    QAction *metadataAction = infoMenu->addAction(tr("Metadaten…"));
    metadataAction->setObjectName(QStringLiteral("metadataAction"));
    metadataAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_M));
    connect(metadataAction, &QAction::triggered, this, &MainWindow::openMetadataDialog);

    // Einstellungen: eine Zeile „Autostretch <Checkbox an/aus> linked <Checkbox
    // gekettet>" (Spec Phase 8 — unbedingt in einer Zeile, aus Funktionen hierher
    // verschoben). Default: Autostretch aus, linked aus = ungerkettet.
    QMenu *settingsMenu = menuBar()->addMenu(tr("Einstellungen"));
    // Phase 9 AG3 (User-Entscheid 2026-12-19): Untermenü „Allgemein" als ERSTES
    // Untermenü (Reihenfolge: Allgemein, Stretch, Overlay) mit Sektion „Sprache“.
    QMenu *generalMenu = settingsMenu->addMenu(tr("Allgemein"));
    menuHeading(generalMenu, tr("Sprache"));
    // Phase 12 AG5 (User-Entscheid 2026-12-27): Sprachauswahl als Dropdown
    // (statt zweier Radio-Actions); Persistierung wie bisher.
    m_langCombo = new QComboBox(generalMenu);
    m_langCombo->addItem(tr("Deutsch"), QStringLiteral("de"));
    m_langCombo->addItem(tr("English"), QStringLiteral("en"));
    m_langCombo->setCurrentIndex(s_language == QStringLiteral("en") ? 1 : 0);
    connect(m_langCombo, &QComboBox::currentIndexChanged, this, [this](int index) {
        const QString lang = m_langCombo->itemData(index).toString();
        if (lang == s_language)
            return;
        applyLanguage(lang, /*persist=*/true); // explizite Wahl persistiert
        onLanguageChanged();
    });
    auto *langRow = new QWidget(generalMenu);
    auto *langRowLayout = new QHBoxLayout(langRow);
    langRowLayout->setContentsMargins(6, 4, 6, 4);
    langRowLayout->addWidget(m_langCombo);
    langRowLayout->addStretch(1);
    auto *langAction = new QWidgetAction(generalMenu);
    langAction->setDefaultWidget(langRow);
    langAction->setStatusTip(tr("Sprache der Bedienoberfläche (Deutsch/Englisch, Default = Systemsprache)"));
    setRowHint(langRow, langAction->statusTip()); // 2026-12-29: Hint auch über dem Combo sichtbar
    generalMenu->addAction(langAction);
    // Phase 10 AG1 (User-Entscheid 2026-12-23): Sektion „HQ Mode" — an/aus,
    // Default aus, persistiert via QSettings hqmode/enabled. Wirkt auf das
    // nächste Laden (>16-Bit-Quellen dann verlustfrei als Float).
    generalMenu->addSeparator();
    menuHeading(generalMenu, tr("HQ Mode"));
    auto *hqRow = new QWidget(generalMenu);
    auto *hqRowLayout = new QHBoxLayout(hqRow);
    hqRowLayout->setContentsMargins(6, 4, 6, 4);
    auto *hqLabel = new QLabel(tr("HQ Mode"), hqRow);
    m_hqModeCheck = new QCheckBox(hqRow);
    m_hqModeCheck->setObjectName(QStringLiteral("hqModeCheck"));
    m_hqModeCheck->setChecked(m_hqMode);
    hqRowLayout->addWidget(hqLabel);
    hqRowLayout->addWidget(m_hqModeCheck);
    hqRowLayout->addStretch(1);
    auto *hqRowAction = new QWidgetAction(generalMenu);
    hqRowAction->setDefaultWidget(hqRow);
    hqRowAction->setStatusTip(tr("HQ Mode: >16-Bit-Quellen werden verlustfrei als Float geladen"));
    setRowHint(hqRow, hqRowAction->statusTip()); // 2026-12-29: Hint auch über der Checkbox sichtbar
    generalMenu->addAction(hqRowAction);
    connect(m_hqModeCheck, &QCheckBox::toggled, this, [this](bool on) { setHqMode(on, /*persist=*/true); });
    // Phase 12 AG6 (Kernprinzip 9): Sektion „Bilddateien“ ÜBER „Werkzeugleiste“ —
    // BEIDE Parameter des Bilddatei-Fensters liegen hier und persistieren:
    // an/aus (filepanel/visible) + Breite als Vorgabe beim Öffnen (filepanel/width).
    // Der Shortcut Strg+F wirkt nur für die aktuelle Sitzung (nicht persistiert).
    generalMenu->addSeparator();
    menuHeading(generalMenu, tr("Bilddateien"));
    auto *filePanelRow = new QWidget(generalMenu);
    auto *filePanelLayout = new QVBoxLayout(filePanelRow);
    filePanelLayout->setContentsMargins(6, 4, 6, 4);
    m_filePanelCheck = new QCheckBox(tr("Bilddatei-Fenster anzeigen"), filePanelRow);
    m_filePanelCheck->setObjectName(QStringLiteral("filePanelCheck"));
    m_filePanelCheck->setChecked(m_filePanelVisible); // Default aus, persistiert
    addShortcutHintBesideCheckBox(filePanelLayout, m_filePanelCheck, filePanelRow,
                                  QKeySequence(Qt::CTRL | Qt::Key_F)); // grau rechts (Strg+F)
    auto *widthRow = new QHBoxLayout();
    widthRow->setContentsMargins(0, 0, 0, 0);
    widthRow->addWidget(new QLabel(tr("Breite"), filePanelRow));
    m_filePanelWidthSpin = new QSpinBox(filePanelRow);
    m_filePanelWidthSpin->setObjectName(QStringLiteral("filePanelWidthSpin"));
    m_filePanelWidthSpin->setRange(120, 480);
    m_filePanelWidthSpin->setSuffix(QStringLiteral(" px"));
    m_filePanelWidthSpin->setValue(m_filePanelWidth);
    widthRow->addWidget(m_filePanelWidthSpin);
    widthRow->addStretch(1);
    filePanelLayout->addLayout(widthRow);
    // Phase 17 AG9: Default für Root-/Arbeitsverzeichnis beim Start —
    // leer = keine Auswahl, „.“ = Verzeichnis der letzten Session, sonst direkter
    // Pfad (persistiert dirguard/defaultDir; MCP ändert das nie, Kernprinzip 13).
    auto *dirDefaultRow = new QHBoxLayout();
    dirDefaultRow->setContentsMargins(0, 0, 0, 0);
    dirDefaultRow->addWidget(new QLabel(tr("Standard-Verzeichnis"), filePanelRow));
    m_dirDefaultEdit = new QLineEdit(filePanelRow);
    m_dirDefaultEdit->setObjectName(QStringLiteral("dirDefaultEdit"));
    m_dirDefaultEdit->setPlaceholderText(tr("leer = keine Auswahl, „.“ = letzte Session"));
    {
        QSettings settings;
        m_dirDefaultEdit->setText(settings.value(QStringLiteral("dirguard/defaultDir"), QString()).toString());
    }
    dirDefaultRow->addWidget(m_dirDefaultEdit);
    auto *browseBtn = new QPushButton(tr("…"), filePanelRow);
    browseBtn->setObjectName(QStringLiteral("dirDefaultBrowse"));
    connect(browseBtn, &QPushButton::clicked, this, [this] {
        const QString dir = QFileDialog::getExistingDirectory(
            this, tr("Standard-Verzeichnis wählen"), m_dirDefaultEdit->text().isEmpty() ? QDir::homePath()
                                                                                      : m_dirDefaultEdit->text());
        if (!dir.isEmpty())
            m_dirDefaultEdit->setText(dir);
    });
    dirDefaultRow->addWidget(browseBtn);
    filePanelLayout->addLayout(dirDefaultRow);
    auto *filePanelAction = new QWidgetAction(generalMenu);
    filePanelAction->setDefaultWidget(filePanelRow);
    filePanelAction->setStatusTip(tr("Bilddatei-Fenster rechts an/aus (Strg+F) + Breite in px"));
    setRowHint(filePanelRow, filePanelAction->statusTip()); // 2026-12-29: Hint auch über Checkbox/Spinbox sichtbar
    filePanelAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_F)); // Shortcut-Hinweis + fensterweit wirksam
    generalMenu->addAction(filePanelAction);
    // Shortcut: nur für die laufende Instanz/Sitzung, NICHT persistiert (User-Entscheid 2026-12-27)
    connect(filePanelAction, &QAction::triggered, this,
            [this] { setFilePanelVisible(!m_filePanelVisible, /*persist=*/false); });
    // Menü-Checkbox: persistiert (filepanel/visible)
    connect(m_filePanelCheck, &QCheckBox::toggled, this,
            [this](bool on) { setFilePanelVisible(on, /*persist=*/true); });
    connect(m_filePanelWidthSpin, &QSpinBox::valueChanged, this,
            [this](int px) { setFilePanelWidth(px, /*persist=*/true); });
    // Phase 17 AG9: Default-Verzeichnis persistieren (User-Vorgabe; nie über MCP änderbar)
    connect(m_dirDefaultEdit, &QLineEdit::editingFinished, this, [this] {
        QSettings settings;
        settings.setValue(QStringLiteral("dirguard/defaultDir"), m_dirDefaultEdit->text().trimmed());
    });
    // Phase 15 AG3: Sektion „Debayer" in Einstellungen → Allgemein (nach „Bilddateien").
    // Checkbox Autodebayering an/aus (Default aus) + Dropdowns Pattern + Algorithmus,
    // persistiert via QSettings (debayer/enabled, debayer/pattern, debayer/algorithm).
    // 2026-12-29 (User-Vorgabe): Sektion „Stretch" liegt in Einstellungen → Allgemein
    // ÜBER der Sektion „Debayer" (nicht mehr als eigenes Untermenü). Inhalt wie bisher
    // (User-Entscheid 2026-12-17/19): auto + Link; „auto" = Autostretch an/aus (Strg+A),
    // „Link" = verkettet über alle Kanäle.
    generalMenu->addSeparator();
    menuHeading(generalMenu, tr("Stretch")); // zentrierte Kurzüberschrift der Sektion
    auto *autoStretchRow = new QWidget(generalMenu);
    // User-Entscheid 2026-12-19: „Link“ UNTER „auto“ (vertikal wie andere Sektionen).
    auto *stretchLayout = new QVBoxLayout(autoStretchRow);
    stretchLayout->setContentsMargins(6, 4, 6, 4);
    auto *autoLabel = new QLabel(tr("auto"), autoStretchRow);
    auto *autoCheck = new QCheckBox(autoStretchRow);
    autoCheck->setChecked(m_autoStretch);
    m_autoStretchCheck = autoCheck;
    auto *linkedLabel = new QLabel(tr("Link"), autoStretchRow); // User-Entscheid 2026-12-19: „linked“ heißt „Link“
    auto *linkedCheck = new QCheckBox(autoStretchRow);
    linkedCheck->setChecked(m_linkedAutoStretch);
    // Zeile 1: auto links, grauer Shortcut-Hinweis Strg+A rechts (volle Breite)
    auto *autoRow = new QHBoxLayout();
    autoRow->setContentsMargins(0, 0, 0, 0);
    autoRow->addWidget(autoLabel);
    autoRow->addWidget(autoCheck);
    autoRow->addStretch(1);
    autoRow->addWidget(shortcutHintLabel(autoStretchRow, QKeySequence(Qt::CTRL | Qt::Key_A))); // grau, rechts (Phase 9 AG2)
    stretchLayout->addLayout(autoRow);
    // Zeile 2: linked darunter (kein Shortcut — User-Entscheid 2026-12-19)
    auto *linkedRow = new QHBoxLayout();
    linkedRow->setContentsMargins(0, 0, 0, 0);
    linkedRow->addWidget(linkedLabel);
    linkedRow->addWidget(linkedCheck);
    linkedRow->addStretch(1);
    stretchLayout->addLayout(linkedRow);
    auto *autoStretchAction = new QWidgetAction(generalMenu);
    autoStretchAction->setDefaultWidget(autoStretchRow);
    autoStretchAction->setStatusTip(tr("Autostretch an/aus (Strg+A); Link = verkettet über alle Kanäle"));
    setRowHint(autoStretchRow, autoStretchAction->statusTip()); // 2026-12-29: Hinttext auch über den Checkboxen sichtbar
    generalMenu->addAction(autoStretchAction);
    connect(autoCheck, &QCheckBox::toggled, this, [this](bool on) { setAutoStretch(on, /*persist=*/true); }); // Menü persistiert (Querschnitt)
    connect(linkedCheck, &QCheckBox::toggled, this, &MainWindow::setLinkedAutoStretch);
    // Phase 9 AG2 (User-Entscheid 2026-12-19): Shortcut-Hinweis direkt an der
    // Einstellungs-Zeile (grau rechts im Menü) statt redundantem Eintrag unter
    // „Funktionen“. Menü/Shortcut persistiert wie die Checkbox.
    autoStretchAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_A));
    connect(autoStretchAction, &QAction::triggered, this,
            [this] { setAutoStretch(!m_autoStretch, /*persist=*/true); });
    generalMenu->addSeparator();
    menuHeading(generalMenu, tr("Debayer"));
    auto *debayerRow = new QWidget(generalMenu);
    auto *debayerLayout = new QVBoxLayout(debayerRow);
    debayerLayout->setContentsMargins(6, 4, 6, 4);
    // Zeile 1: Checkbox „debayer" (Label umbenannt, QSettings-Keys bleiben) + grauer Shortcut-Hinweis Strg+B
    m_debayerCheck = new QCheckBox(tr("debayer"), debayerRow);
    m_debayerCheck->setObjectName(QStringLiteral("debayerCheck"));
    m_debayerCheck->setChecked(m_debayerEnabled); // Default aus, persistiert
    addShortcutHintBesideCheckBox(debayerLayout, m_debayerCheck, debayerRow,
                                  QKeySequence(Qt::CTRL | Qt::Key_B)); // grau rechts (Strg+B)
    // Zeile 1b: persistierte Checkbox „Rückfrage" — User-Rückfrage bei aktivem Debayer,
    // ob das Bild debayert werden soll (Antwort „Nein" gilt nur für dieses eine Bild)
    m_debayerAskCheck = new QCheckBox(tr("Rückfrage"), debayerRow);
    m_debayerAskCheck->setObjectName(QStringLiteral("debayerAskCheck"));
    m_debayerAskCheck->setChecked(m_debayerAsk); // Default aus, persistiert debayer/ask
    m_debayerAskCheck->setToolTip(tr("Bei aktivem Debayer vor dem Einlesen eines debayer-fähigen Bildes nachfragen, ob es debayert werden soll (Nein gilt nur für dieses Bild)"));
    debayerLayout->addWidget(m_debayerAskCheck);
    // Zeile 2: Pattern-Dropdown [Auto, RGGB, BGGR, GBRG, GRBG]
    auto *patternRow = new QHBoxLayout();
    patternRow->setContentsMargins(0, 0, 0, 0);
    patternRow->addWidget(new QLabel(tr("Pattern"), debayerRow));
    m_debayerPatternCombo = new QComboBox(debayerRow);
    m_debayerPatternCombo->setObjectName(QStringLiteral("debayerPatternCombo"));
    m_debayerPatternCombo->addItem(tr("Auto"), 0);
    m_debayerPatternCombo->addItem(QStringLiteral("RGGB"), 1);
    m_debayerPatternCombo->addItem(QStringLiteral("BGGR"), 2);
    m_debayerPatternCombo->addItem(QStringLiteral("GBRG"), 3);
    m_debayerPatternCombo->addItem(QStringLiteral("GRBG"), 4);
    m_debayerPatternCombo->setToolTip(tr("Bayer-Muster: Auto liest es aus den Metadaten, manuelle Wahl überschreibt Auto"));
    m_debayerPatternCombo->setCurrentIndex(m_debayerPattern);
    patternRow->addWidget(m_debayerPatternCombo);
    patternRow->addStretch(1);
    debayerLayout->addLayout(patternRow);
    // Zeile 3: Algorithmus-Dropdown [RCD (Default), VNG4, …, Fast Debayer]
    auto *algoRow = new QHBoxLayout();
    algoRow->setContentsMargins(0, 0, 0, 0);
    algoRow->addWidget(new QLabel(tr("Algorithmus"), debayerRow));
    m_debayerAlgorithmCombo = new QComboBox(debayerRow);
    m_debayerAlgorithmCombo->setObjectName(QStringLiteral("debayerAlgorithmCombo"));
    for (Debayer::Algorithm a : Debayer::algorithms())
        m_debayerAlgorithmCombo->addItem(Debayer::algorithmName(a), int(a));
    m_debayerAlgorithmCombo->setToolTip(tr("Debayer-Algorithmus (Default RCD)"));
    m_debayerAlgorithmCombo->setCurrentIndex(m_debayerAlgorithm);
    algoRow->addWidget(m_debayerAlgorithmCombo);
    algoRow->addStretch(1);
    debayerLayout->addLayout(algoRow);
    auto *debayerAction = new QWidgetAction(generalMenu);
    debayerAction->setDefaultWidget(debayerRow);
    debayerAction->setStatusTip(tr("Debayer: Bayer-Rohbilder beim Einlesen entmosaikieren (Strg+B); Pattern, Algorithmus, Rückfrage"));
    setRowHint(debayerRow, debayerAction->statusTip()); // 2026-12-29: Hint auch über den Debayer-Zeilen sichtbar
    debayerAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_B)); // fensterweiter Shortcut Strg+B (AG4)
    generalMenu->addAction(debayerAction);
    connect(m_debayerCheck, &QCheckBox::toggled, this,
            [this](bool on) { setDebayerEnabled(on, /*persist=*/true); });
    connect(m_debayerAskCheck, &QCheckBox::toggled, this,
            [this](bool on) { setDebayerAsk(on, /*persist=*/true); });
    connect(m_debayerPatternCombo, &QComboBox::currentIndexChanged, this,
            [this](int index) { setDebayerPattern(index, /*persist=*/true); });
    connect(m_debayerAlgorithmCombo, &QComboBox::currentIndexChanged, this,
            [this](int index) { setDebayerAlgorithm(index, /*persist=*/true); });
    // Strg+B: Toolbar-Toggle feuern (nicht persistiert, User-Entscheid 2026-12-19 analog andere Toggles)
    connect(debayerAction, &QAction::triggered, this,
            [this] { setDebayerActive(!m_debayerActive); });
    // Phase 9 AG4: Sektion „Werkzeugleiste“ (Sichtbarkeit einzelner Toolbar-Buttons) —
    // darin persistierte Checkbox für die ANZEIGE des 📁-Toggle-Buttons (toolbar/filePanel).
    setupToolbarVisibilitySection(generalMenu);
    settingsMenu->addSeparator(); // nächstes Untermenü (Overlay) sichtbar getrennt

    // Phase 6 AG2: Einstellungen → Overlay → Sektion „Histogramm" (globale
    // Default-Einstellungen der Overlays, persistiert via QSettings;
    // roadmap.md Querschnitt „Einstellungen → Overlay").
    QMenu *overlayMenu = settingsMenu->addMenu(tr("Overlay"));
    menuHeading(overlayMenu, tr("Histogramm")); // Sektions-Kurzüberschrift (weitere Sektionen per Separator getrennt)
    auto *histRow = new QWidget(overlayMenu);
    // User-Entscheid 2026-12-17: Einträge der Sektion untereinander (vertikal)
    auto *histRowLayout = new QVBoxLayout(histRow);
    histRowLayout->setContentsMargins(6, 4, 6, 4);
    m_histogramVisibleCheck = new QCheckBox(tr("an/aus"), histRow);
    m_histogramVisibleCheck->setChecked(m_histogramVisible); // Default aus
    // (Hint Strg+H hängt inline an der Checkbox — siehe addShortcutHintBesideCheckBox unten)
    m_histogramLogCheck = new QCheckBox(tr("Log10"), histRow); // linear/log10 (Korrektur 2026-12-17, zuvor „Skalierung“)
    m_histogramLogCheck->setChecked(m_histogramLog); // Default linear (log10 aus)
    m_histogram16BitCheck = new QCheckBox(tr("16Bit"), histRow); // 2026-12-18: 65536 Bins statt 256
    m_histogram16BitCheck->setChecked(m_histogram16Bit); // Default aus (256 Bins)
    // Phase 18 AG1: Kammfilter als Dropdown (kein / Median 3 / Median 7), persistiert
    auto *combLabel = new QLabel(tr("Kammfilter"), histRow);
    m_histogramCombCombo = new QComboBox(histRow);
    m_histogramCombCombo->addItem(tr("kein"), 0);
    m_histogramCombCombo->addItem(tr("Median 3"), 3);
    m_histogramCombCombo->addItem(tr("Median 7"), 7);
    m_histogramCombCombo->setCurrentIndex(qBound(0, m_histogramCombWindow == 3 ? 1 : (m_histogramCombWindow == 7 ? 2 : 0), 2));
    m_histogramXLabelsCheck = new QCheckBox(tr("Helligkeitsstufen (X-Achse)"), histRow); // Phase 12: X-Achsen-Beschriftung, Default aus
    m_histogramXLabelsCheck->setChecked(m_histogramXLabels);
    addShortcutHintBesideCheckBox(histRowLayout, m_histogramVisibleCheck, histRow, QKeySequence(Qt::CTRL | Qt::Key_H)); // grau rechts hinter „an/aus“ (Phase 9 AG2)
    histRowLayout->addWidget(m_histogramLogCheck);
    histRowLayout->addWidget(m_histogramXLabelsCheck); // Phase 12: Helligkeitsstufen (X-Achse)
    histRowLayout->addWidget(m_histogram16BitCheck);
    histRowLayout->addWidget(combLabel);
    histRowLayout->addWidget(m_histogramCombCombo);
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
    histAction->setStatusTip(tr("Histogramm-Leiste: an/aus (Strg+H), log10-Skalierung, 16Bit, Kammfilter, Helligkeitsstufen, Höhe"));
    setRowHint(histRow, histAction->statusTip()); // 2026-12-29: Hint auch über den Checkboxen/Spinbox sichtbar
    overlayMenu->addAction(histAction);
    connect(m_histogramVisibleCheck, &QCheckBox::toggled, this, [this](bool on) { setHistogramBarVisible(on, /*persist=*/true); }); // Menü persistiert
    connect(m_histogramLogCheck, &QCheckBox::toggled, this, &MainWindow::setHistogramLogScale);
    connect(m_histogram16BitCheck, &QCheckBox::toggled, this, &MainWindow::setHistogram16Bit); // 2026-12-18
    connect(m_histogramCombCombo, &QComboBox::currentIndexChanged, this, [this](int) { setHistogramCombFilter(m_histogramCombCombo->currentData().toInt()); }); // Phase 18 AG1
    connect(m_histogramXLabelsCheck, &QCheckBox::toggled, this, &MainWindow::setHistogramXLabels); // Phase 12
    connect(m_histogramHeightSpin, &QSpinBox::valueChanged, this, &MainWindow::setHistogramHeight);
    // Phase 9 AG2 (User-Entscheid 2026-12-19): Shortcut-Hinweis an der Sektions-Zeile
    histAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_H));
    connect(histAction, &QAction::triggered, this,
            [this] { setHistogramBarVisible(!m_histogramVisible, /*persist=*/true); });


    // Phase 6 AG5: Sektion „Clipping" (sichtbar getrennt + zentrierte Kurzüberschrift)
    overlayMenu->addSeparator();
    menuHeading(overlayMenu, tr("Clipping"));
    auto *clipRow = new QWidget(overlayMenu);
    auto *clipLayout = new QVBoxLayout(clipRow); // Einträge untereinander
    clipLayout->setContentsMargins(6, 4, 6, 4);
    m_clippingVisibleCheck = new QCheckBox(tr("an/aus"), clipRow);
    m_clippingVisibleCheck->setChecked(m_clippingVisible); // Default aus
    addShortcutHintBesideCheckBox(clipLayout, m_clippingVisibleCheck, clipRow, QKeySequence(Qt::CTRL | Qt::Key_C)); // grau rechts hinter „an/aus“ (Phase 9 AG2)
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
    clipAction->setStatusTip(tr("Clipping-Overlay: an/aus (Strg+C), Schwarzpunkt/Weißpunkt in %"));
    setRowHint(clipRow, clipAction->statusTip()); // 2026-12-29: Hint auch über den Checkboxen/Spinboxen sichtbar
    overlayMenu->addAction(clipAction);
    connect(m_clippingVisibleCheck, &QCheckBox::toggled, this, [this](bool on) { setClippingVisible(on, /*persist=*/true); }); // Menü persistiert
    connect(m_clipBlackSpin, &QDoubleSpinBox::valueChanged, this, &MainWindow::setClippingBlackPct);
    connect(m_clipWhiteSpin, &QDoubleSpinBox::valueChanged, this, &MainWindow::setClippingWhitePct);
    // Phase 9 AG2 (User-Entscheid 2026-12-19): Shortcut-Hinweis an der Sektions-Zeile
    clipAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_C));
    connect(clipAction, &QAction::triggered, this,
            [this] { setClippingVisible(!m_clippingVisible, /*persist=*/true); });


    // Phase 7: Sektion „Messen" (Pixelanzeige an/aus)
    overlayMenu->addSeparator();
    menuHeading(overlayMenu, tr("Messen"));
    auto *measureRow = new QWidget(overlayMenu);
    auto *measureLayout = new QVBoxLayout(measureRow);
    measureLayout->setContentsMargins(6, 4, 6, 4);
    m_pixelValuesCheck = new QCheckBox(tr("Pixel"), measureRow); // User-Entscheid 2026-12-18: Benennung „Pixel“
    m_pixelValuesCheck->setChecked(m_pixelValuesVisible); // Default an (User-Entscheid 2026-12-18)
    addShortcutHintBesideCheckBox(measureLayout, m_pixelValuesCheck, measureRow, QKeySequence(Qt::CTRL | Qt::Key_P)); // grau rechts hinter „Pixel“ (Phase 9 AG2)
    auto *measureAction = new QWidgetAction(overlayMenu);
    measureAction->setDefaultWidget(measureRow);
    measureAction->setStatusTip(tr("Pixelanzeige (Messen): R/G/B-Werte unter dem Cursor an/aus (Strg+P)"));
    setRowHint(measureRow, measureAction->statusTip()); // 2026-12-29: Hint auch über der Checkbox sichtbar
    overlayMenu->addAction(measureAction);
    connect(m_pixelValuesCheck, &QCheckBox::toggled, this, &MainWindow::setPixelValuesVisible);
    // Phase 9 AG2 (User-Entscheid 2026-12-19): Shortcut-Hinweis an der Sektions-Zeile
    measureAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_P));
    connect(measureAction, &QAction::triggered, this,
            [this] { setPixelValuesVisible(!m_pixelValuesVisible); });


    // Phase 9 AG2 (User-Entscheid 2026-12-19): neue Sektion „Sternanalyse“ mit an/aus +
    // Shortcut-Hinweis Strg+Shift+S (bis Phase 10 nicht persistiert, immer aus beim Start).
    overlayMenu->addSeparator();
    menuHeading(overlayMenu, tr("Sternanalyse")); // User-Entscheid 2026-12-19: Sektion heißt „Sternanalyse“
    auto *starsRow = new QWidget(overlayMenu);
    auto *starsLayout = new QVBoxLayout(starsRow);
    starsLayout->setContentsMargins(6, 4, 6, 4);
    m_starsVisibleCheck = new QCheckBox(tr("an/aus"), starsRow);
    m_starsVisibleCheck->setChecked(m_starsVisible); // Default aus (Phase 8: bis Phase 10 immer aus)
    addShortcutHintBesideCheckBox(starsLayout, m_starsVisibleCheck, starsRow, QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S)); // grau rechts hinter „an/aus“ (Phase 9 AG2)
    auto *starsRowAction = new QWidgetAction(overlayMenu);
    starsRowAction->setDefaultWidget(starsRow);
    starsRowAction->setStatusTip(tr("Sternanalyse (Sterne-Detection) an/aus (Strg+Shift+S)"));
    setRowHint(starsRow, starsRowAction->statusTip()); // 2026-12-29: Hint auch über der Checkbox sichtbar
    starsRowAction->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S));
    overlayMenu->addAction(starsRowAction);
    connect(starsRowAction, &QAction::triggered, this, [this] { setStarsVisible(!m_starsVisible); });
    connect(m_starsVisibleCheck, &QCheckBox::toggled, this, [this](bool on) { setStarsVisible(on); });

    // Phase 16 AG2: Einstellungen → MCP → Sektion „MCP Server“ (persistierte
    // Checkbox an/aus, Default aus; der MCP-Server selbst ändert nie QSettings).
    settingsMenu->addSeparator();
    QMenu *mcpMenu = settingsMenu->addMenu(tr("MCP"));
    menuHeading(mcpMenu, tr("MCP Server"));
    auto *mcpRow = new QWidget(mcpMenu);
    auto *mcpLayout = new QVBoxLayout(mcpRow);
    mcpLayout->setContentsMargins(6, 4, 6, 4);
    m_mcpServerCheck = new QCheckBox(tr("an/aus"), mcpRow);
    m_mcpServerCheck->setObjectName(QStringLiteral("mcpServerCheck"));
    m_mcpServerCheck->setChecked(m_mcpServerEnabled); // Default aus
    mcpLayout->addWidget(m_mcpServerCheck);
    auto *mcpAction = new QWidgetAction(mcpMenu);
    mcpAction->setDefaultWidget(mcpRow);
    mcpAction->setStatusTip(tr("MCP-Server (stdio) mit skyview starten/stoppen — an/aus"));
    setRowHint(mcpRow, mcpAction->statusTip());
    mcpMenu->addAction(mcpAction);
    connect(m_mcpServerCheck, &QCheckBox::toggled, this,
            [this](bool on) { setMcpServerEnabled(on, /*persist=*/true); });

    // Hilfe (AG6): „Über skyview" mit Programminformation und Versionsnummer.
    QMenu *helpMenu = menuBar()->addMenu(tr("Hilfe"));
    // Phase 14 (Kernprinzip 11): „Handbuch" als ERSTER Eintrag im Menü Hilfe.
    QAction *manualAction = helpMenu->addAction(tr("Handbuch"));
    manualAction->setObjectName(QStringLiteral("manualAction"));
    connect(manualAction, &QAction::triggered, this, &MainWindow::showManual);
    QAction *aboutAction = helpMenu->addAction(tr("Über skyview"));
    connect(aboutAction, &QAction::triggered, this, &MainWindow::showAbout);

    // Phase 9 AG2 (User-Entscheid 2026-12-19): Shortcut-Hinweise in ALLEN Menüs grau
    // (Proxy-Style nur auf den Menü-Widgets, App-Stil bleibt plattform-nativ).
    // Intentional geleakt: static-Objekt würde nach QApplication zerstört → Crash beim Exit.
    static auto *grayShortcutStyle = new GrayShortcutMenuStyle;
    const auto allMenus = menuBar()->findChildren<QMenu *>();
    for (QMenu *menu : allMenus)
        menu->setStyle(grayShortcutStyle);
}

QString MainWindow::versionString()
{
    // Version zur Laufzeit aus der VERSION-Datei lesen (nicht mehr zur
    // Build-Zeit einbetten): installiert unter /usr/share/doc/skyview/VERSION,
    // sonst neben der exe, sonst Repo-Root (Dev). Format: "<x.y.z> <hash>".
    const QStringList candidates = {
        QStringLiteral("/usr/share/doc/skyview/VERSION"),
        QCoreApplication::applicationDirPath() + QStringLiteral("/VERSION"),
        QStringLiteral("VERSION"),
    };
    for (const QString &path : candidates) {
        QFile f(path);
        if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            const QString first = QString::fromUtf8(f.readLine()).trimmed();
            const QString ver = first.section(QLatin1Char(' '), 0, 0);
            if (ver.contains(QLatin1Char('.')))
                return ver;
        }
    }
    return QStringLiteral("0.0.0");
}

QString MainWindow::aboutText()
{
    // Phase 14: Lizenz-Hinweis + klickbarer Link auf die Lizenzdatei (Lieferartefakt).
    return tr("skyview — Bilddatei-Viewer für Astronomiebilder\n\nVersion %1\n\n"
              "Lizenz: GNU General Public License v3 —\n%2")
        .arg(versionString())
        .arg(QStringLiteral("<a href=\"%1\">%1</a>").arg(licenseFileUrl()));
}

void MainWindow::showAbout()
{
    // RichText, damit der Lizenz-Link klickbar ist (Phase 14).
    QMessageBox box(QMessageBox::Information, tr("Über skyview"), aboutText());
    box.setTextFormat(Qt::RichText);
    box.setStandardButtons(QMessageBox::Ok);
    box.exec();
}

QString MainWindow::licenseFileUrl()
{
    // Phase 14: Lizenzdatei als Lieferartefakt (Installationsskripte).
    return QStringLiteral("file:///usr/share/doc/skyview/LICENSE");
}

QString MainWindow::manualFilePath()
{
    // Phase 14: Quelle des Handbuchs — installiertes Lieferartefakt zuerst,
    // Fallback im Dev-Lauf: manual.md im Arbeits-/Anwendungsverzeichnis.
    const QString installed = QStringLiteral("/usr/share/doc/skyview/manual.md");
    if (QFile::exists(installed))
        return installed;
    const QString nextToApp = QCoreApplication::applicationDirPath() + QStringLiteral("/manual.md");
    if (QFile::exists(nextToApp))
        return nextToApp;
    return QStringLiteral("manual.md"); // Dev-Lauf: Repo-Root als CWD
}

void MainWindow::showManual()
{
    // Phase 14 (Kernprinzip 11): Hilfe → Handbuch zeigt die ausgelieferte
    // manual.md in einem Dialog gerendert an (Markdown via QTextBrowser).
    const QString path = manualFilePath();
    QDialog dialog(this);
    dialog.setObjectName(QStringLiteral("manualDialog"));
    dialog.setWindowTitle(tr("Handbuch"));
    dialog.resize(720, 600);
    auto *layout = new QVBoxLayout(&dialog);
    auto *browser = new QTextBrowser(&dialog);
    browser->setObjectName(QStringLiteral("manualBrowser"));
    browser->setOpenExternalLinks(false);
    QFile file(path);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text))
        browser->setMarkdown(QString::fromUtf8(file.readAll()));
    else
        browser->setMarkdown(tr("Handbuch nicht gefunden: %1").arg(path));
    layout->addWidget(browser);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    dialog.exec();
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
    // oder F1–F12). Phase 9 AG2: die Actions hängen zusätzlich in Menüs
    // (m_viewMenu „Anzeige“ bzw. m_functionsMenu „Funktionen"), sodass der
    // Shortcut als grauer Hinweis rechts im Menü sichtbar ist (User-Entscheid
    // 2026-12-19: alle fensterweiten Actions erhalten sichtbare Menüeinträge).
    auto addShortcut = [this](const QKeySequence &key, const std::function<void()> &fn,
                              QAction *action = nullptr) {
        if (!action)
            action = new QAction(this);
        action->setShortcut(key);
        connect(action, &QAction::triggered, this, fn);
        addAction(action); // fensterweit wirksam
        return action;
    };

    // Phase 9 AG2: Menü „Anzeige" — Sektion „Farbkanal" (exklusiv, checkable)
    auto *channelGroup = new QActionGroup(this);
    channelGroup->setExclusive(true);
    auto addChannel = [this, channelGroup, addShortcut](const QString &text, const QKeySequence &key,
                                           ImageView::Channel channel, QAction **member) {
        QAction *action = addShortcut(key, [this, channel] { m_view->setChannel(channel); });
        action->setText(text);
        action->setCheckable(true);
        action->setChecked(m_view->channel() == channel);
        channelGroup->addAction(action);
        m_viewMenu->addAction(action);
        *member = action;
    };
    menuHeading(m_viewMenu, tr("Farbkanal"));
    addChannel(tr("RGB"), QKeySequence(Qt::CTRL | Qt::Key_1), ImageView::Channel::RGB, &m_channelRgbAction);
    addChannel(tr("Rot"), QKeySequence(Qt::CTRL | Qt::Key_2), ImageView::Channel::R, &m_channelRAction);
    addChannel(tr("Grün"), QKeySequence(Qt::CTRL | Qt::Key_3), ImageView::Channel::G, &m_channelGAction);
    addChannel(tr("Blau"), QKeySequence(Qt::CTRL | Qt::Key_4), ImageView::Channel::B, &m_channelBAction);
    // Kanal-Anzeige spiegelt sich in den Menü-Actions (z. B. nach Shortcut Strg+1–4)
    connect(m_view, &ImageView::channelChanged, this, [this](ImageView::Channel channel) {
        const QList<QAction *> channelActions = { m_channelRgbAction, m_channelRAction,
                                                  m_channelGAction, m_channelBAction };
        const QList<ImageView::Channel> channels = { ImageView::Channel::RGB, ImageView::Channel::R,
                                                      ImageView::Channel::G, ImageView::Channel::B };
        for (int i = 0; i < channelActions.size(); ++i) {
            if (channelActions[i] && channelActions[i]->isChecked() != (channels[i] == channel)) {
                const QSignalBlocker b(channelActions[i]);
                channelActions[i]->setChecked(channels[i] == channel);
            }
        }
    });

    // Einpassen Letterbox/Pillarbox: Strg+L (User-Entscheid 2026-12-18; zuvor
    // Strg+P, das jetzt die Pixelanzeige belegt — keine Doppelbelegung möglich).
    m_viewMenu->addSeparator();
    menuHeading(m_viewMenu, tr("Einpassen"));
    m_fitModeAction = addShortcut(QKeySequence(Qt::CTRL | Qt::Key_L), [this] {
        m_view->setFitMode(m_view->fitMode() == ImageView::FitMode::Letterbox
                               ? ImageView::FitMode::Pillarbox
                               : ImageView::FitMode::Letterbox);
    });
    m_fitModeAction->setText(tr("Letterbox/Pillarbox umschalten"));
    m_viewMenu->addAction(m_fitModeAction);

    // Phase 9 AG2 (User-Entscheid 2026-12-19): Die An/Aus-Toggles (Autostretch Strg+A,
    // Histogramm Strg+H, Clipping Strg+C, Sterne Strg+Shift+S, Pixelanzeige Strg+P)
    // hängen NICHT unter „Funktionen“, sondern direkt an den Einstellungs-Zeilen in
    // setupMenuBar (Einstellungen → Stretch bzw. → Overlay) — keine Redundanz.
    // Die Shortcuts bleiben fensterweit wirksam, weil die Actions in der Menüleiste liegen.

    // Phase 12 AG3: Markierung des aktuell angezeigten Bildes im Bilddatei-Fenster
    // toggeln — Phase 18 AG5: Shortcut von Strg+M auf Strg+Leertaste migriert
    // (Strg+M ist ab Phase 18 AG3 der Metadaten-Dialog).
    addShortcut(QKeySequence(Qt::CTRL | Qt::Key_Space), [this] { toggleCurrentFileSelected(); });
    // Phase 12 AG5: Strg+V verschiebt die markierten Bilddateien in einen Zielordner
    // (User-Entscheid 2026-12-28, Belegung in der Shortcut-Tabelle README.md).
    addShortcut(QKeySequence(Qt::CTRL | Qt::Key_V), [this] { moveSelectedFiles(); });
}

// Phase 9 AG4 (User-Entscheid 2026-12-19): Einstellungen → Allgemein → Sektion
// „Werkzeugleiste“ — pro Toolbar-Button eine persistierte Checkbox (Default sichtbar).
void MainWindow::setupToolbarVisibilitySection(QMenu *generalMenu)
{
    generalMenu->addSeparator();
    menuHeading(generalMenu, tr("Werkzeugleiste"));
    auto *row = new QWidget(generalMenu);
    auto *layout = new QVBoxLayout(row);
    layout->setContentsMargins(6, 4, 6, 4);
    auto addCheck = [this, row, layout](const QString &label, const QString &key, bool defaultVisible = true) {
        auto *cb = new QCheckBox(label, row);
        cb->setChecked(QSettings().value(QStringLiteral("toolbar/") + key, defaultVisible).toBool());
        layout->addWidget(cb);
        m_toolVisChecks.insert(key, cb);
        connect(cb, &QCheckBox::toggled, this, [this, key](bool on) {
            QSettings().setValue(QStringLiteral("toolbar/") + key, on); // persistiert (Querschnitt)
            applyToolbarVisibility(key, on);
        });
    };
    // Phase 15 (Grundsatzentscheidung 2026-12-29): Reihenfolge wie in der Werkzeugleiste:
    // Autostretch, Debayer, Histogramm, Clipping, Star Detection, DateinamenMenü.
    addCheck(tr("Autostretch"), QStringLiteral("autoStretch"));
    addCheck(tr("Debayer"), QStringLiteral("debayer")); // Phase 15 AG4: steuert die ANZEIGE des B-Toggle-Buttons (Default sichtbar)
    addCheck(tr("Histogramm"), QStringLiteral("histogram"));
    addCheck(tr("Clipping (●)"), QStringLiteral("clipping"));
    addCheck(tr("Sternanalyse (★)"), QStringLiteral("stars"));
    addCheck(tr("Bildwechsel (< >)"), QStringLiteral("imageNav")); // beide Buttons gemeinsam
    addCheck(tr("Werkzeugmenü (🖌)"), QStringLiteral("toolsMenu"));
    addCheck(tr("Bilddatei-Fenster (📁)"), QStringLiteral("filePanel")); // Phase 12 AG6: steuert die ANZEIGE des 📁-Toggle-Buttons in der Werkzeugleiste (Default sichtbar)
    // KEINE Pixelanzeige-Checkbox hier (User-Entscheid 2026-12-19): redundant zu
    // Einstellungen → Overlay → Sektion „Messen“ (Checkbox „Pixel“ steuert die Anzeige).
    auto *rowAction = new QWidgetAction(generalMenu);
    rowAction->setDefaultWidget(row);
    rowAction->setStatusTip(tr("Sichtbarkeit der einzelnen Werkzeugleisten-Buttons (persistiert)"));
    setRowHint(row, rowAction->statusTip()); // 2026-12-29: Hint auch über den Checkboxen sichtbar
    generalMenu->addAction(rowAction);
}

void MainWindow::applyToolbarVisibility(const QString &key, bool on)
{
    // Sichtbarkeit über die Toolbar-Action steuern (QToolBar zeigt Widgets sonst erneut an)
    const auto actions = m_toolVisActions.value(key);
    for (QAction *a : actions)
        if (a)
            a->setVisible(on);
}

void MainWindow::setupToolBar()
{
    // Phase 8 AG1: Werkzeugleisten-Grundgerüst — Layout von links nach rechts (Grid-Vorschlag Rev 2):
    // Toggle-Gruppe (A/H/Clipping/Sterne) | stretch | < > | stretch | Werkzeugmenü | Anzeige-Kurzinfo (HQ + Format) | Pixelanzeige
    m_toolBar = new QToolBar(tr("Werkzeuge"), this);
    m_toolBar->setObjectName(QStringLiteral("toolsToolBar"));
    addToolBar(Qt::BottomToolBarArea, m_toolBar); // Werkzeugleiste unten

    // Toggle-Buttons links (checkable; Funktion/Verknüpfung in AG2).
    // 2026-12-29: ALLE Toggle-Buttons als Icons (gleiche Größe siehe setFixedSize unten).
    m_autoStretchBtn = new QPushButton(m_toolBar);
    m_autoStretchBtn->setObjectName(QStringLiteral("autoStretchBtn"));
    m_autoStretchBtn->setCheckable(true);
    m_autoStretchBtn->setIcon(makeStretchIcon()); // Icon statt Text „A"
    m_autoStretchBtn->setToolTip(tr("Autostretch an/aus (Strg+A)"));
    m_toolVisActions[QStringLiteral("autoStretch")] = { m_toolBar->addWidget(m_autoStretchBtn) }; // Phase 9 AG4

    // Phase 15 AG4: Debayer-Toggle-Button „B" (Strg+B) — Reihenfolge in der
    // Werkzeugleiste: Autostretch, Debayer, Histogramm, Clipping, Star Detection, DateinamenMenü.
    // Nicht-persistentes Umschalten; lädt die Datei mit neuer Debayer-Vorgabe neu;
    // ausgegraut, wenn kein Debayering möglich (updateDebayerButtonState bei Bildwechsel).
    m_debayerBtn = new QPushButton(m_toolBar);
    m_debayerBtn->setObjectName(QStringLiteral("debayerBtn"));
    m_debayerBtn->setCheckable(true);
    m_debayerBtn->setIcon(makeBayerIcon()); // Icon statt Text „B"
    m_debayerBtn->setChecked(m_debayerActive); // Startwert aus persistierter Menü-Einstellung
    m_debayerBtn->setToolTip(tr("Debayer an/aus (Strg+B) — Datei wird neu eingelesen"));
    m_debayerBtnPtr = m_debayerBtn; // QPointer: null beim Zerstören (z. B. ~MainWindow)
    m_toolVisActions[QStringLiteral("debayer")] = { m_toolBar->addWidget(m_debayerBtn) };

    m_histogramBtn = new QPushButton(m_toolBar);
    m_histogramBtn->setObjectName(QStringLiteral("histogramBtn"));
    m_histogramBtn->setCheckable(true);
    m_histogramBtn->setIcon(makeHistogramIcon()); // Icon statt Text „H"
    m_histogramBtn->setToolTip(tr("Histogramm an/aus (Strg+H)"));
    m_toolVisActions[QStringLiteral("histogram")] = { m_toolBar->addWidget(m_histogramBtn) }; // Phase 9 AG4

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
    m_toolVisActions[QStringLiteral("clipping")] = { m_toolBar->addWidget(m_clippingBtn) }; // Phase 9 AG4

    // Sterne-Detection: Icon Stern
    m_starsBtn = new QPushButton(QStringLiteral("★"), m_toolBar);
    m_starsBtn->setObjectName(QStringLiteral("starsBtn"));
    m_starsBtn->setCheckable(true);
    m_starsBtn->setToolTip(tr("Sterne-Detection an/aus (Strg+Shift+S)"));
    m_toolVisActions[QStringLiteral("stars")] = { m_toolBar->addWidget(m_starsBtn) }; // Phase 9 AG4

    // Phase 12 AG6: Bilddatei-Fenster — Icon 📁, Toggle in der linken Gruppe, Strg+F
    m_filePanelBtn = new QPushButton(QStringLiteral("\U0001F4C1"), m_toolBar);
    m_filePanelBtn->setObjectName(QStringLiteral("filePanelBtn"));
    m_filePanelBtn->setCheckable(true);
    m_filePanelBtn->setToolTip(tr("Bilddatei-Fenster an/aus (Strg+F)"));
    // Phase 12 AG6: Sichtbarkeit des Toggle-Buttons über Sektion „Werkzeugleiste“ steuerbar
    m_toolVisActions[QStringLiteral("filePanel")] = { m_toolBar->addWidget(m_filePanelBtn) };

    // Zentriert: Bildwechsel < > (Funktion in AG3)
    auto *leftStretch = new QWidget(m_toolBar);
    leftStretch->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_toolBar->addWidget(leftStretch);
    m_prevBtn = new QPushButton(QStringLiteral("<"), m_toolBar);
    m_prevBtn->setObjectName(QStringLiteral("prevBtn"));
    m_prevBtn->setToolTip(tr("Vorheriges Bild im Arbeitsverzeichnis (%1)")
                              .arg(QKeySequence(Qt::Key_Left).toString(QKeySequence::NativeText)));
    QAction *prevAction = m_toolBar->addWidget(m_prevBtn);
    // User-Entscheid 2026-12-27 (Phase 12): Shortcut Pfeiltaste links für <
    prevAction->setShortcut(QKeySequence(Qt::Key_Left));
    m_nextBtn = new QPushButton(QStringLiteral(">"), m_toolBar);
    m_nextBtn->setObjectName(QStringLiteral("nextBtn"));
    m_nextBtn->setToolTip(tr("Nächstes Bild im Arbeitsverzeichnis (%1)")
                              .arg(QKeySequence(Qt::Key_Right).toString(QKeySequence::NativeText)));
    QAction *nextAction = m_toolBar->addWidget(m_nextBtn);
    // User-Entscheid 2026-12-27 (Phase 12): Shortcut Pfeiltaste rechts für >
    nextAction->setShortcut(QKeySequence(Qt::Key_Right));
    // User-Entscheid 2026-12-24: Steuerbuttons etwas größer und hervorgehoben (fett)
    for (QPushButton *navBtn : { m_prevBtn, m_nextBtn }) {
        QFont navFont = navBtn->font();
        navFont.setBold(true);
        navFont.setPointSize(navFont.pointSize() + 2);
        navBtn->setFont(navFont);
        navBtn->setMinimumSize(32, 28);
    }
    m_toolVisActions[QStringLiteral("imageNav")] = { prevAction, nextAction }; // Phase 9 AG4: < und > gemeinsam
    auto *rightStretch = new QWidget(m_toolBar);
    rightStretch->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_toolBar->addWidget(rightStretch);

    // Werkzeugmenü (AG4: reiner Platzhalter ohne Popup, User-Entscheid 2026-12-19)
    // Grid-Vorschlag Rev 2: rechte Seite, gespiegelt links direkt neben die Anzeige-Kurzinfo
    m_toolsMenuBtn = new QPushButton(QStringLiteral("🖌"), m_toolBar);
    m_toolsMenuBtn->setObjectName(QStringLiteral("toolsMenuBtn"));
    m_toolsMenuBtn->setToolTip(tr("Werkzeugmenü"));
    m_toolVisActions[QStringLiteral("toolsMenu")] = { m_toolBar->addWidget(m_toolsMenuBtn) }; // Phase 9 AG4

    // User-Entscheid 2026-12-24: fester Abstand zwischen Werkzeugmenü-Button
    // und Anzeige-Kurzinfo
    auto *menuInfoGap = new QWidget(m_toolBar);
    menuInfoGap->setObjectName(QStringLiteral("menuInfoGap"));
    menuInfoGap->setFixedWidth(8);
    m_toolBar->addWidget(menuInfoGap);

    // Phase 10 AG5: HQ-Status-Badge — zeigt den HQ-Status der GELADENEN Datei
    // (Float >16 Bit), nicht den Einstellungswert. Read-only, keine Aktion.
    // Phase 18 AG4 Layout (drei verschachtelte Grids, keine sichtbaren Linien,
    // keine Beschriftung):
    //   infoStack (HBox): links grid2, rechts Pixelinfo Mauszeiger
    //   grid2 (1 Spalte × 2 Zeilen): Zeile 1 = HQ Mode, Zeile 2 = grid1
    //   grid1 (2 Spalten × 2 Zeilen): (Sp1,Zl1) leer, (Sp2,Zl1) = Auflösung,
    //                                  (Sp1,Zl2) = Farbmodell, (Sp2,Zl2) = Bildpunktformat
    auto *infoStack = new QWidget(m_toolBar);
    infoStack->setObjectName(QStringLiteral("infoStack"));
    auto *infoHBox = new QHBoxLayout(infoStack); // ersetzt grid3 (2 Spalten × 1 Zeile)
    infoHBox->setContentsMargins(0, 0, 0, 0);
    infoHBox->setSpacing(4);
    // Phase 18 AG4: infoStack auf minimale Größe — nicht dehnen
    infoStack->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    auto *grid2Widget = new QWidget(infoStack);
    auto *grid2 = new QGridLayout(grid2Widget);
    grid2->setContentsMargins(0, 0, 0, 0);
    grid2->setSpacing(0);
    // Phase 18 AG4: grid2 auf minimale Größe bringen — nicht dehnen, damit die
    // Breite von grid1 (Farbmodell-Spalte fix 39 px) bestimmt wird, nicht von HQ.
    grid2Widget->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    grid2->setSizeConstraint(QLayout::SetMinimumSize);
    grid2->setColumnStretch(0, 0);
    auto *grid1Widget = new QWidget(grid2Widget);
    auto *grid1 = new QGridLayout(grid1Widget);
    grid1->setContentsMargins(0, 0, 0, 0);
    grid1->setSpacing(2);
    // Phase 18 AG4: Spalte 1 (Farbmodell) exakt auf maximalen Inhalt fixieren,
    // Spalte 2 (Auflösung/Bildpunktformat) dehnbar — sonst zieht Qt bei Stretch 0
    // beide Spalten auf die Breite der breitesten Spalte.
    grid1->setColumnStretch(0,1); // Farbmodell: keine Dehnung
    grid1->setColumnStretch(1,3); // Auflösung/Bildpunktformat: nimmt Mehrplatz
    m_hqBadge = new QLabel(QStringLiteral("HQ"), grid2Widget);
    m_hqBadge->setObjectName(QStringLiteral("hqBadge"));
    m_hqBadge->setAlignment(Qt::AlignLeft | Qt::AlignVCenter); // im grid2 linksbündig
    m_hqBadge->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred); // nicht expandieren
    QFont smallFont;
    smallFont.setPointSize(8);
    m_resolutionLabel = new QLabel(grid1Widget);
    m_resolutionLabel->setObjectName(QStringLiteral("resolutionLabel"));
    m_resolutionLabel->setFont(smallFont);
    m_resolutionLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter); // (Sp2, Zl1)
    m_pixelFormatLabel = new QLabel(grid1Widget);
    m_pixelFormatLabel->setObjectName(QStringLiteral("pixelFormatLabel"));
    m_pixelFormatLabel->setFont(smallFont);
    m_pixelFormatLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter); // (Sp2, Zl2)
    m_colorModelLabel = new QLabel(grid1Widget);
    m_colorModelLabel->setObjectName(QStringLiteral("colorModelLabel"));
    m_colorModelLabel->setFont(smallFont);
    m_colorModelLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);   // (Sp1, Zl2)
    // Phase 18 AG4: Spalte 1 (Farbmodell) auf maximalen Inhalt anpassen —
    // breit genug für das längste Farbmodell (MONO, RGB, RGBA, CMYK, LAB, YCbCr).
    {
        const QFontMetrics fm(smallFont);
        int maxW = 0;
        for (const char *m : {"MONO", "RGB", "RGBA", "CMYK", "LAB", "YCbCr"})
            maxW = std::max(maxW, fm.horizontalAdvance(QLatin1String(m)));
        m_colorModelLabel->setMinimumWidth(maxW + 4);
        grid1->setColumnMinimumWidth(0, maxW + 4); // direkt auf die Spalte
    }
    // Phase 7: Pixelanzeige — Pixelinformation unterm Mauszeiger (infoStack, rechts)
    m_pixelLabel = new QLabel(infoStack);
    m_pixelLabel->setObjectName(QStringLiteral("pixelLabel"));
    // User-Entscheid 2026-12-18: R/G/B übereinander (3 Zeilen), Schrift klein (8 pt)
    m_pixelLabel->setMinimumWidth(70);
    m_pixelLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_pixelLabel->setFont(smallFont);
    grid1->addWidget(m_resolutionLabel, 0, 1);   // grid1 (Sp2, Zl1): Auflösung z. B. 5112x4100
    grid1->addWidget(m_pixelFormatLabel, 1, 1);  // grid1 (Sp2, Zl2): Bildpunktformat z. B. 32 Bit Float
    grid1->addWidget(m_colorModelLabel, 1, 0);   // grid1 (Sp1, Zl2): Farbmodell
    // grid1 (Sp1, Zl1) bleibt leer
    grid2->addWidget(m_hqBadge, 0, 0);           // grid2 (Sp1, Zl1): HQ Mode
    grid2->addWidget(grid1Widget, 1, 0);         // grid2 (Sp1, Zl2): grid1
    infoHBox->addWidget(grid2Widget, /*stretch=*/0); // infoStack links: grid2
    infoHBox->addWidget(m_pixelLabel, /*stretch=*/0); // infoStack rechts: Pixelinfo Mauszeiger
    // Phase 18 AG4: Spacer VOR dem infoStack absorbiert den Toolbar-Überplatz und
    // schiebt den infoStack nach rechts (rechtsbündig), statt ihn zu dehnen.
    auto *infoSpacer = new QWidget(m_toolBar);
    infoSpacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_toolBar->addWidget(infoSpacer);
    m_pixelAction = m_toolBar->addWidget(infoStack); // Info-Stack in die Leiste (rechts)
    infoStack->show();
    updateHqBadge();
    // Sichtbarkeit explizit synchronisieren (CI macOS/Qt 6.12: Label war nach
    // show() hidden, obwohl Default an) — siehe setPixelValuesVisible.
    // Phase 18 AG4: m_pixelAction (Info-Stack) bleibt sichtbar, nur das
    // Pixel-Label im Grid wird geblendet.
    m_pixelLabel->setVisible(m_pixelValuesVisible);
    m_pixelAction->setVisible(true);
    // Phase 9 AG4: Pixelanzeige NICHT in der Werkzeugleiste-Sektion (redundant zu
    // Overlay → Messen); Sichtbarkeit läuft weiter über setPixelValuesVisible.

    // User-Entscheid 2026-12-24 (Korrektur): mehr Abstand zwischen Pixelanzeige
    // und rechtem Fensterrand — festes Leer-Widget HINTER der Pixelanzeige
    auto *rightEdgeGap = new QWidget(m_toolBar);
    rightEdgeGap->setObjectName(QStringLiteral("rightEdgeGap"));
    rightEdgeGap->setFixedWidth(16);
    m_toolBar->addWidget(rightEdgeGap);

    // Phase 8 AG2: Toggle-Buttons mit Zustand verknüpfen. Button-Klick persistiert
    // NICHT (User-Entscheid 2026-12-19), Shortcut/Menu persistiert (Default true).
    connect(m_autoStretchBtn, &QPushButton::toggled, this, [this](bool on) { setAutoStretch(on, /*persist=*/false); });
    connect(m_histogramBtn, &QPushButton::toggled, this, [this](bool on) { setHistogramBarVisible(on, /*persist=*/false); });
    connect(m_clippingBtn, &QPushButton::toggled, this, [this](bool on) { setClippingVisible(on, /*persist=*/false); });
    connect(m_starsBtn, &QPushButton::toggled, this, [this](bool on) { setStarsVisible(on); });
    connect(m_filePanelBtn, &QPushButton::toggled, this,
            [this](bool on) { setFilePanelVisible(on, /*persist=*/false); }); // Button nicht persistiert (User-Entscheid 2026-12-19)
    // Phase 15 AG4: Debayer-Toolbar-Toggle — nicht persistiert (analog andere Toggles)
    connect(m_debayerBtn, &QPushButton::toggled, this, [this](bool on) { setDebayerActive(on); });
    connect(m_prevBtn, &QPushButton::clicked, this, [this] { loadAdjacentImage(-1); });
    connect(m_nextBtn, &QPushButton::clicked, this, [this] { loadAdjacentImage(+1); });
    // Phase 12 (User-Entscheid 2026-12-27): Shortcuts ← / → feuern die Toolbar-Actions
    // (QPushButton im QToolBar feuert bei Shortcut nicht „clicked“, nur die Action)
    connect(prevAction, &QAction::triggered, this, [this] { loadAdjacentImage(-1); });
    connect(nextAction, &QAction::triggered, this, [this] { loadAdjacentImage(+1); });

    // Initialer Zustand: Default aus Overlay-Einstellungen (nicht persistiert in Toolbar)
    m_autoStretchBtn->setChecked(m_autoStretch);
    m_histogramBtn->setChecked(m_histogramVisible);
    m_clippingBtn->setChecked(m_clippingVisible);
    m_starsBtn->setChecked(false); // Sterne-Detection: immer aus beim Start
    m_filePanelBtn->setChecked(m_filePanelVisible); // Phase 12 AG6: Startwert aus persistierter Einstellung

    // Phase 15 (Grundsatzentscheidung 2026-12-29): ALLE Toggle-Buttons in derselben
    // Größe — Autostretch (A), Debayer (B), Histogramm (H), Clipping (●),
    // Star Detection (★), DateinamenMenü (📁); Emoji-Icons dürfen nicht größer zeichnen.
    {
        QSize toggleSize = m_autoStretchBtn->sizeHint();
        for (const QPushButton *b : { m_debayerBtn, m_histogramBtn, m_clippingBtn, m_starsBtn, m_filePanelBtn })
            toggleSize = toggleSize.expandedTo(b->sizeHint());
        for (QPushButton *b : { m_autoStretchBtn, m_debayerBtn, m_histogramBtn, m_clippingBtn, m_starsBtn, m_filePanelBtn })
            b->setFixedSize(toggleSize);
    }

    // Phase 9 AG4: persistierte Sichtbarkeit der Toolbar-Buttons anwenden
    // (Default alle sichtbar; Checkboxen aus Einstellungen → Allgemein → Werkzeugleiste)
    for (auto it = m_toolVisChecks.begin(); it != m_toolVisChecks.end(); ++it)
        applyToolbarVisibility(it.key(), it.value()->isChecked());
}

void MainWindow::setupHistogramBar()
{
    // Phase 6 AG2: Histogramm-Leiste zwischen Bildanzeige und Werkzeugleiste
    // (im zentralen Layout verankert). Kein Overlay im Bild: Overlay-Modus aus.
    // Transparenter Hintergrund; das Bild liegt nicht hinter der Leiste.
    m_histogramBar->setBackgroundTransparent(true);
    m_histogramBar->setOverlayMode(false);
    m_histogramBar->setAutoFillBackground(false);
    m_histogramBar->setLogScale(m_histogramLog);
    m_histogramBar->setShowXLabels(m_histogramXLabels); // Phase 12: Helligkeitsstufen-Beschriftung (Default aus)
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

void MainWindow::setHistogramXLabels(bool on)
{
    // Phase 12 (User-Entscheid 2026-12-27): X-Achse der Histogramm-Leiste in
    // Helligkeitsstufen beschriften (10 Teilstriche, linear);
    // Default AUS, persistiert (overlay/histogramXLabels).
    m_histogramXLabels = on;
    QSettings settings;
    settings.setValue(QStringLiteral("overlay/histogramXLabels"), on);
    if (m_histogramXLabelsCheck && m_histogramXLabelsCheck->isChecked() != on) {
        const QSignalBlocker b(m_histogramXLabelsCheck);
        m_histogramXLabelsCheck->setChecked(on);
    }
    if (m_histogramBar)
        m_histogramBar->setShowXLabels(on);
    scheduleHistogramUpdate();
}

void MainWindow::updateHistogramBar()
{
    // Phase 6 AG2: Histogramm des aktuell angezeigten Bildes (gesamtes Bild,
    // unabhängig vom Zoom). Keine Kanalauswahl: je nach angezeigtem Bild
    // (RGB/Mono) bzw. Anzeige-Kanal (Strg+1–4) die jeweilige Darstellung.
    if (!m_histogramBar)
        return;
    if (!m_current || !m_histogramVisible) {
        m_histogramBar->hide();
        return;
    }
    // Phase 11: Histogramm des ANGEZEIGTEN Bildes — während MTF-Bearbeitung ist das
    // m_Process (Vorschau), sonst m_current.
    const QImage &img = (m_view && m_view->document()) ? m_view->document()->image()
                                                       : m_current->image();
    // Phase 10 AG8: FPx4 (HQ Mode) — Float-Pfad; Mono liegt als replizierter
    // Kanal vor und wird als eine Linie wie bei Grayscale dargestellt.
    const bool gray = img.format() == QImage::Format_Grayscale16
                      || img.format() == QImage::Format_Grayscale8
                      || Histogram::isReplicatedMono(img);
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
    m_histogramBar->setCombFilter(m_histogramCombWindow); // Phase 18 AG1: Kammfilter nur Anzeige
    // 2026-12-18: 16-Bit-Histogramm (65536 Bins) wählbar, sonst 256 Bins
    // 16-Bit-Bins liegen dynamisch, da vier 65536er-Kanäle den Windows-Stack überlasten würden.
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

void MainWindow::setHistogramCombFilter(int window)
{
    // Phase 18 AG1: Kammfilter (D-Medianfilter, Fenster 0/3/7) nur für die
    // Anzeige — Histogramm-Leiste und MTF-Funktionsfenster.
    m_histogramCombWindow = (window == 3 || window == 7) ? window : 0;
    QSettings settings;
    settings.setValue(QStringLiteral("overlay/histogramCombFilter"), m_histogramCombWindow); // persistiert (Querschnitt)
    if (m_histogramCombCombo) {
        const QSignalBlocker b(m_histogramCombCombo);
        m_histogramCombCombo->setCurrentIndex(m_histogramCombWindow == 3 ? 1 : (m_histogramCombWindow == 7 ? 2 : 0));
    }
    if (m_histogramBar)
        m_histogramBar->setCombFilter(m_histogramCombWindow);
    if (m_stretchDialog)
        m_stretchDialog->setCombFilter(m_histogramCombWindow);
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

    if (m_pixelLabel && m_toolBar) {
        // Phase 18 AG4: m_pixelLabel liegt im Info-Grid (rechte Spalte, oben) —
        // die Action auf dem Info-Stack bleibt in der Leiste, nur das Label
        // wird geblendet.
        if (m_pixelAction) {
            m_pixelAction->setVisible(true);
            if (auto *wa = qobject_cast<QWidgetAction *>(m_pixelAction))
                if (auto *w = wa->defaultWidget())
                    w->setVisible(true); // QToolBar kann Container sonst hidden lassen
        }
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

bool MainWindow::openFile(const QString &path, bool fromMcp, bool setRoot)
{
    // AG5: Rückfrage bei ungespeicherten Manipulationen vor dem Laden eines neuen Bildes.
    if (hasUnsavedChanges(m_current.get())) {
        const auto answer = QMessageBox::question(
            this, tr("Ungespeicherte Änderungen"),
            tr("Das aktuelle Bild hat ungespeicherte Änderungen. Verwerfen und neue Datei laden?"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes)
            return false;
    }

    return loadFileUnchecked(path, fromMcp, setRoot);
}

// Phase 15 (Grundsatzentscheidung 2026-12-29): Laden OHNE Dirty-Rückfrage —
// intern für das Neuladen der Datei beim Debayer-Toggle (die Rückfrage auf
// Verwerfen aller Änderungen erfolgt bereits in setDebayerActive).
// Phase 17 AG9: fromMcp=true → dirguard/lastRoot wird NICHT geschrieben (MCP
// darf nie QSettings ändern, Kernprinzip 13).
// 2027-01-01 (User-Entscheid 2027-01-01): setRoot=true nur für Menü Datei → Öffnen
// und CLI-Dateiargument — Klick im Bilddateifenster, < / >, Debayer-Neuladen und
// MCP-open setzen das Root NICHT (und persistieren lastRoot nicht).
bool MainWindow::loadFileUnchecked(const QString &path, bool fromMcp, bool setRoot)
{
    std::unique_ptr<ImageDocument> loaded;
    std::optional<SkyviewError> loadError;
    {
        // 2026-12-29: Busy-Cursor NUR um das Lesen — die Debayer-Rückfrage (QMessageBox)
        // und der ErrorDialog weiter unten sind modal und bedienbar, da darf der
        // Zeiger nicht „beschäftigt“ zeigen.
        BusyCursor busy; // Lesen: Anwender kann das Programm nicht bedienen
        try {
            loaded = ImageIO::load(path, m_hqMode); // Phase 10: HQ Mode an Loader durchreichen
        } catch (const SkyviewError &error) {
            loadError = error;
        } catch (const std::exception &error) {
            loadError = SkyviewError(QStringLiteral("MainWindow::openFile"),
                                     QString::fromUtf8(error.what()));
        }
    }
    if (!loaded) {
        ErrorDialog::show(this, *loadError);
        return false;
    }
    m_current = std::move(loaded);
    // Phase 18 AG4: Farbmodell der QUELLDATEI merken (vor Debayer/Autostretch) —
    // mit aktivem Debayer ist m_original bereits das debayerte RGB-Bild.
    // Zusätzlich als Metadaten-Key durchreichen (analog sourceBitDepth, Phase 10),
    // damit es z. B. im Metadaten-Dialog sichtbar ist.
    m_colorModel = colorModelOf(m_current->image());
    // HQ Mode (FPx4): Mono wird als RGBX32FPx4 mit repliziertem Kanal geladen —
    // isGrayscale() ist dann false, daher Replicated-Mono-Prüfung (Phase 10 AG8).
    if ((m_current->image().format() == QImage::Format_RGBX32FPx4
         || m_current->image().format() == QImage::Format_RGBA32FPx4)
        && Histogram::isReplicatedMono(m_current->image()))
        m_colorModel = QStringLiteral("MONO");
    {
        QMap<QString, QString> meta = m_current->metadata();
        meta.insert(QStringLiteral("sourceColorModel"), m_colorModel);
        m_current->setMetadata(meta);
    }

    // Phase 15 (Grundsatzentscheidung 2026-12-29): Debayering erfolgt beim Einlesen
    // auf m_original — Debayer aktiv → debayertes Bild in m_original speichern;
    // inaktiv → Rohbild. Kein History-Eintrag, kein Dirty-Flag.
    QImage baseImage = m_current->image();
    const bool debayerPossible = m_current->debayerInfo().possible;
    bool debayerThisLoad = m_debayerActive && debayerPossible;
    if (debayerThisLoad && m_debayerAsk) {
        // User-Rückfrage: Antwort „Nein" gilt nur für dieses eine Bild (nicht dauerhaft).
        const auto answer = QMessageBox::question(
            this, tr("Debayer"),
            tr("Das Bild ist debayer-fähig (Bayer-Rohdaten). Soll es debayert eingelesen werden?"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
        if (answer != QMessageBox::Yes)
            debayerThisLoad = false;
    }
    // 2026-12-29: Busy-Cursor ab hier (nach der Rückfrage) bis Bild + ggf. Histogramm
    // gezeichnet sind — deckt Debayern, Autostretch und Anzeige ab (ereignisgetrieben,
    // siehe eventFilter; Rückfrage/Fehler-Dialoge laufen mit normalem Cursor).
    startLoadBusyCursor();
    if (debayerThisLoad) {
        try {
            const auto algos = Debayer::algorithms();
            const Debayer::Algorithm algo = algos.value(m_debayerAlgorithm, Debayer::Algorithm::RCD);
            baseImage = Debayer::apply(baseImage, algo, effectiveDebayerPattern());
        } catch (const SkyviewError &error) {
            stopLoadBusyCursor(); // ErrorDialog ist modal bedienbar → normaler Cursor
            ErrorDialog::show(this, error);
            debayerThisLoad = false; // Fallback: Rohbild laden
            startLoadBusyCursor();
        }
    }

    // Phase 4 / Phase 10 AG6: unverändertes Ladeergebnis als ImageDocument merken
    // (m_original, nullptr = kein Bild) und Autostretch ggf. anwenden
    // (keine Manipulation, kein Dirty-Flag).
    // Phase 11 AG2: neues Bild -> History leer (OriginalDocument-Ctor), unverändertes Ladeergebnis.
    // Phase 15: m_original hält das (ggf. debayered) Ursprungsbild — Debayer ist
    // fundamentaler Eingriff auf die Bilddaten, nicht Teil der Historie.
    m_original = std::make_unique<OriginalDocument>(baseImage, m_current->metadata(),
                                                    m_current->sourcePath(), m_current->format());
    m_current->setImage(baseImage);
    if (m_autoStretch)
        m_current->setImage(autostretchedImage());
    m_view->setOriginalImage(m_original->image()); // Clipping-Overlay wertet das Original aus (2026-12-17)
    m_view->setDocument(m_current.get());
    updateHqBadge(); // Phase 10 AG5: HQ-Status der geladenen Datei anzeigen
    updateColorModelLabel(); // Phase 18 AG4: Farbmodell in der Kurzinfo aktualisieren
    updateDebayerButtonState(); // Phase 15 AG4: Debayer-Button ausgrauen, wenn nicht möglich
    updateWindowTitle();
    // AG4: Arbeitsverzeichnis = Verzeichnis der geöffneten Datei.
    // Phase 17 AG9 (User-Entscheid 2026-12-30): Datei/Öffnen setzt Root- UND
    // Arbeitsverzeichnis = Verzeichnis der geöffneten Datei (nur User, DirGuard).
    // 2027-01-01 (User-Entscheid 2027-01-01): Das gilt NUR für Menü Datei → Öffnen
    // und CLI-Dateiargument (setRoot=true). Klick im Bilddateifenster, Bildwechsel
    // < / >, Debayer-Neuladen und MCP-open (setRoot=false) ändern weder Root noch
    // Arbeitsverzeichnis noch dirguard/lastRoot.
    // Phase 12 (Ergänzung 2026-12-29): Beim Wechsel werden alle Markierungen demarkiert.
    if (setRoot) {
        const QString newDir = QFileInfo(path).absolutePath();
        const DirCheck rootChk = dirguard::checkSetRoot(Actor::User, newDir);
        if (rootChk.ok) {
            if (m_filePanel && newDir != m_workingDir)
                m_filePanel->clearSelection();
            m_rootDir = newDir;
            m_workingDir = newDir;
            if (!fromMcp) { // harte Regel: MCP ändert nie persistierte Einstellungen
                QSettings settings;
                settings.setValue(QStringLiteral("dirguard/lastRoot"), newDir);
            }
        }
    }
    refreshFilePanel(); // Phase 12 AG6: Bilddatei-Fenster aktualisieren (Liste + Markierung)
    // 2026-12-29: Histogramm-Paint erst ab jetzt als „gezeichnet" werten (sonst würde ein
    // früheres Paint der Leiste mit altem Stand den Lade-Busy-Cursor vorzeitig beenden).
    m_loadHistArmed = m_histogramVisible;
    scheduleHistogramUpdate(); // Phase 6 AG2: Aktualisierung bei Bildwechsel
    // Phase 18 AG3: offener Metadaten-Dialog nach Bildwechsel aktualisieren
    // (loadFileUnchecked ruft nicht refreshView — daher hier direkt).
    if (m_metadataDialog)
        m_metadataDialog->setDocument(m_current.get(), m_workingDir);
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

QStringList MainWindow::dirNamesInWorkingDir() const
{
    // Unterverzeichnisse des Arbeitsverzeichnisses für die Anzeige im Bilddateifenster
    // (Verzeichnisse werden dort aufgelistet, sind aber nicht ladbar/markierbar).
    QDir dir(m_workingDir);
    return dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
}

void MainWindow::loadAdjacentImage(int direction)
{
    // Phase 8 AG3: Bildwechsel < / > im Arbeitsverzeichnis mit Wrap-Around
    // (User-Entscheid 2026-12-19). Dirty-Flag-Rückfrage + Busy-Cursor in openFile.
    if (m_workingDir.isEmpty() || !m_current)
        return;
    const QStringList files = imageFilesInWorkingDir();
    if (files.isEmpty())
        return;
    const QString current = QFileInfo(m_current->sourcePath()).fileName();
    int index = files.indexOf(current);
    if (index < 0)
        index = 0;
    // Wrap-Around: am Ende wieder zum Anfang, am Anfang zum Ende
    index = (index + direction + files.size()) % files.size();
    openFile(QDir(m_workingDir).absoluteFilePath(files.at(index)));
}

void MainWindow::setFilePanelVisible(bool on, bool persist)
{
    // Phase 12 AG6 (User-Entscheid 2026-12-27): Nur die Menü-Checkbox persistiert
    // (persist=true) und spiegelt sich im Toolbar-Button. Button-Klick und Shortcut
    // (persist=false) gelten nur für die Sitzung und ändern die Menü-Checkbox NICHT.
    m_filePanelVisible = on;
    if (persist)
        QSettings().setValue(QStringLiteral("filepanel/visible"), on); // persistierte Checkbox in Sektion „Bilddateien“
    if (m_filePanel)
        m_filePanel->setVisible(on);
    if (persist && m_filePanelCheck) { // Menü-Checkbox nur bei persistierter Änderung spiegeln
        const QSignalBlocker b(m_filePanelCheck);
        m_filePanelCheck->setChecked(on);
    }
    if (m_filePanelBtn) {
        const QSignalBlocker b(m_filePanelBtn);
        m_filePanelBtn->setChecked(on);
    }
}

void MainWindow::setFilePanelWidth(int px, bool persist)
{
    // Phase 12 AG6: Breite des Bilddatei-Fensters in X (Splitter); Vorgabe beim
    // Öffnen wird persistiert (filepanel/width) und über die Spinbox in
    // Einstellungen → Allgemein → Sektion „Bilddateien“ geändert.
    m_filePanelWidth = qBound(120, px, 480);
    if (persist) {
        // Nur die Änderung über die Spinbox (Menü) persistiert die Vorgabe
        QSettings().setValue(QStringLiteral("filepanel/width"), m_filePanelWidth);
        if (m_filePanelWidthSpin) {
            const QSignalBlocker b(m_filePanelWidthSpin);
            m_filePanelWidthSpin->setValue(m_filePanelWidth);
        }
    }
    // persist=false (Splitter-Ziehen per Maus): nur Laufzeit, weder QSettings
    // noch die Vorgabe-Spinbox in „Bilddateien“ werden geändert (User-Entscheid 2026-12-27)
    if (m_splitter && m_filePanel && m_filePanel->isVisible())
        m_splitter->setSizes({ qMax(1, m_splitter->width() - m_filePanelWidth), m_filePanelWidth });
}

void MainWindow::refreshFilePanel()
{
    // Phase 12 AG6: Liste = Bilddateien + Unterverzeichnisse im Arbeitsverzeichnis;
    // Markierung = aktuell angezeigtes Bild (synchron zu < / > über openFile).
    if (!m_filePanel)
        return;
    const QString current = m_current ? QFileInfo(m_current->sourcePath()).fileName() : QString();
    // Phase 17 AG9: „.."-Eintrag nur anzeigen, wenn das Arbeitsverzeichnis NICHT
    // das Root ist (im Root wird „.." nicht angezeigt).
    const bool showUp = !m_rootDir.isEmpty() && !m_workingDir.isEmpty()
                        && QDir(m_workingDir).canonicalPath() != QDir(m_rootDir).canonicalPath();
    // Dateien + Unterverzeichnisse des Arbeitsverzeichnisses anzeigen
    m_filePanel->refresh(imageFilesInWorkingDir(), current, dirNamesInWorkingDir(), showUp);
}

void MainWindow::chooseRootDirectory()
{
    // Phase 17 AG9: Button im Bilddateifenster wählt das ROOT-Arbeitsverzeichnis
    // (User-only, ersetzt den früheren Arbeitsverzeichnis-Dialog komplett) —
    // Ordner-Dialog (Directory-Modus; im Dialog kann per rechter Maustaste ein
    // neues Verzeichnis angelegt werden). Root wird gesetzt UND Arbeitsverzeichnis
    // = Root; das MCP-Tool darf Root nie setzen (DirGuard::checkSetRoot).
    const QString startDir = m_rootDir.isEmpty() ? (m_workingDir.isEmpty() ? QDir::homePath() : m_workingDir)
                                                : m_rootDir;
    // Phase 17 AG9 (Ergänzung): Bilddateien sollen im Auswahldialog SICHTBAR,
    // aber deaktiviert (ausgegraut) sein. QFileDialog::ShowDirsOnly blendet die
    // Dateien im Directory-Modus komplett aus (nicht ausgegraut) — daher ein
    // Proxy-Modell, das Nicht-Verzeichnisse deaktiviert (verifiziert gegen Qt 6).
    // Namensfilter: nur Bilddateien werden als deaktivierte Einträge gelistet.
    QFileDialog dlg(this, tr("Root-Verzeichnis wählen"), startDir);
    dlg.setObjectName(QStringLiteral("rootDirDialog"));
    dlg.setFileMode(QFileDialog::Directory);
    dlg.setOption(QFileDialog::DontUseNativeDialog, true); // nativ: keine Datei-Anzeige im Directory-Modus
    dlg.setProxyModel(new GreyFilesProxyModel(&dlg));         // Dateien ausgegraut, Ordner wählbar
    QStringList filters;
    for (const QString &ext : ImageIO::supportedExtensions())
        filters << QStringLiteral("*.") + ext;
    dlg.setNameFilters(filters);
    if (dlg.exec() != QDialog::Accepted)
        return; // abgebrochen: nichts tun
    const QString dir = dlg.selectedFiles().value(0, dlg.directory().absolutePath());
    if (dir.isEmpty() || dir == m_rootDir)
        return; // unverändert: nichts tun
    setRootDirectory(dir);
}

void MainWindow::setRootDirectory(const QString &dir)
{
    // Phase 17 AG9: Root setzen — ausschließlich User (GUI), nie MCP.
    // Zentrale Prüfung über DirGuard; bei Erfolg Root = Arbeitsverzeichnis.
    const DirCheck chk = dirguard::checkSetRoot(Actor::User, dir);
    if (!chk.ok)
        return;
    if (m_filePanel && dir != m_workingDir)
        m_filePanel->clearSelection();
    m_rootDir = dir;
    m_workingDir = dir;
    {
        QSettings settings; // User-Vorgabe: letzte Session persistieren ("."-Default)
        settings.setValue(QStringLiteral("dirguard/lastRoot"), dir);
    }
    refreshFilePanel();
}

void MainWindow::setWorkingDirectory(const QString &dir)
{
    // Arbeitsverzeichnis wechseln (User, z. B. Doppelklick/„.." im Bilddateifenster):
    // alle Markierungen demarkieren und Liste des neuen Verzeichnisses laden.
    // Regel (DirGuard): Ziel muss gleich oder unterhalb des Root liegen.
    // Bootstrap: ohne Root wird das erste Verzeichnis Root (wie Datei → Öffnen).
    if (dir == m_workingDir)
        return;
    if (m_rootDir.isEmpty()) {
        setRootDirectory(dir);
        return;
    }
    const DirCheck chk = dirguard::checkSetWorkingDir(Actor::User, m_rootDir, dir);
    if (!chk.ok)
        return; // außerhalb des Root → abgelehnt
    if (m_filePanel)
        m_filePanel->clearSelection();
    m_workingDir = chk.canonicalPath;
    refreshFilePanel();
}

bool MainWindow::setWorkingDirectoryMcp(const QString &relPath)
{
    // Phase 17 AG9: MCP-Tool skyview_set_working_dir — nur relativer Pfad, aufgelöst
    // gegen das Arbeitsverzeichnis; Ziel muss innerhalb des Root liegen (DirGuard).
    // Root selbst darf per MCP nie gesetzt werden (kein eigener Root-Pfad hier).
    const DirCheck chk = dirguard::checkPathAccess(Actor::Mcp, m_rootDir, m_workingDir, relPath);
    if (!chk.ok)
        return false;
    const DirCheck wd = dirguard::checkSetWorkingDir(Actor::Mcp, m_rootDir, chk.canonicalPath);
    if (!wd.ok)
        return false;
    if (m_filePanel)
        m_filePanel->clearSelection();
    m_workingDir = wd.canonicalPath;
    refreshFilePanel();
    return true;
}

void MainWindow::applyDirDefaultAtStartup()
{
    // Phase 17 AG9 + Ergänzung 2027-01-01 (Verzeichnisregeln, User-Entscheid
    // 2027-01-01): persistiertes Standard-Verzeichnis (Einstellungen → Allgemein
    // → Bilddateien, dirguard/defaultDir): leer = keine Auswahl (keine Aktivität
    // ohne MCP-Prompt), "." = Root-Verzeichnis der letzten Sitzung dieser Instanz
    // (dirguard/lastRoot), sonst direkter Pfad. Auflösung jeweils als Root UND
    // Arbeitsverzeichnis. Fallback 2027-01-01: „.“ ohne gespeicherte letzte
    // Sitzung oder ein nicht mehr existierender Pfad wird wie „leer“ behandelt
    // (Root/Arbeitsverzeichnis bleiben leer).
    QSettings settings;
    const QString def = settings.value(QStringLiteral("dirguard/defaultDir"), QString()).toString().trimmed();
    QString dir;
    if (def == QLatin1String("."))
        dir = settings.value(QStringLiteral("dirguard/lastRoot"), QString()).toString();
    else if (!def.isEmpty())
        dir = def;
    if (!dir.isEmpty() && !QDir(dir).exists())
        dir.clear(); // extern gelöscht/umbenannt → wie „leer“
    if (!dir.isEmpty())
        setRootDirectory(dir);
}

void MainWindow::promptStandardDirAtStartup(bool mcpActive)
{
    // 2027-01-01 (Verzeichnisregeln, User-Entscheid 2027-01-01): Startverhalten —
    // ist das Standard-Verzeichnis leer UND der MCP-Server aktiv (User-Start mit
    // aktiver Checkbox oder Start durch MCP-Client per --mcp/stdio bzw. http),
    // wird der User aufgefordert, das Standard-Verzeichnis zu setzen (Hinweis:
    // MCP-Server aktiv), und der Dialog zum Setzen des Standard-Verzeichnisses
    // öffnet sich (derselbe Verzeichnisauswahldialog wie neben dem Feld unter
    // Einstellungen → Allgemein → Bilddateien). Bis dahin bleiben sämtliche
    // Datei-/Verzeichnisaktionen des MCP unterdrückt (DirGuard: root_not_set).
    if (!mcpActive || !m_rootDir.isEmpty())
        return; // nur bei leerem Standard-Verzeichnis + aktivem MCP; GUI selbst bleibt bedienbar
    QTimer::singleShot(0, this, [this] {
        QMessageBox::information(
            this, tr("Standard-Verzeichnis setzen"),
            tr("Das Standard-Verzeichnis ist nicht gesetzt, aber der MCP-Server ist aktiv.\n"
               "Bitte wählen Sie jetzt ein Standard-Verzeichnis — es wird als Root- und "
               "Arbeitsverzeichnis übernommen und persistiert."));
        const QString startDir = (m_dirDefaultEdit && !m_dirDefaultEdit->text().isEmpty())
                                     ? m_dirDefaultEdit->text()
                                     : QDir::homePath();
        const QString dir = QFileDialog::getExistingDirectory(this, tr("Standard-Verzeichnis wählen"), startDir);
        if (dir.isEmpty())
            return; // abgebrochen: Root bleibt leer, MCP-Datei-/Verzeichnisaktionen bleiben unterdrückt
        if (m_dirDefaultEdit)
            m_dirDefaultEdit->setText(dir);
        {
            QSettings settings; // User-Aktion: Standard-Verzeichnis persistieren (MCP-Sperre unberührt)
            settings.setValue(QStringLiteral("dirguard/defaultDir"), dir);
        }
        setRootDirectory(dir); // User setzt Root = Arbeitsverzeichnis
    });
}

void MainWindow::deleteSingleFile(const QString &fileName)
{
    // Ergänzung 2026-12-29 (Kontextmenü „Löschen…“): Einzeldatei unter dem Cursor
    // nach Rückfrage löschen.
    if (!m_filePanel || fileName.isEmpty())
        return;
    const auto answer = QMessageBox::question(
        this, tr("Bilddatei löschen"),
        tr("Bilddatei „%1“ wirklich löschen?").arg(fileName),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;
    BusyCursor busy; // Busy-Cursor während des Löschvorgangs (Querschnitt roadmap.md)
    FilePanelWidget::removeFiles(m_workingDir, { fileName });
    m_filePanel->deselectFile(fileName);
    refreshFilePanel(); // Liste aktualisieren
}

void MainWindow::moveSingleFile(const QString &fileName)
{
    // Ergänzung 2026-12-29 (Kontextmenü „Verschieben…“): Einzeldatei unter dem Cursor
    // in den gewählten Zielordner verschieben (Dialog wie bei Strg+V).
    if (!m_filePanel || fileName.isEmpty())
        return;
    const QString target =
        QFileDialog::getExistingDirectory(this, tr("Zielordner für markierte Bilddateien wählen"),
                                          m_workingDir);
    if (target.isEmpty())
        return; // abgebrochen: nichts tun
    BusyCursor busy; // Busy-Cursor während des Verschiebevorgangs (Querschnitt roadmap.md)
    if (FilePanelWidget::moveFiles(m_workingDir, target, { fileName }) > 0) {
        m_filePanel->deselectFile(fileName);
        refreshFilePanel(); // Liste aktualisieren
    }
}

void MainWindow::toggleCurrentFileSelected()
{
    // Phase 12 AG3 + Korrektur 2026-12-29: Strg+M toggelt die Markierung des
    // Dateinamens unter dem Marker in der Bilddateiliste (CurrentItem) —
    // nicht zwingend des aktuell angezeigten Bildes.
    if (!m_filePanel)
        return;
    m_filePanel->toggleCurrentFileSelected();
}

void MainWindow::deleteSelectedFiles()
{
    // Phase 12 AG4: markierte Bilddateien nach Rückfrage löschen (Entf / Lösch-Button).
    if (!m_filePanel)
        return;
    const QStringList selected = m_filePanel->selectedFiles();
    if (selected.isEmpty()) {
        // User-Entscheid 2026-12-28: kurzer Hinweis, nichts weiter tun
        QMessageBox::information(this, tr("Keine Datei markiert"),
                                 tr("Es sind keine Bilddateien markiert."));
        return;
    }
    // Rückfrage mit Anzahl und Namen der markierten Dateien; positive Bestätigung erforderlich
    const auto answer = QMessageBox::question(
        this, tr("Bilddateien löschen"),
        tr("%n Bilddatei(en) wirklich löschen?\n\n%1", nullptr, selected.size())
            .arg(selected.join(QStringLiteral("\n"))),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;
    BusyCursor busy; // Busy-Cursor während des Löschvorgangs (Querschnitt roadmap.md)
    FilePanelWidget::removeFiles(m_workingDir, selected);
    for (const QString &name : selected)
        m_filePanel->deselectFile(name);
    refreshFilePanel(); // Liste aktualisieren
}

void MainWindow::moveSelectedFiles()
{
    // Phase 12 AG5: markierte Bilddateien in den gewählten Zielordner verschieben
    // (Strg+V / Verschiebe-Button).
    if (!m_filePanel)
        return;
    const QStringList selected = m_filePanel->selectedFiles();
    if (selected.isEmpty()) {
        // User-Entscheid 2026-12-28: kurzer Hinweis, nichts weiter tun
        QMessageBox::information(this, tr("Keine Datei markiert"),
                                 tr("Es sind keine Bilddateien markiert."));
        return;
    }
    // Dialog zur Wahl des Zielordners (Directory-Modus); im Dialog kann per rechter
    // Maustaste (Kontextmenü) ein neues Verzeichnis angelegt werden.
    const QString target =
        QFileDialog::getExistingDirectory(this, tr("Zielordner für markierte Bilddateien wählen"),
                                          m_workingDir);
    if (target.isEmpty())
        return; // abgebrochen: nichts tun
    BusyCursor busy; // Busy-Cursor während des Verschiebevorgangs (Querschnitt roadmap.md)
    const int moved = FilePanelWidget::moveFiles(m_workingDir, target, selected);
    if (moved > 0) {
        for (const QString &name : selected)
            m_filePanel->deselectFile(name);
        refreshFilePanel(); // Liste aktualisieren
    }
}

void MainWindow::refreshView()
{
    // Zoom bleibt erhalten, solange sich die Bildgröße nicht ändert
    // (Roadmap Phase 4: während der MTF-Bearbeitung gewählter Zoom bleibt).
    if (m_current && m_view->document() && m_view->documentSize() == m_current->image().size())
        m_view->refreshContent(); // gleiche Bildgröße: nur neu zeichnen, Zoom bleibt
    else
        m_view->setDocument(m_current.get());
    scheduleHistogramUpdate(); // Phase 6 AG2: Aktualisierung bei Stretch-Vorschau
    // Phase 18 AG3: offener Metadaten-Dialog bei Bildwechsel aktualisieren
    if (m_metadataDialog)
        m_metadataDialog->setDocument(m_current.get(), m_workingDir);
}

void MainWindow::applyManualStretch(const MtfStretch::Parameters &p, int channelMask)
{
    // Live-Vorschau: MTF auf das aktuelle Arbeitsbild der MTF-Sitzung anwenden
    // (mission.md Kernprinzip 1: temporär, erst OK setzt das Dirty-Flag).
    // channelMask: ausgewählte Farbbutton-Kanäle (konzept §5, verkettet).
    if (!m_current || !m_Process)
        return;
    BusyCursor busy; // Busy-Cursor auch während MTF-Berechnung im Funktionsfenster (Querschnitt)
    try {
        // Phase 11 AG4: Vorschau landet in m_Process (Basis m_mtfBase) und wird
        // im Bild-Fenster angezeigt; m_current bleibt unverändert (kein Dirty-Flag).
        m_Process->setImage(MtfStretch::applyToImage(m_mtfBase, p, channelMask));
    } catch (const SkyviewError &error) {
        ErrorDialog::show(this, error);
        // Histogramm trotzdem synchron halten (zeigt das aktuell angezeigte Bild)
        if (m_stretchDialog)
            m_stretchDialog->setPreviewImage(m_Process->image());
        return;
    }
    m_view->replaceDocument(m_Process.get());
    scheduleHistogramUpdate(); // Phase 11: Histogramm-Leiste folgt der Vorschau (m_Process)
    if (m_stretchDialog) // Phase 5: Histogramm des Preview-Bildes aktualisieren
        m_stretchDialog->setPreviewImage(m_Process->image());
}

void MainWindow::applyIterativeStretch(const MtfStretch::Parameters &p, int channelMask)
{
    // „Anwenden" (Roadmap Phase 4): Streckung kumulativ auf das Arbeitsbild
    // anwenden — Basis für weitere iterative Runden und die Vorschau.
    if (!m_current || !m_Process)
        return;
    BusyCursor busy; // Busy-Cursor auch während MTF-Berechnung im Funktionsfenster (Querschnitt)
    try {
        // Phase 11 AG2/AG4: „Anwenden" kumuliert auf der Sitzungs-Basis und hängt
        // einen History-Eintrag an; m_Process ist die Vorschau, m_current bleibt
        // bis OK unverändert.
        m_Process->setImage(MtfStretch::applyToImage(m_mtfBase, p, channelMask));
        m_mtfBase = m_Process->image();
        m_iterativeApplied = true;
        m_paramsDirty = false; // Phase 12 AG2: nach „Anwenden" ist der Stand sauber
        recordAutostretchIfNeeded(); // Phase 11: Autostretch vor MTF-Eintrag in die History
        if (m_original)
            m_original->append(Manipulation{Manipulation::Type::MtfStretch, p, channelMask});
    } catch (const SkyviewError &error) {
        ErrorDialog::show(this, error);
        if (m_stretchDialog)
            m_stretchDialog->setPreviewImage(m_Process->image());
        return;
    }
    m_view->replaceDocument(m_Process.get());
    scheduleHistogramUpdate(); // Phase 11: Histogramm-Leiste folgt der Vorschau (m_Process)
    if (m_stretchDialog) // Phase 5: Histogramm des Preview-Bildes aktualisieren
        m_stretchDialog->setPreviewImage(m_Process->image());
}

void MainWindow::openStretchDialog()
{
    if (!m_current)
        return;
    // Basis der MTF-Sitzung: aktuell angezeigtes Bild (bei Autostretch das
    // gestreckte, sonst das Original).
    m_Process = std::make_unique<ImageDocument>(m_current->image(), m_current->metadata(),
                                                m_current->sourcePath(), m_current->format());
    // Phase 11: Sitzungs-Basis für die Vorschau + History-Stand für Rollback (AG2/AG4).
    m_mtfBase = m_current->image();
    m_historyAtDialogOpen = m_original ? m_original->history().size() : 0;
    m_autostretchRecorded = false;
    m_paramsDirty = false;
    m_iterativeApplied = false;
    // Nicht-modal (Roadmap Phase 4): Anzeigefenster bleibt bedienbar (Zoom,
    // Shortcutkeys), während das MTF-Fenster offen ist.
    // Startwerte voller Bereich ohne Clip (s=0, h=1, m=0,5) wie Siril;
    // Autostretch nutzt separat die perzentil-basierten Defaults.
    auto *dialog = new StretchDialog(StretchDialog::defaultParameters(), this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setHistogram16Bit(m_histogram16Bit); // 2026-12-18: 16-Bit-Histogramm übernehmen
    dialog->setCombFilter(m_histogramCombWindow); // Phase 18 AG1: Kammfilter-Fenster übernehmen
    m_stretchDialog = dialog;
    updateDebayerButtonState(); // Phase 15: Toggle während offener Manipulation sperren
    connect(dialog, &QDialog::destroyed, this, [this] { m_stretchDialog = nullptr; });
    // MTF-Fenster: 2,5-fache Breite der minimal durch die enthaltenen
    // Komponenten vorgegebenen Breite (Roadmap Phase 4).
    dialog->setMinimumWidth(qRound(dialog->minimumSizeHint().width() * 2.5));
    connect(dialog, &StretchDialog::parametersChanged, this, [this](double s, double m, double h, int mask) {
        m_paramsDirty = true; // Phase 12 AG2: für OK-Rückfrage merken
        applyManualStretch({s, m, h}, mask);
    });
    connect(dialog, &StretchDialog::applied, this, [this, dialog] {
        // kumulativ; Dialog resetet selbst
        applyIterativeStretch(dialog->parameters(), dialog->channelMask());
    });
    connect(dialog, &QDialog::accepted, this, [this, dialog] {
        // Phase 12 AG2 (User-Entscheid 2026-12-19, erweitert 2026-12-29): Wurden
        // Schieberegler/Eingaben verändert, aber nicht per „Anwenden" übernommen
        // (m_paramsDirty), und wird mit OK beendet -> Rückfrage, ob die noch
        // nicht angewendeten Änderungen jetzt angewendet werden sollen.
        // Gilt auch ohne vorheriges „Anwenden" (reine Vorschau-Änderung).
        if (m_paramsDirty) {
            // Parameter/Maske VOR der Rückfrage auslesen: die QMessageBox läuft als
            // eingebettete Eventloop — das Dialogfenster (WA_DeleteOnClose) kann
            // währenddessen gelöscht werden, der Pointer wäre danach dangling.
            const MtfStretch::Parameters p = dialog->parameters();
            const int mask = dialog->channelMask();
            const bool applyToo = QMessageBox::question(
                                      this, tr("Änderung anwenden?"),
                                      tr("Die aktuelle Schieberegler-Einstellung wurde noch nicht angewendet. Jetzt anwenden?"),
                                      QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
                                  == QMessageBox::Yes;
            if (applyToo)
                applyIterativeStretch(p, mask);
        }
        m_paramsDirty = false;
        // Phase 11 AG2/AG3: OK übernimmt — m_current wird deterministisch per Replay
        // (Original + History) neu erzeugt; Dirty-Flag, wenn History nicht leer.
        recordAutostretchIfNeeded(); // Autostretch auf gestreckter Basis -> History-Eintrag
        if (m_current && m_original) {
            m_current->setImage(m_original->replay());
            m_current->setDirty(!m_original->history().isEmpty());
        }
        m_iterativeApplied = false;
        if (m_current)
            m_view->replaceDocument(m_current.get());
        refreshView();
        m_stretchDialog = nullptr; // 2026-12-29: erst dann Toggle wieder freigeben (sonst bleibt er ausgegraut)
        updateDebayerButtonState(); // Phase 15: Manipulation beendet → Toggle freigeben
    });
    connect(dialog, &QDialog::rejected, this, [this] {
        // Phase 11 AG2: Abbrechen — m_current wurde während der Sitzung nicht
        // verändert; nur die History auf den Stand beim Öffnen zurücksetzen.
        if (m_original)
            m_original->truncateHistory(m_historyAtDialogOpen);
        m_iterativeApplied = false;
        if (m_current)
            m_view->replaceDocument(m_current.get());
        refreshView();
        m_stretchDialog = nullptr; // 2026-12-29: erst dann Toggle wieder freigeben
        updateDebayerButtonState(); // Phase 15: Manipulation beendet → Toggle freigeben
    });
    dialog->show();
    m_view->replaceDocument(m_Process.get()); // Phase 11 AG4: Vorschau (m_Process) im Bild-Fenster
    dialog->setPreviewImage(m_Process->image()); // Phase 5: initiales Histogramm
}

// Phase 16 AG2: MCP-Server (stdio, src/mcp/). Start idempotent; die Checkbox
// unter Einstellungen → MCP persistiert mcp/serverEnabled (Default aus).
void MainWindow::startMcpServer()
{
    if (!m_mcpServer)
        m_mcpServer = new McpServer(this);
    m_mcpServer->start(this);
    updateWindowTitle(); // Instanzname skyview-<n> im Titel einblenden
}

void MainWindow::stopMcpServer()
{
    if (m_mcpServer)
        m_mcpServer->stop();
    updateWindowTitle(); // Instanzname wieder aus dem Titel entfernen
}

// Fenstertitel: "skyview — <n> : <datei>" (Instanznummer nur bei laufendem
// MCP-Server — Registry-Name skyview-<n> ohne Präfix, damit „skyview" nicht
// doppelt im Titel steht; Datei nur wenn ein Bild geladen ist).
void MainWindow::updateWindowTitle()
{
    QString title = QStringLiteral("skyview");
    const bool hasInstance = m_mcpServer && !m_mcpServer->instanceName().isEmpty();
    if (hasInstance) {
        const QString num = m_mcpServer->instanceName().mid(QStringLiteral("skyview-").size());
        title += QStringLiteral(" — %1").arg(num);
    }
    if (m_current && !m_current->sourcePath().isEmpty())
        title += (hasInstance ? QStringLiteral(" : %1") : QStringLiteral(" — %1"))
                     .arg(QFileInfo(m_current->sourcePath()).fileName());
    setWindowTitle(title);
}

bool MainWindow::mcpServerRunning() const
{
    return m_mcpServer && m_mcpServer->isRunning();
}

void MainWindow::setMcpServerEnabled(bool on, bool persist)
{
    m_mcpServerEnabled = on;
    if (persist) {
        QSettings settings;
        settings.setValue(QStringLiteral("mcp/serverEnabled"), on);
    }
    if (on)
        startMcpServer();
    else
        stopMcpServer();
    if (m_mcpServerCheck && m_mcpServerCheck->isChecked() != on) {
        const QSignalBlocker b(m_mcpServerCheck);
        m_mcpServerCheck->setChecked(on);
    }
}

// Phase 16 AG3: Kanalwahl über MCP (nicht-persistierend, wie Strg+1–4).
void MainWindow::setViewChannelMcp(const QString &channel)
{
    if (!m_view)
        return;
    if (channel == QStringLiteral("r"))
        m_view->setChannel(ImageView::Channel::R);
    else if (channel == QStringLiteral("g"))
        m_view->setChannel(ImageView::Channel::G);
    else if (channel == QStringLiteral("b"))
        m_view->setChannel(ImageView::Channel::B);
    else
        m_view->setChannel(ImageView::Channel::RGB);
}

QString MainWindow::viewChannelMcp() const
{
    if (!m_view)
        return QStringLiteral("rgb");
    switch (m_view->channel()) {
    case ImageView::Channel::R: return QStringLiteral("r");
    case ImageView::Channel::G: return QStringLiteral("g");
    case ImageView::Channel::B: return QStringLiteral("b");
    case ImageView::Channel::RGB: break;
    }
    return QStringLiteral("rgb");
}

// Phase 17 AG1: MTF über MCP (nicht-persistierend, Kernprinzip 13).
// Semantik analog „OK" (da MCP kein OK/Abbrechen kennt): Manipulation direkt
// auf m_current, History-Eintrag, Dirty-Flag. Bei Dirty oder laufender
// MTF-Sitzung → false (User-Entscheid 2026-12-30 (3.): Dirty → Fehler, keine
// GUI-Rückfrage aus MCP).
bool MainWindow::applyMtfMcp(double s, double m, double h, const QString &channel)
{
    if (!m_current || !m_original)
        return false;
    if (m_current->isDirty())
        return false; // Dirty → Fehler
    if (m_stretchDialog || m_mtfSessionActive)
        return false; // laufende MTF-Sitzung (GUI oder MCP) gesperrt
    int mask = MtfStretch::kChannelAll;
    if (channel == QStringLiteral("r"))
        mask = MtfStretch::kChannelR;
    else if (channel == QStringLiteral("g"))
        mask = MtfStretch::kChannelG;
    else if (channel == QStringLiteral("b"))
        mask = MtfStretch::kChannelB;
    else if (channel != QStringLiteral("rgb"))
        return false;
    const MtfStretch::Parameters p{s, m, h};
    if (!MtfStretch::isValid(p))
        return false;
    try {
        m_current->setImage(MtfStretch::applyToImage(m_current->image(), p, mask));
    } catch (const SkyviewError &) {
        return false;
    }
    m_current->setDirty(true);
    recordAutostretchIfNeeded(); // Phase 11: Autostretch vor MTF-Eintrag in die History
    m_original->append(Manipulation{Manipulation::Type::MtfStretch, p, mask});
    if (m_view)
        m_view->replaceDocument(m_current.get());
    refreshView();
    scheduleHistogramUpdate();
    return true;
}

// Phase 17 AG1 (User-Entscheid 2026-12-30 (4.)): MCP-MTF-Session analog GUI-Dialog.
// applyMtfSessionMcp = „Anwenden": kumulativ auf m_Process (Basis m_mtfBase), History-Eintrag,
// m_current bleibt unberührt (kein Dirty). mtfSessionOkMcp = „OK": Replay nach m_current + Dirty.
// mtfSessionCancelMcp = „Abbrechen": History auf Sitzungs-Stand zurücksetzen.
bool MainWindow::applyMtfSessionMcp(double s, double m, double h, const QString &channel)
{
    if (!m_current || !m_original)
        return false;
    if (m_current->isDirty())
        return false; // Dirty → Fehler (User-Entscheid 2026-12-30 (3.))
    if (m_stretchDialog)
        return false; // GUI-MTF-Sitzung läuft
    int mask = MtfStretch::kChannelAll;
    if (channel == QStringLiteral("r"))
        mask = MtfStretch::kChannelR;
    else if (channel == QStringLiteral("g"))
        mask = MtfStretch::kChannelG;
    else if (channel == QStringLiteral("b"))
        mask = MtfStretch::kChannelB;
    else if (channel != QStringLiteral("rgb"))
        return false;
    const MtfStretch::Parameters p{s, m, h};
    if (!MtfStretch::isValid(p))
        return false;
    if (!m_mtfSessionActive) {
        // Sitzung beginnen wie openStretchDialog: m_Process aus m_current, Basis + History-Stand merken
        m_Process = std::make_unique<ImageDocument>(m_current->image(), m_current->metadata(),
                                                    m_current->sourcePath(), m_current->format());
        m_mtfBase = m_current->image();
        m_historyAtDialogOpen = m_original->history().size();
        m_autostretchRecorded = false;
        m_mtfSessionActive = true;
    }
    try {
        m_Process->setImage(MtfStretch::applyToImage(m_mtfBase, p, mask));
        m_mtfBase = m_Process->image();
        m_iterativeApplied = true;
        recordAutostretchIfNeeded();
        m_original->append(Manipulation{Manipulation::Type::MtfStretch, p, mask});
    } catch (const SkyviewError &) {
        return false;
    }
    if (m_view)
        m_view->replaceDocument(m_Process.get());
    scheduleHistogramUpdate();
    return true;
}

bool MainWindow::mtfSessionOkMcp()
{
    if (!m_mtfSessionActive || !m_current || !m_original)
        return false;
    // wie GUI-OK: m_current per Replay (Original + History) neu erzeugen, Dirty-Flag
    recordAutostretchIfNeeded();
    m_current->setImage(m_original->replay());
    m_current->setDirty(!m_original->history().isEmpty());
    m_iterativeApplied = false;
    m_mtfSessionActive = false;
    m_Process.reset();
    if (m_view)
        m_view->replaceDocument(m_current.get());
    refreshView();
    scheduleHistogramUpdate();
    return true;
}

bool MainWindow::mtfSessionCancelMcp()
{
    if (!m_mtfSessionActive || !m_original)
        return false;
    // wie GUI-Abbrechen: History auf Stand beim Sitzungsbeginn zurücksetzen
    m_original->truncateHistory(m_historyAtDialogOpen);
    m_iterativeApplied = false;
    m_mtfSessionActive = false;
    m_Process.reset();
    if (m_current && m_view)
        m_view->replaceDocument(m_current.get());
    refreshView();
    return true;
}

MtfStretch::Parameters MainWindow::mtfParametersMcp(bool *applied) const
{
    // Letzter MtfStretch-Eintrag der History; sonst Identität (s=0, m=0,5, h=1).
    MtfStretch::Parameters p{};
    bool found = false;
    if (m_original) {
        const auto &hist = m_original->history();
        for (int i = hist.size() - 1; i >= 0; --i) {
            if (hist.at(i).type == Manipulation::Type::MtfStretch) {
                p = hist.at(i).params;
                found = true;
                break;
            }
        }
    }
    if (applied)
        *applied = found;
    return p;
}

int MainWindow::mtfChannelMaskMcp() const
{
    if (m_original) {
        const auto &hist = m_original->history();
        for (int i = hist.size() - 1; i >= 0; --i)
            if (hist.at(i).type == Manipulation::Type::MtfStretch)
                return hist.at(i).channelMask;
    }
    return MtfStretch::kChannelAll;
}

// Phase 17 AG2: Markierung der Bilddateiliste über MCP (nur Sitzung).
QStringList MainWindow::filePanelSelectedMcp() const
{
    return m_filePanel ? m_filePanel->selectedFiles() : QStringList();
}

void MainWindow::setFilePanelSelectionMcp(const QStringList &files, bool on)
{
    if (!m_filePanel)
        return;
    for (const QString &f : files) {
        if (on) {
            if (!m_filePanel->isFileSelected(f))
                m_filePanel->toggleFileSelected(f);
        } else {
            m_filePanel->deselectFile(f);
        }
    }
}


void MainWindow::openMetadataDialog()
{
    // Phase 18 AG3: Information → Metadaten (Strg+M) — nicht-modal (show()),
    // nur lesend. Bereits offen → in den Vordergrund + neu befüllen.
    if (m_metadataDialog) {
        m_metadataDialog->setDocument(m_current.get(), m_workingDir);
        m_metadataDialog->show();
        m_metadataDialog->raise();
        m_metadataDialog->activateWindow();
        return;
    }
    m_metadataDialog = new MetadataDialog(this);
    m_metadataDialog->setDocument(m_current.get(), m_workingDir);
    connect(m_metadataDialog, &QDialog::finished, this, [this] {
        m_metadataDialog->deleteLater(); // geschlossenen Dialog aufräumen
        m_metadataDialog = nullptr;
    });
    m_metadataDialog->show();
}

void MainWindow::openHistoryDialog()
{
    // Phase 11 AG5: Funktionen → Historie — chronologische Liste der Manipulationen.
    if (!m_current || !m_original)
        return;
    HistoryDialog dlg(this);
    dlg.setHistory(m_original->history());
    connect(&dlg, &HistoryDialog::applyRequested, this, [this](int index) {
        // „Anwenden" am gewählten Stand: History bis dahin kürzen und m_current
        // deterministisch per Replay neu erzeugen; jüngere Historie löschen.
        if (!m_original || index < 0)
            return;
        m_original->truncateHistory(index + 1);
        if (m_current) {
            m_current->setImage(m_original->replay());
            m_current->setDirty(!m_original->history().isEmpty());
        }
        refreshView();
    });
    dlg.exec();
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
    if (!m_current)
        return;
    // Autostretch ist keine Manipulation (mission.md Kernprinzip 2):
    // kein Dirty-Flag, nie mitgespeichert, keine Rückfrage.
    BusyCursor busy; // Prozessieren: Anwender kann das Programm nicht bedienen (Querschnitt)
    // Phase 11 (User-Entscheid 2026-12-27): Autostretch aus -> letzten History-Stand
    // (Replay aus Original + History) wiederherstellen, nicht das rohe Original.
    m_current->setImage(on ? autostretchedImage() : m_original->replay());
    refreshView();
}

void MainWindow::recordAutostretchIfNeeded()
{
    // Phase 11 (User-Entscheid 2026-12-27): wird bei aktivem Autostretch eine
    // Transformation auf dem gestreckten Bild angewendet (OK/Anwenden), kommt der
    // Autostretch als eigener History-Eintrag VOR den Transformations-Einträgen —
    // sonst wäre das Replay nicht deterministisch. Autostretch allein (ohne angewendete
    // Transformation) landet nicht in der History (Kernprinzip 2).
    if (!m_autoStretch || !m_original || m_autostretchRecorded)
        return;
    Manipulation m;
    m.type = Manipulation::Type::Autostretch;
    m.autostretchLinked = m_linkedAutoStretch;
    const QImage &orig = m_original->image();
    if (m_linkedAutoStretch) {
        const MtfStretch::Parameters p = MtfStretch::estimateAutoLinked(orig);
        m.autoParams.mono = m.autoParams.r = m.autoParams.g = m.autoParams.b = p;
    } else {
        m.autoParams = MtfStretch::estimateAuto(orig);
    }
    m_original->append(m);
    m_autostretchRecorded = true;
}

QImage MainWindow::autostretchedImage() const
{
    // Autostretch sigma-/zielhelligkeits-basiert (konzept §6); verkettet
    // („Linked" an) oder ungerkettet (Default) je nach Einstellung.
    if (!m_original)
        return QImage();
    const QImage &original = m_original->image();
    if (m_linkedAutoStretch)
        return MtfStretch::applyToImage(original, MtfStretch::estimateAutoLinked(original),
                                        MtfStretch::kChannelAll);
    const MtfStretch::AutoParameters autoParams = MtfStretch::estimateAuto(original);
    const bool gray = original.format() == QImage::Format_Grayscale16
                      || original.format() == QImage::Format_Grayscale8;
    if (gray)
        return MtfStretch::applyToImage(original, autoParams.mono);
    QImage stretched = MtfStretch::applyToImage(original, autoParams.r, MtfStretch::kChannelR);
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
    if (m_autoStretch && m_current)
        setAutoStretch(true);
}

void MainWindow::setHqMode(bool on, bool persist)
{
    // Phase 10 AG1: HQ Mode wirkt auf das NÄCHSTE Laden (>16-Bit-Quellen werden
    // dann verlustfrei als Float gelesen). Menü-Toggle persistiert (Querschnitt).
    m_hqMode = on;
    if (persist) {
        QSettings settings;
        settings.setValue(QStringLiteral("hqmode/enabled"), on);
    }
    if (m_hqModeCheck && m_hqModeCheck->isChecked() != on) {
        const QSignalBlocker blocker(m_hqModeCheck);
        m_hqModeCheck->setChecked(on);
    }
}

// ─── Phase 15 AG3/AG4: Debayer-Einstellungen + Toolbar-Toggle ───

void MainWindow::setDebayerEnabled(bool on, bool persist)
{
    // Phase 15: Menü-Checkbox „debayer" (Default aus; QSettings-Key debayer/enabled bleibt).
    // Persistiert; setzt zugleich den Session-Toggle-State (Startwert des Toolbar-Toggles).
    m_debayerEnabled = on;
    m_debayerActive = on;
    if (persist) {
        QSettings settings;
        settings.setValue(QStringLiteral("debayer/enabled"), on);
    }
    if (m_debayerCheck && m_debayerCheck->isChecked() != on) {
        const QSignalBlocker blocker(m_debayerCheck);
        m_debayerCheck->setChecked(on);
    }
    if (m_debayerBtn && m_debayerBtn->isChecked() != on) {
        const QSignalBlocker blocker(m_debayerBtn);
        m_debayerBtn->setChecked(on);
    }
    updateDebayerButtonState();
}

void MainWindow::setDebayerAsk(bool on, bool persist)
{
    // Phase 15: persistierte Checkbox „Rückfrage bei aktivem Debayer, ob das Bild
    // debayert werden soll" (debayer/ask, Default aus). Antwort „Nein" gilt nur
    // für dieses eine Bild (nicht dauerhaft).
    m_debayerAsk = on;
    if (persist) {
        QSettings settings;
        settings.setValue(QStringLiteral("debayer/ask"), on);
    }
    if (m_debayerAskCheck && m_debayerAskCheck->isChecked() != on) {
        const QSignalBlocker blocker(m_debayerAskCheck);
        m_debayerAskCheck->setChecked(on);
    }
}

void MainWindow::setDebayerPattern(int index, bool persist)
{
    // Phase 15 AG3: Dropdown Pattern (0=Auto, 1=RGGB, 2=BGGR, 3=GBRG, 4=GRBG).
    m_debayerPattern = qBound(0, index, 4);
    if (persist) {
        QSettings settings;
        settings.setValue(QStringLiteral("debayer/pattern"), m_debayerPattern);
    }
    if (m_debayerPatternCombo && m_debayerPatternCombo->currentIndex() != m_debayerPattern) {
        const QSignalBlocker blocker(m_debayerPatternCombo);
        m_debayerPatternCombo->setToolTip(tr("Bayer-Muster: Auto liest es aus den Metadaten, manuelle Wahl überschreibt Auto"));
    m_debayerPatternCombo->setCurrentIndex(m_debayerPattern);
    }
}

void MainWindow::setDebayerAlgorithm(int index, bool persist)
{
    // Phase 15 AG3: Dropdown Algorithmus (Index in Debayer::algorithms(), Default RCD=0).
    const int maxIdx = int(Debayer::algorithms().size()) - 1;
    m_debayerAlgorithm = qBound(0, index, maxIdx);
    if (persist) {
        QSettings settings;
        settings.setValue(QStringLiteral("debayer/algorithm"), m_debayerAlgorithm);
    }
    if (m_debayerAlgorithmCombo && m_debayerAlgorithmCombo->currentIndex() != m_debayerAlgorithm) {
        const QSignalBlocker blocker(m_debayerAlgorithmCombo);
        m_debayerAlgorithmCombo->setToolTip(tr("Debayer-Algorithmus (Default RCD)"));
    m_debayerAlgorithmCombo->setCurrentIndex(m_debayerAlgorithm);
    }
}

// Phase 15: Effektives Pattern — Auto löst sich aus den Metadaten (debayerInfo),
// manuelle Auswahl (m_debayerPattern 1..4) überschreibt Auto.
BayerPattern MainWindow::effectiveDebayerPattern() const
{
    if (m_debayerPattern >= 1 && m_debayerPattern <= 4) {
        static const BayerPattern map[] = {BayerPattern::None, BayerPattern::RGGB,
                                            BayerPattern::BGGR, BayerPattern::GBRG,
                                            BayerPattern::GRBG};
        return map[m_debayerPattern];
    }
    // Auto: aus den erkannten Metadaten
    if (m_current && m_current->debayerInfo().pattern != BayerPattern::None)
        return m_current->debayerInfo().pattern;
    return BayerPattern::RGGB; // Fallback
}

void MainWindow::setDebayerActive(bool on)
{
    // Phase 15 (Grundsatzentscheidung 2026-12-29): Toggle-Button Debayer —
    // NICHT persistiert (analog andere Toolbar-Toggles). Betätigen lädt die
    // Bilddatei NEU ein (neue Debayer-Vorgabe, Umsetzung auf m_original beim
    // Einlesen). Bei durchgeführten Manipulationen zuvor Rückfrage auf
    // Verwerfen aller Änderungen. Während einer laufenden Manipulation
    // (MTF-Dialog offen) ist der Toggle gesperrt.
    if (m_stretchDialog)
        return; // gesperrt während offener Manipulation
    // Ausgegraut (kein Debayering möglich): Toggle wirkungslos — Intent (m_debayerActive) bleibt.
    if (m_debayerBtnPtr.isNull() || !m_debayerBtnPtr->isEnabled())
        return;
    if (on == m_debayerActive)
        return; // keine Änderung
    if (!m_current || !m_current->debayerInfo().possible || m_current->sourcePath().isEmpty())
        return;

    // Manipulationen auf den aktuellen Bilddaten? → Rückfrage auf Verwerfen aller Änderungen.
    if (hasUnsavedChanges(m_current.get())) {
        const auto answer = QMessageBox::question(
            this, tr("Ungespeicherte Änderungen"),
            tr("Das aktuelle Bild hat ungespeicherte Änderungen. Alle Änderungen verwerfen und die Datei mit neuer Debayer-Vorgabe neu einlesen?"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes) {
            // Toggle-Zustand zurücksetzen
            if (m_debayerBtn && m_debayerBtn->isChecked() != m_debayerActive) {
                const QSignalBlocker blocker(m_debayerBtn);
                m_debayerBtn->setChecked(m_debayerActive);
            }
            return;
        }
    }

    m_debayerActive = on;
    if (m_debayerBtn && m_debayerBtn->isChecked() != on) {
        const QSignalBlocker blocker(m_debayerBtn);
        m_debayerBtn->setChecked(on);
    }
    // Datei neu einlesen mit der neuen Debayer-Vorgabe (Umsetzung auf m_original).
    // Debayer ist keine Manipulation: kein Dirty-Flag, keine Speicher-Rückfrage.
    loadFileUnchecked(m_current->sourcePath());
}

void MainWindow::updateDebayerButtonState()
{
    // Phase 15 AG4: Debayer-Toolbar-Button ausgrauen, wenn kein Debayering möglich
    // (kein Bild geladen oder bereits RGB / keine Mosaik-Information).
    // QPointer: während ~MainWindow kann m_debayerBtn bereits zerstört sein
    if (m_debayerBtnPtr.isNull())
        return;
    // Ausgrauen, wenn kein Debayering möglich (kein Bild / bereits RGB) oder
    // während einer laufenden Manipulation (Toggle dann gesperrt).
    const bool possible = m_current && m_current->debayerInfo().possible && !m_stretchDialog;
    m_debayerBtnPtr->setEnabled(possible);
}

void MainWindow::updateHqBadge()
{
    // Phase 10 AG5: Badge zeigt den aktiven HQ-Status der eingelesenen Datei —
    // aktiv (fett), wenn das Dokument ein FPx4-Float-Bild (>16 Bit, HQ an) hält.
    if (!m_hqBadge)
        return;
    // Status der GELADENEN Datei — m_original ist das unveränderte Ladeergebnis
    // (Autostretch/MTF dürfen die Anzeige nicht verfälschen, AG5 Regression 2026-12-23).
    const bool active = m_original
                        && (m_original->image().format() == QImage::Format_RGBX32FPx4
                            || m_original->image().format() == QImage::Format_RGBA32FPx4);
    m_hqBadge->setEnabled(active);
    QFont f = m_hqBadge->font();
    f.setBold(active);
    m_hqBadge->setFont(f);
    m_hqBadge->setToolTip(active
                              ? tr("HQ Mode aktiv: Bild verlustfrei als Float (>16 Bit) geladen")
                              : tr("Kein HQ-Bild geladen (16-Bit-Pipeline)"));
    updateImageFormatLabel();
}

void MainWindow::updateImageFormatLabel()
{
    // Phase 10 AG5: Bildformat-Anzeige unterhalb des HQ-Badges — Auflösung und
    // Format des Bildpunktes (Bittiefe + Datentyp) des geladenen Bildes.
    // Unabhängig vom HQ-Mode-Status und der HQ-Mode-Konfiguration; spiegelt
    // immer das tatsächliche QImage::Format des Dokuments wider.
    if (!m_resolutionLabel || !m_pixelFormatLabel)
        return;
    // Auflösung/Format der GELADENEN Datei (m_original) — nicht des ggf. durch
    // Autostretch konvertierten Arbeitsbildes (AG5 Regression 2026-12-23).
    if (!m_original) {
        m_resolutionLabel->setText(QString());
        m_resolutionLabel->setToolTip(QString());
        m_pixelFormatLabel->setText(QString());
        m_pixelFormatLabel->setToolTip(QString());
        return;
    }
    const QImage img = m_original->image();
    // Phase 10 AG5 (User-Entscheid 2026-12-24): Pixelformat zeigt die Bittiefe
    // und den Datentyp der QUELLDATEI (Metadaten des Loaders), nicht die interne
    // Pipeline — z. B. 8-Bit-JPEG intern 16 Bit -> Anzeige „8 Bit Int".
    const QMap<QString, QString> meta = m_original->metadata();
    const QString srcBits = meta.value(QStringLiteral("sourceBitDepth"));
    QString pixelFormat;
    if (!srcBits.isEmpty()) {
        const bool srcFloat = meta.value(QStringLiteral("sourceDataType")) == QLatin1String("float");
        pixelFormat = tr("%1 Bit %2").arg(srcBits, srcFloat ? tr("Float") : tr("Int"));
    } else
    switch (img.format()) {
    case QImage::Format_RGBX32FPx4:
    case QImage::Format_RGBA32FPx4:
        pixelFormat = tr("32 Bit Float");
        break;
    case QImage::Format_RGBX64:
    case QImage::Format_RGBA64:
    case QImage::Format_Grayscale16:
        pixelFormat = tr("16 Bit Int");
        break;
    default:
        pixelFormat = tr("Unbekannt");
        break;
    }
    // Phase 18 AG4: Auflösung und Bildpunktformat in getrennte Zellen von grid1 —
    // (Sp2, Zl1) = Auflösung, (Sp2, Zl2) = Bildpunktformat.
    m_resolutionLabel->setText(QStringLiteral("%1x%2").arg(img.width()).arg(img.height()));
    m_resolutionLabel->setToolTip(tr("Auflösung (Bildpixel) des geladenen Bildes"));
    m_pixelFormatLabel->setText(pixelFormat);
    m_pixelFormatLabel->setToolTip(
        tr("Bildpunkt-Format (Bittiefe/Datentyp) des geladenen Bildes"));
}

void MainWindow::updateColorModelLabel()
{
    // Phase 18 AG4: Farbmodell in der Anzeige-Kurzinfo — bevorzugt aus dem
    // Metadaten-Key sourceColorModel (vom Loader durchgereicht), Fallback
    // m_colorModel (vor Debayer/Autostretch erfasst).
    if (!m_colorModelLabel)
        return;
    QString model = m_current ? m_current->metadata().value(QStringLiteral("sourceColorModel"))
                               : QString();
    if (model.isEmpty())
        model = m_colorModel;
    m_colorModelLabel->setText(model);
    m_colorModelLabel->setToolTip(m_colorModel.isEmpty()
                                      ? QString()
                                      : tr("Farbmodell des geladenen Bildes"));
}

bool MainWindow::save()
{
    if (!m_current || m_current->sourcePath().isEmpty()) {
        // Noch keine Quelldatei — wie „Speichern unter“.
        return saveAs();
    }
    return saveTo(m_current->sourcePath());
}

bool MainWindow::saveAs()
{
    if (!m_current)
        return false;
    const QString path = QFileDialog::getSaveFileName(
        this, tr("Bilddatei speichern"), m_workingDir, ImageIO::loadFilter());
    if (path.isEmpty())
        return false;
    // Phase 17 AG9: User-„Speichern unter" außerhalb des Root ablehnen
    // (zentrale Prüfung über DirGuard::checkSaveTarget — Root wechselt nie „heimlich").
    {
        const DirCheck saveChk = dirguard::checkSaveTarget(m_rootDir, path);
        if (!saveChk.ok) {
            ErrorDialog::show(this, SkyviewError(QStringLiteral("MainWindow::saveAs"),
                tr("Speichern außerhalb des Root-Arbeitsverzeichnisses ist nicht erlaubt: %1").arg(path)));
            return false;
        }
    }
    // Phase 10 AG11 (User-Entscheid 2026-12-24): „Speichern unter…" — wahlfreies
    // Dateiformat (über den Dialog-Filter) + wählbares Pixelformat, soweit das
    // Format es unterstützt; Default = Einlese-Pixelformat. Bei nur einem
    // möglichen Pixelformat ist die Auswahl inaktiv (kein Dialog).
    PixelFormat pf = PixelFormat::Source;
    const QString format = ImageIO::detectFormat(path);
    const QList<PixelFormat> options = ImageIO::supportedPixelFormats(format);
    if (options.size() > 1) {
        QDialog dlg(this);
        dlg.setWindowTitle(tr("Pixelformat wählen"));
        auto *layout = new QVBoxLayout(&dlg);
        auto *label = new QLabel(tr("Pixelformat für %1:").arg(QFileInfo(path).fileName()), &dlg);
        auto *combo = new QComboBox(&dlg);
        const PixelFormat srcPf = ImageIO::sourcePixelFormat(*m_current);
        int defaultIndex = 0;
        for (PixelFormat p : options) {
            combo->addItem(ImageIO::pixelFormatName(p), static_cast<int>(p));
            if (p == srcPf)
                defaultIndex = combo->count() - 1; // Default: Einlese-Pixelformat
        }
        combo->setCurrentIndex(defaultIndex);
        auto *btnBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
        connect(btnBox, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
        connect(btnBox, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        layout->addWidget(label);
        layout->addWidget(combo);
        layout->addWidget(btnBox);
        if (dlg.exec() != QDialog::Accepted)
            return false; // abgebrochen
        pf = static_cast<PixelFormat>(combo->currentData().toInt());
    }
    return saveTo(path, pf);
}

bool MainWindow::saveTo(const QString &path, PixelFormat pixelFormat)
{
    if (!m_current)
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
        // Phase 10 AG11: „Speichern" (save()) verwendet Default Source = Einleseformat
        // + Einlese-Pixelformat der Quelldatei (gleiche Auflösung).
        ImageIO::save(*m_current, path, pixelFormat);
    } catch (const SkyviewError &error) {
        ErrorDialog::show(this, error);
        return false;
    }
    m_current->setDirty(false);
    return true;
}
