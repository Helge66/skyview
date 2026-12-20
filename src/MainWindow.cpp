#include "MainWindow.h"

#include <QAction>
#include <QCloseEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QScrollArea>
#include <QScreen>
#include <functional>
#include <QSettings>
#include <QToolBar>

#include "ErrorDialog.h"
#include "IImageLoader.h"
#include "ImageDocument.h"
#include "ImageIO.h"
#include "ImageView.h"
#include "SkyviewError.h"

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

    setupMenuBar();
    setupToolBar();
    setupViewShortcuts();
    applyInitialGeometry();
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

    // Menüleisten-Grundgerüst: Platzhalter-Einträge, Verdrahtung in Phasen 2–7.
    const char *placeholderMenus[] = {"Information", "Funktionen", "Einstellungen"};
    for (const char *name : placeholderMenus) {
        QMenu *menu = menuBar()->addMenu(tr(name));
        QAction *placeholder = menu->addAction(tr("(Platzhalter)"));
        placeholder->setEnabled(false);
    }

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
    // Phase 3: provisorische Tastaturkurzbefehle für Anzeige-Einstellungen;
    // die dauerhafte Verdrahtung in Menü/Werkzeugleiste folgt in Phase 7.
    auto addShortcut = [this](const QKeySequence &key, const std::function<void()> &fn) {
        QAction *action = new QAction(this);
        action->setShortcut(key);
        connect(action, &QAction::triggered, this, fn);
        addAction(action); // fensterweit wirksam, ohne Menü-Eintrag
    };
    addShortcut(QKeySequence(Qt::Key_1), [this] { m_view->setChannel(ImageView::Channel::RGB); });
    addShortcut(QKeySequence(Qt::Key_2), [this] { m_view->setChannel(ImageView::Channel::R); });
    addShortcut(QKeySequence(Qt::Key_3), [this] { m_view->setChannel(ImageView::Channel::G); });
    addShortcut(QKeySequence(Qt::Key_4), [this] { m_view->setChannel(ImageView::Channel::B); });
    addShortcut(QKeySequence(Qt::Key_P), [this] {
        m_view->setFitMode(m_view->fitMode() == ImageView::FitMode::Letterbox
                               ? ImageView::FitMode::Pillarbox
                               : ImageView::FitMode::Letterbox);
    });
}

void MainWindow::setupToolBar()
{
    QToolBar *toolBar = new QToolBar(tr("Werkzeuge"), this);
    toolBar->setObjectName(QStringLiteral("toolsToolBar"));
    addToolBar(Qt::BottomToolBarArea, toolBar); // Werkzeugleiste unten (AG2)
    QAction *placeholder = toolBar->addAction(tr("(Platzhalter)"));
    placeholder->setEnabled(false);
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

    m_view->setDocument(m_document.get());
    setWindowTitle(QStringLiteral("skyview — %1").arg(QFileInfo(path).fileName()));
    // AG4: Arbeitsverzeichnis = Verzeichnis der geöffneten Datei.
    m_workingDir = QFileInfo(path).absolutePath();
    return true;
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
