#include "MainWindow.h"

#include <QCloseEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QMenu>
#include <QMenuBar>
#include <QScreen>
#include <QSettings>
#include <QToolBar>

#include "ErrorDialog.h"
#include "FitsLoader.h"
#include "IImageLoader.h"
#include "ImageDocument.h"
#include "ImageView.h"
#include "SkyviewError.h"

namespace {
constexpr double kDefaultSizeFactor = 0.8; // 80 % der Bildschirmbreite/-höhe (Querschnitt)
const char *kGeometryKey = "mainWindowGeometry";
} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_view(new ImageView(this))
    , m_loader(std::make_unique<FitsLoader>())
{
    setWindowTitle(QStringLiteral("skyview"));
    setCentralWidget(m_view);

    setupMenuBar();
    setupToolBar();
    applyInitialGeometry();
}

MainWindow::~MainWindow() = default;

void MainWindow::setupMenuBar()
{
    QMenu *fileMenu = menuBar()->addMenu(tr("Datei"));
    QAction *openAction = fileMenu->addAction(tr("Öffnen…"));
    connect(openAction, &QAction::triggered, this, [this] {
        const QString path = QFileDialog::getOpenFileName(
            this, tr("Bilddatei öffnen"), QString(), openFileFilter());
        if (!path.isEmpty())
            openFile(path);
    });
    fileMenu->addSeparator();
    QAction *quitAction = fileMenu->addAction(tr("Beenden"));
    connect(quitAction, &QAction::triggered, this, &QWidget::close);

    // Menüleisten-Grundgerüst: Platzhalter-Einträge, Verdrahtung in Phasen 2–7.
    const char *placeholderMenus[] = {"Information", "Funktionen", "Einstellungen", "Hilfe"};
    for (const char *name : placeholderMenus) {
        QMenu *menu = menuBar()->addMenu(tr(name));
        QAction *placeholder = menu->addAction(tr("(Platzhalter)"));
        placeholder->setEnabled(false);
    }
}

QString MainWindow::openFileFilter()
{
    // Phase 1: nur FITS. Der zweite Eintrag erlaubt im Dialog die Umschaltung
    // auf alle Formate (*).
    return tr("Bilddateien (%1)").arg(QStringLiteral("*.fit *.fits"))
           + QStringLiteral(";;") + tr("Alle Dateien (*)");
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
    try {
        m_document = m_loader->load(path);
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
    return true;
}
