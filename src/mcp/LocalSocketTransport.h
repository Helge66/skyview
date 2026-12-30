#pragma once

// Phase 16 AG9: lokaler Socket-Transport für MCP über QLocalSocket —
// Unix-Domain-Socket (Linux/macOS) bzw. Named Pipe (Windows), kein TCP.
// Newline-delimited JSON-RPC wie beim stdio-Transport.

#include <QLocalSocket>
#include <QObject>

#include <mcp/transport.hpp>

#include <atomic>
#include <string>

class LocalSocketTransport : public QObject, public mcp::Transport
{
    Q_OBJECT
public:
    // Übernimmt den Socket (Parent = this).
    explicit LocalSocketTransport(QLocalSocket *socket, QObject *parent = nullptr);
    ~LocalSocketTransport() override;

    void on_message(mcp::Transport::MessageCallback cb) override { m_msgCb = std::move(cb); }
    void on_error(mcp::Transport::ErrorCallback cb) override { m_errCb = std::move(cb); }
    void on_close(mcp::Transport::CloseCallback cb) override { m_closeCb = std::move(cb); }

    void start() override;
    void close() override;
    std::error_code send(std::string_view frame) override;
    bool is_open() const noexcept override { return m_running.load(); }

private:
    void readReady();

    QLocalSocket *m_sock;
    mcp::Transport::MessageCallback m_msgCb;
    mcp::Transport::ErrorCallback m_errCb;
    mcp::Transport::CloseCallback m_closeCb;
    QByteArray m_buffer;
    std::atomic<bool> m_running{false};
};
