// Phase 16 AG9: lokaler Socket-Transport (siehe Header).
// Threading: QLocalSocket/QSocketNotifier dürfen nur im Thread des Sockets
// benutzt werden — start()/send()/close() werden daher in diesen Thread
// marshalled (der MCP-Session-Thread ruft run() in einem std::thread).
#include "LocalSocketTransport.h"

#include <QThread>

#include <system_error>

LocalSocketTransport::LocalSocketTransport(QLocalSocket *socket, QObject *parent)
    : QObject(parent)
    , m_sock(socket)
{
    m_sock->setParent(this);
}

LocalSocketTransport::~LocalSocketTransport()
{
    close();
}

void LocalSocketTransport::start()
{
    if (QThread::currentThread() != thread()) {
        // Im Socket-Thread ausführen (dort laufen die Notifier).
        QMetaObject::invokeMethod(this, [this] { start(); }, Qt::QueuedConnection);
        return;
    }
    if (m_running.exchange(true))
        return;
    connect(m_sock, &QLocalSocket::readyRead, this, &LocalSocketTransport::readReady);
    connect(m_sock, &QLocalSocket::disconnected, this, [this] {
        m_running = false;
        if (m_closeCb)
            m_closeCb();
    });
    connect(m_sock, &QLocalSocket::errorOccurred, this, [this](QLocalSocket::LocalSocketError) {
        if (m_errCb)
            m_errCb(std::make_error_code(std::errc::io_error));
    });
}

void LocalSocketTransport::close()
{
    if (QThread::currentThread() != thread()) {
        QMetaObject::invokeMethod(this, [this] { close(); }, Qt::BlockingQueuedConnection);
        return;
    }
    if (!m_running.exchange(false))
        return;
    m_sock->disconnectFromServer();
}

std::error_code LocalSocketTransport::send(std::string_view frame)
{
    if (!m_running.load())
        return std::make_error_code(std::errc::not_connected);
    const QByteArray out = QByteArray(frame.data(), qsizetype(frame.size())) + '\n';
    if (QThread::currentThread() != thread()) {
        // Schreiben im Socket-Thread (QIODevice nicht thread-safe).
        QMetaObject::invokeMethod(m_sock, [this, out] { m_sock->write(out); m_sock->flush(); },
                                  Qt::BlockingQueuedConnection);
    } else {
        m_sock->write(out);
        m_sock->flush();
    }
    return {};
}

void LocalSocketTransport::readReady()
{
    m_buffer.append(m_sock->readAll());
    int idx;
    while ((idx = m_buffer.indexOf('\n')) >= 0) {
        const QByteArray line = m_buffer.left(idx);
        m_buffer.remove(0, idx + 1);
        if (!line.isEmpty() && m_msgCb)
            m_msgCb(std::string(line.constData(), size_t(line.size())));
    }
}
