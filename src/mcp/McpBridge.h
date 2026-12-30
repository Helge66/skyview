#pragma once

// Phase 16 AG2: McpBridge — QObject im Qt-Hauptthread. Die MCP-Tool-Handler
// (stdio-Thread) rufen handleToolJson() per BlockingQueuedConnection auf, sodass
// GUI und MCP-Server nie gleichzeitig auf den Bildzustand zugreifen.
// Harte Regeln (nie QSettings schreiben, nie Arbeitsverzeichnis wählen, nie
// Quelldatei überschreiben) werden hier code-seitig eingehalten.

#include <QObject>
#include <QString>

class MainWindow;

class McpBridge : public QObject
{
    Q_OBJECT
public:
    explicit McpBridge(MainWindow *window, QObject *parent = nullptr);

    // Wird per QMetaObject::invokeMethod (BlockingQueuedConnection) aus dem
    // stdio-Thread aufgerufen. argsJson = serialisierte JSON-Argumente.
    // Rückgabe: serialisiertes mcp::CallToolResult (JSON).
    Q_INVOKABLE QString handleToolJson(const QString &toolName, const QString &argsJson);

private:
    MainWindow *m_window;
};
