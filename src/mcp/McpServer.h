#pragma once

// Phase 16 AG2/AG9: McpServer — MCP-Server-Lebenszyklus in src/mcp/.
// Transporte: stdio (QThread, per SKYVIEW_MCP_STDIO abschaltbar — Default OFF auf
// Windows, da stdio_transport.cpp des SDK POSIX-only ist) + HTTP auf 127.0.0.1
// (mcp::HttpServerHost, Loopback, pro Instanz OS-assigned Port; AG9),
// damit externe MCP-Clients (URL-basiert) eine laufende Instanz steuern können.
// Jede Instanz trägt sich mit Namen skyview-<n> in die Endpoint-Registry
// ($XDG_RUNTIME_DIR/skyview-mcp.json) ein. Tool-Aufrufe werden an die
// McpBridge (GUI-Thread) delegiert.

#include <QObject>
#include <QPointer>
#include <atomic>
#include <memory>

namespace mcp { class Server; class HttpServerHost; }
class QThread;
class MainWindow;
class McpBridge;

class McpServer : public QObject
{
    Q_OBJECT
public:
    explicit McpServer(QObject *parent = nullptr);
    ~McpServer() override;

    // Startet stdio-Thread + HTTP-Loopback-Host (idempotent). window = GUI-Ziel der Bridge.
    void start(MainWindow *window);
    void stop();
    bool isRunning() const { return m_running.load(); }

    // AG9: HTTP-Loopback-Port (0 = aus), Instanzname skyview-<n>, Endpoint-Registry.
    int localPort() const;
    QString instanceName() const { return m_instanceName; }
    // $XDG_RUNTIME_DIR/skyview-mcp.json: {"instances":[{"name","pid","port","url"}, ...]}
    static QString endpointFilePath();

    // Erzeugt den mcp::Server mit allen registrierten Tools (testbar ohne run()).
    static std::unique_ptr<mcp::Server> createServer(McpBridge *bridge);

private:
    void registerInstance(int port);   // trägt skyview-<n> in die Registry ein
    void unregisterInstance();         // entfernt den eigenen Eintrag wieder

    QPointer<QThread> m_thread;                      // stdio
    std::unique_ptr<mcp::HttpServerHost> m_host;     // AG9: HTTP 127.0.0.1
    QString m_instanceName;                          // skyview-<n>
    std::atomic<bool> m_running{false};
};
