// Phase 16 AG2/AG9: McpServer — stdio via Neumann-Labs/mcp-cpp (mcp::mcp,
// per SKYVIEW_MCP_STDIO abschaltbar, Default OFF auf Windows) +
// HTTP auf 127.0.0.1 (mcp::HttpServerHost, loopback only, pro Instanz
// OS-assigned Port; AG9). Externe MCP-Clients mit URL-Konfiguration können so
// eine laufende Instanz steuern. Jede Instanz registriert sich als
// skyview-<n> in der Endpoint-Registry $XDG_RUNTIME_DIR/skyview-mcp.json
// (Liste aller laufenden Instanzen; Locking via QLockFile, Stale-Cleanup
// über PID-Lebendcheck).
#include "McpServer.h"
#include "McpBridge.h"
#include "McpTools.h"
#include "MainWindow.h" // vollständiger Typ für McpBridge(MainWindow*, QObject*)

#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QLockFile>
#include <QMetaObject>
#include <QSet>
#include <QStandardPaths>
#include <QThread>

#include <mcp/mcp.hpp>
#include <mcp/http_server_host.hpp>
#include <nlohmann/json.hpp>

#ifdef Q_OS_WIN
#include <windows.h>
#else
#include <cerrno>
#include <csignal>
#include <unistd.h>
#endif

namespace {

// Version zur Laufzeit aus der VERSION-Datei (installiert bzw. neben exe bzw.
// CWD). Format: "<x.y.z> <hash>". Nicht mehr zur Build-Zeit einbetten.
std::string runtimeVersion()
{
    const QStringList candidates = {
        QStringLiteral("/usr/share/doc/skyview/VERSION"),
        QCoreApplication::applicationDirPath() + QStringLiteral("/VERSION"),
        QStringLiteral("VERSION"),
    };
    for (const QString &path : candidates) {
        QFile f(path);
        if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            const QString ver = QString::fromUtf8(f.readLine()).trimmed()
                                    .section(QLatin1Char(' '), 0, 0);
            if (ver.contains(QLatin1Char('.')))
                return ver.toStdString();
        }
    }
    return "0.0.0";
}

// Registriert alle MCP-Tools auf server; Handler delegieren an bridge.
// Läuft der Aufruf bereits im GUI-Thread, wird direkt aufgerufen — sonst per
// BlockingQueuedConnection (kein Deadlock).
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
        .version = runtimeVersion(),
    });
    server->set_instructions(
        "skyview MCP-Server. Tools bedienen die laufende skyview-Instanz: "
        "Toggles (Autostretch/Debayer/Clipping), Kanalwahl, Bildzustand lesen, "
        "Einlesen/„Speichern unter“ innerhalb des Arbeitsverzeichnisses. "
        "Persistierte Einstellungen werden nie geändert.");
    registerTools(*server, bridge);
    return server;
}

namespace {

QString runtimeDir()
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (dir.isEmpty())
        dir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    return dir;
}

QString lockFilePath()
{
    return runtimeDir() + QStringLiteral("/skyview-mcp.lock");
}

// PID-Lebendcheck für Stale-Cleanup der Registry.
bool processAlive(qint64 pid)
{
    if (pid <= 0)
        return false;
#ifdef Q_OS_WIN
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, DWORD(pid));
    if (!h)
        return false;
    DWORD code = 0;
    const bool alive = GetExitCodeProcess(h, &code) && code == STILL_ACTIVE;
    CloseHandle(h);
    return alive;
#else
    return ::kill(pid, 0) == 0 || errno == EPERM;
#endif
}

// Liest die Registry, entfernt Einträge toter Prozesse, liefert die bereinigte Liste.
nlohmann::json loadInstances()
{
    QFile f(McpServer::endpointFilePath());
    if (!f.open(QIODevice::ReadOnly))
        return nlohmann::json::array();
    nlohmann::json all = nlohmann::json::parse(f.readAll().toStdString(), nullptr, false);
    if (!all.is_object() || !all.contains("instances") || !all["instances"].is_array())
        return nlohmann::json::array();
    nlohmann::json live = nlohmann::json::array();
    for (const auto &e : all["instances"]) {
        const qint64 pid = e.value("pid", qint64(0));
        if (processAlive(pid))
            live.push_back(e);
    }
    return live;
}

