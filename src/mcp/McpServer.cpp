// Phase 16 AG2/AG9: McpServer — stdio via Neumann-Labs/mcp-cpp (mcp::mcp) +
// lokaler QLocalServer-Socket (Unix-Domain-Socket/Named Pipe, kein TCP).
#include "McpServer.h"
#include "McpBridge.h"
#include "McpTools.h"
#include "LocalSocketTransport.h"
#include "MainWindow.h" // vollständiger Typ für McpBridge(MainWindow*, QObject*)

#include <QCoreApplication>
#include <QFile>
#include <QLocalServer>
#include <QMetaObject>
#include <QStandardPaths>
#include <QThread>

#include <mcp/mcp.hpp>
#include <nlohmann/json.hpp>

namespace {

// Registriert alle MCP-Tools auf server; Handler delegieren an bridge.
// Läuft der Aufruf bereits im GUI-Thread (Socket-Transport), wird direkt
// aufgerufen — sonst per BlockingQueuedConnection (kein Deadlock).
void registerTools(mcp::Server &server, McpBridge *bridge)
{
    const bool german = true; // UI-Sprache wird sprachabhängig ergänzt (AG3 ff.)
    for (const auto &t : mcptools::toolDefinitions()) {
        const std::string name = t.name.toStdString();
        const QString desc = german ? t.descDe : t.descEn;
        const QString title = german ? t.titleDe : t.titleEn;
        server.tool(name, t.schema,
                    [bridge, name](const nlohmann::json &args) -> mcp::CallToolResult {
                        const QString argsJson = QString::fromStdString(args.dump());
                        QString resultJson;
                        if (QThread::currentThread() == bridge->thread())
                            resultJson = bridge->handleToolJson(QString::fromStdString(name), argsJson);
                        else
                            QMetaObject::invokeMethod(bridge, "handleToolJson",
                                                      Qt::BlockingQueuedConnection,
                                                      Q_RETURN_ARG(QString, resultJson),
                                                      Q_ARG(QString, QString::fromStdString(name)),
                                                      Q_ARG(QString, argsJson));
                        return nlohmann::json::parse(resultJson.toStdString()).get<mcp::CallToolResult>();
                    },
                    title.toStdString(), desc.toStdString());
    }
}

} // namespace

McpServer::McpServer(QObject *parent)
    : QObject(parent)
{
}

McpServer::~McpServer()
{
    stop();
}

std::unique_ptr<mcp::Server> McpServer::createServer(McpBridge *bridge)
{
    auto server = std::make_unique<mcp::Server>(mcp::Implementation{
        .name = "skyview",
        .version = "0.16.0",
    });
    server->set_instructions(
        "skyview MCP-Server. Tools bedienen die laufende skyview-Instanz: "
        "Toggles (Autostretch/Debayer/Clipping), Kanalwahl, Bildzustand lesen, "
        "Einlesen/„Speichern unter“ innerhalb des Arbeitsverzeichnisses. "
        "Persistierte Einstellungen werden nie geändert.");
    registerTools(*server, bridge);
    return server;
}

QString McpServer::defaultSocketName()
{
#ifdef Q_OS_WIN
    return QStringLiteral("skyview-mcp"); // Windows: Named Pipe \\.\pipe\skyview-mcp
#else
    QString dir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (dir.isEmpty())
        dir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    return dir + QStringLiteral("/skyview-mcp.sock");
#endif
}

// Pro Instanz eindeutiger Socket-Name (PID-Suffix) — keine Kollision zwischen
// parallelen Instanzen/Testläufen; externe Clients lesen den echten Namen aus der
// Endpoint-Datei (endpointFilePath()).
static QString instanceSocketName()
{
#ifdef Q_OS_WIN
    return QStringLiteral("skyview-mcp-%1").arg(QCoreApplication::applicationPid());
#else
    return McpServer::defaultSocketName() + QStringLiteral("-%1").arg(QCoreApplication::applicationPid());
#endif
}

