#pragma once

// Phase 16 AG2/AG9: McpServer — MCP-Server-Lebenszyklus in src/mcp/.
// Transporte: stdio (QThread) + bei aktivem MCP lokaler Socket
// (QLocalServer: Unix-Domain-Socket Linux/macOS, Named Pipe Windows — AG9,
// User-Entscheid 2026-12-30), damit externe Clients eine laufende Instanz
// steuern können. Tool-Aufrufe werden an die McpBridge (GUI-Thread) delegiert.

#include <QObject>
#include <QPointer>
#include <QList>
#include <atomic>
#include <memory>
#include <thread>

namespace mcp { class Server; }
class QThread;
class QLocalServer;
class LocalSocketTransport;
class MainWindow;
class McpBridge;

class McpServer : public QObject
{
    Q_OBJECT
public:
    explicit McpServer(QObject *parent = nullptr);
    ~McpServer() override;

    // Startet stdio-Thread + lokalen Socket (idempotent). window = GUI-Ziel der Bridge.
    void start(MainWindow *window);
    void stop();
    bool isRunning() const { return m_running.load(); }

    // AG9: lokale Socket-Adresse (Server-Name/Pfad) — 0/leer = aus.
    QString localSocketName() const;
    static QString defaultSocketName();   // plattformüblich (RuntimeLocation/Temp)
    static QString endpointFilePath();     // Datei, in die der Socket-Name geschrieben wird

    // Erzeugt den mcp::Server mit allen registrierten Tools (testbar ohne run()).
    static std::unique_ptr<mcp::Server> createServer(McpBridge *bridge);

private:
    void startLocalSocket(McpBridge *bridge);

    QPointer<QThread> m_thread;                 // stdio
    QLocalServer *m_localServer = nullptr;       // AG9
    QList<QThread *> m_sessionThreads;           // AG9: je Client-Verbindung ein Thread (Event-Loop)
    QList<LocalSocketTransport *> m_sessionTransports;
    QList<std::thread *> m_sessionRunners;        // AG9: blockierendes server->run() je Session
    std::atomic<bool> m_running{false};
};