void saveInstances(const nlohmann::json &instances)
{
    if (instances.empty()) {
        QFile::remove(McpServer::endpointFilePath()); // keine Instanz mehr → Datei weg
        return;
    }
    QFile f(McpServer::endpointFilePath());
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        f.write(QString::fromStdString(nlohmann::json{{"instances", instances}}.dump()).toUtf8());
}

} // namespace

QString McpServer::endpointFilePath()
{
    return runtimeDir() + QStringLiteral("/skyview-mcp.json");
}

int McpServer::localPort() const
{
    return m_host ? m_host->port() : 0;
}

void McpServer::registerInstance(int port)
{
    QLockFile lock(lockFilePath());
    if (!lock.tryLock(5000))
        return; // ohne Registry-Eintrag läuft der Server trotzdem
    const nlohmann::json live = loadInstances();
    // Nächste freie Instanznummer (kleinste positive, von toten bereinigte Nummer).
    QSet<int> used;
    for (const auto &e : live)
        if (e.contains("name") && e["name"].is_string()) {
            const std::string n = e["name"].get<std::string>();
            if (n.rfind("skyview-", 0) == 0)
                used.insert(QString::fromStdString(n.substr(8)).toInt());
        }
    int n = 1;
    while (used.contains(n))
        ++n;
    m_instanceName = QStringLiteral("skyview-%1").arg(n);
    const nlohmann::json entry = {{"name", m_instanceName.toStdString()},
                                   {"pid", QCoreApplication::applicationPid()},
                                   {"port", port},
                                   {"url", "http://127.0.0.1:" + std::to_string(port) + "/mcp"}};
    nlohmann::json next = live;
    next.push_back(entry);
    saveInstances(next);
}

void McpServer::unregisterInstance()
{
    if (m_instanceName.isEmpty())
        return;
    QLockFile lock(lockFilePath());
    if (!lock.tryLock(5000))
        return;
    nlohmann::json next = nlohmann::json::array();
    for (const auto &e : loadInstances()) {
        const qint64 pid = e.value("pid", qint64(0));
        if (pid != QCoreApplication::applicationPid())
            next.push_back(e);
    }
    saveInstances(next);
    m_instanceName.clear();
}

void McpServer::start(MainWindow *window)
{
    if (m_running.load())
        return;
    m_running = true;
    // Bridge lebt im GUI-Thread (parent = window) → queued-Aufrufe landen dort.
    auto *bridge = new McpBridge(window, window);

#if defined(SKYVIEW_MCP_STDIO)
    // 1) stdio-Transport im eigenen Thread (blockierender run()).
    //    Nur wenn per CMake SKYVIEW_MCP_STDIO=ON (Default OFF auf Windows: das SDK
    //    kompiliert stdio_transport.cpp dort nicht, siehe CMakeLists.txt).
    m_thread = QThread::create([this, bridge] {
        auto server = createServer(bridge);
        server->run(std::make_unique<mcp::StdioTransport>());
        m_running = false;
    });
    m_thread->setObjectName(QStringLiteral("mcp-stdio"));
    connect(m_thread, &QThread::finished, m_thread, &QThread::deleteLater);
    m_thread->start();
#endif

    // 2) AG9: HTTP nur auf Loopback (127.0.0.1), Pfad /mcp, pro Instanz ein
    //    freier OS-assigned Port (port = 0). Der Host verwaltet Sessions selbst
    //    (je Session frischer mcp::Server).
    m_host = std::make_unique<mcp::HttpServerHost>(
        mcp::Implementation{.name = "skyview", .version = runtimeVersion()},
        mcp::HttpServerHost::Options{.host = "127.0.0.1", .port = 0, .path = "/mcp"},
        [bridge](mcp::Server &s) { registerTools(s, bridge); });
    m_host->start();
    // Instanz als skyview-<n> in der Endpoint-Registry veröffentlichen.
    registerInstance(m_host->port());
}

void McpServer::stop()
{
    if (m_host) {
        m_host->stop();
        m_host.reset();
    }
    unregisterInstance(); // eigenen Eintrag aus der Registry entfernen
#if defined(SKYVIEW_MCP_STDIO)
    if (m_thread && m_thread->isRunning())
        m_thread->quit();
#endif
    m_running = false;
}