QString McpServer::endpointFilePath()
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (dir.isEmpty())
        dir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    return dir + QStringLiteral("/skyview-mcp.json");
}

QString McpServer::localSocketName() const
{
    return m_localServer && m_localServer->isListening() ? m_localServer->serverName()
                                                         : QString();
}

void McpServer::start(MainWindow *window)
{
    if (m_running.load())
        return;
    m_running = true;
    // Bridge lebt im GUI-Thread (parent = window) → queued-Aufrufe landen dort.
    auto *bridge = new McpBridge(window, window);

    // 1) stdio-Transport im eigenen Thread (blockierender run()).
    m_thread = QThread::create([this, bridge] {
        auto server = createServer(bridge);
        server->run(std::make_unique<mcp::StdioTransport>());
        m_running = false;
    });
    m_thread->setObjectName(QStringLiteral("mcp-stdio"));
    connect(m_thread, &QThread::finished, m_thread, &QThread::deleteLater);
    m_thread->start();

    // 2) AG9: lokaler Socket für externe Clients (laufende Instanz steuerbar).
    startLocalSocket(bridge);
}

void McpServer::startLocalSocket(McpBridge *bridge)
{
    m_localServer = new QLocalServer(this);
    const QString sockName = instanceSocketName();
#ifndef Q_OS_WIN
    QFile::remove(sockName); // stale socket aufräumen
#endif
    if (!m_localServer->listen(sockName))
        return; // Socket optional — stdio läuft weiter
    // Endpoint für externe Clients veröffentlichen.
    QFile f(endpointFilePath());
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        const nlohmann::json info = {{"pid", QCoreApplication::applicationPid()},
                                      {"socket", sockName.toStdString()}};
        f.write(QString::fromStdString(info.dump()).toUtf8());
        f.close();
    }
    connect(m_localServer, &QLocalServer::newConnection, this, [this, bridge] {
        QLocalSocket *sock = m_localServer->nextPendingConnection();
        sock->setParent(nullptr); // nextPendingConnection parented an den Server
        auto *t = new QThread(this);
        // Transport samt Socket in den Session-Thread verschieben, damit die
        // MCP-Session dort autark läuft (Events ohne Hauptthread).
        auto *transport = new LocalSocketTransport(sock); // sock parented an transport (Hauptthread)
        transport->moveToThread(t);                     // transport (parentless) + Kind-Socket → t
        m_sessionTransports.append(transport);
        t->setObjectName(QStringLiteral("mcp-session"));
        m_sessionThreads.append(t);
        // WICHTIG: server->run() blockiert — im started-Handler liefe nie der
        // Event-Loop des Threads und readyRead würde nie feuern. Daher run()
        // in einem eigenen std::thread; der QThread liefert nur den Event-Loop
        // für den Socket.
        auto *runner = new std::thread([server = createServer(bridge), transport] {
            server->run(std::unique_ptr<mcp::Transport>(transport));
        });
        m_sessionRunners.append(runner);
        connect(t, &QThread::finished, t, &QThread::deleteLater);
        t->start();
    });
}

void McpServer::stop()
{
    for (auto *tr : m_sessionTransports)
        tr->close(); // beendet server->run() im Session-Runner
    m_sessionTransports.clear();
    for (auto *r : m_sessionRunners) {
        if (r->joinable())
            r->join();
        delete r;
    }
    m_sessionRunners.clear();
    for (auto *t : m_sessionThreads)
        t->quit();
    m_sessionThreads.clear();
    if (m_localServer) {
        m_localServer->close();
#ifndef Q_OS_WIN
        QFile::remove(m_localServer->serverName());
#endif
        m_localServer->deleteLater();
        m_localServer = nullptr;
    }
    QFile::remove(endpointFilePath());
    if (m_thread && m_thread->isRunning())
        m_thread->quit();
    m_running = false;
}
