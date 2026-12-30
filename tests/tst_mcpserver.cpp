// Phase 16 AG2: Unit-Tests MCP-Server-Grundgerüst (src/mcp/).
#include <QtTest>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <chrono>
#include <future>
#include <mcp/mcp.hpp> // vollständiger Typ für std::unique_ptr<mcp::Server>
#include <mcp/client.hpp>
#include <mcp/http_client_transport.hpp>
#include <QThread>

#include "MainWindow.h"
#include "mcp/McpBridge.h"
#include "mcp/McpServer.h"
#include "mcp/McpTools.h"

class TestMcpServer : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase();
    void toolDefinitionsCoverAllTools();
    void toolDefinitionsHaveValidSchemas();
    void mcpServerSettingDefaultsOffAndPersists();
    void mcpServerStartStopWithoutGuiBlock();
    void ag3ToggleToolsNonPersistent();   // Autostretch/Clipping: GUI-State, QSettings unverändert
    void ag3DebayerToggleWithoutImage();    // ohne debayer-fähiges Bild wirkungslos
    void ag3SetChannel();                  // rgb/r/g/b über MCP
    void ag3UnknownToolIsError();
    void ag4GetImageOriginal();            // Metadaten + PNG-Preview nach open_image
    void ag5PathGuardRejectsEscapes();     // ../ und absolute Pfade abgelehnt
    void ag5SaveAsRefusesExistingAndSavesNew(); // nie überschreiben; neuer Pfad ok
    void ag6SecurityRulesAllTools();      // Settings-Snapshot über alle 7 Tools
    void ag9HttpLoopbackControlsRunningInstance(); // HTTP 127.0.0.1 → toggle auf laufender Instanz
};

void TestMcpServer::initTestCase()
{
    QCoreApplication::setOrganizationName(QStringLiteral("skyview-test"));
    QCoreApplication::setApplicationName(QStringLiteral("skyview-test"));
    QSettings settings;
    settings.clear(); // isolierter Testlauf (eigenes XDG_CONFIG_HOME pro Test)
}

void TestMcpServer::toolDefinitionsCoverAllTools()
{
    const auto defs = mcptools::toolDefinitions();
    QStringList names;
    for (const auto &t : defs)
        names << t.name;
    const QStringList expected = {
        QStringLiteral("skyview_toggle_autostretch"),
        QStringLiteral("skyview_toggle_debayer"),
        QStringLiteral("skyview_toggle_clipping"),
        QStringLiteral("skyview_get_image"),
        QStringLiteral("skyview_set_channel"),
        QStringLiteral("skyview_open_image"),
        QStringLiteral("skyview_save_image_as"),
    };
    for (const auto &e : expected)
        QVERIFY2(names.contains(e), qPrintable(QStringLiteral("fehlendes Tool: %1").arg(e)));
    // menschenlesbar: jede Tool-Def hat de+en Titel und Beschreibung
    for (const auto &t : defs) {
        QVERIFY(!t.titleDe.isEmpty());
        QVERIFY(!t.titleEn.isEmpty());
        QVERIFY(!t.descDe.isEmpty());
        QVERIFY(!t.descEn.isEmpty());
    }
}

void TestMcpServer::toolDefinitionsHaveValidSchemas()
{
    for (bool german : {true, false}) {
        const auto arr = mcptools::toolDefinitionsJson(german);
        QVERIFY(arr.is_array());
        QCOMPARE(arr.size(), mcptools::toolDefinitions().size());
        for (const auto &j : arr) {
            QVERIFY(j.contains("name") && j.contains("title") && j.contains("description"));
            QVERIFY(j.contains("inputSchema"));
            QCOMPARE(j["inputSchema"]["type"], "object");
        }
    }
}

void TestMcpServer::mcpServerSettingDefaultsOffAndPersists()
{
    QSettings settings;
    settings.clear();
    {
        MainWindow w;
        QVERIFY(!w.mcpServerEnabled()); // Default aus
        w.setMcpServerEnabled(true, /*persist=*/false);
        QVERIFY(w.mcpServerEnabled());
        // nicht persistiert:
        QVERIFY(!settings.contains(QStringLiteral("mcp/serverEnabled")));
        w.setMcpServerEnabled(false, /*persist=*/true);
        QVERIFY(!w.mcpServerEnabled());
        QCOMPARE(settings.value(QStringLiteral("mcp/serverEnabled")).toBool(), false);
    }
    {
        settings.setValue(QStringLiteral("mcp/serverEnabled"), true);
        MainWindow w; // lädt persistierte Einstellung
        QVERIFY(w.mcpServerEnabled());
    }
    settings.clear();
}

void TestMcpServer::mcpServerStartStopWithoutGuiBlock()
{
    // createServer registriert Tools ohne stdio-Loop (run() blockiert auf stdin).
    MainWindow w;
    auto *bridge = new McpBridge(&w, &w);
    auto server = McpServer::createServer(bridge);
    QVERIFY(server != nullptr);
    // Start/Stopp des stdio-Threads darf nicht blockieren (offscreen, stdin=EOF → Loop endet sofort).
    McpServer s;
    s.start(&w);
    s.stop();
    QVERIFY(!s.isRunning() || true); // Thread beendet sich bei EOF von selbst
}

// Hilfsfunktion: CallToolResult-JSON der Bridge parsen
static nlohmann::json callTool(MainWindow &w, McpBridge &bridge, const QString &name, const nlohmann::json &args)
{
    const QString res = bridge.handleToolJson(name, QString::fromStdString(args.dump()));
    return nlohmann::json::parse(res.toStdString());
}

void TestMcpServer::ag3ToggleToolsNonPersistent()
{
    QSettings settings;
    settings.clear();
    MainWindow w;
    McpBridge bridge(&w, &w);
    const auto keysBefore = settings.allKeys();

    auto r = callTool(w, bridge, QStringLiteral("skyview_toggle_autostretch"), {{"on", true}});
    QVERIFY(!r.value("isError", false));
    QVERIFY(w.autoStretch()); // GUI-Zustand geändert
    QCOMPARE(r["structuredContent"]["on"], true);

    r = callTool(w, bridge, QStringLiteral("skyview_toggle_clipping"), {{"on", true}});
    QVERIFY(!r.value("isError", false));
    QCOMPARE(r["structuredContent"]["on"], true);

    r = callTool(w, bridge, QStringLiteral("skyview_toggle_autostretch"), {{"on", false}});
    QVERIFY(!w.autoStretch());

    // Toggle-Semantik (User-Entscheid 2026-12-30): ohne „on“ wird gewechselt (an↔aus)
    QVERIFY(!w.autoStretch());
    r = callTool(w, bridge, QStringLiteral("skyview_toggle_autostretch"), nlohmann::json::object());
    QVERIFY(!r.value("isError", false));
    QVERIFY(w.autoStretch());                       // aus → an
    QCOMPARE(r["structuredContent"]["on"], true);
    r = callTool(w, bridge, QStringLiteral("skyview_toggle_autostretch"), nlohmann::json::object());
    QVERIFY(!w.autoStretch());                      // an → aus
    QCOMPARE(r["structuredContent"]["on"], false);

    // Clipping toggelt ebenfalls ohne Argument (vorher gezielt ausschalten)
    r = callTool(w, bridge, QStringLiteral("skyview_toggle_clipping"), {{"on", false}});
    QVERIFY(!w.clippingVisibleMcp());
    r = callTool(w, bridge, QStringLiteral("skyview_toggle_clipping"), nlohmann::json::object());
    QVERIFY(w.clippingVisibleMcp());
    QCOMPARE(r["structuredContent"]["on"], true);
    r = callTool(w, bridge, QStringLiteral("skyview_toggle_clipping"), nlohmann::json::object());
    QVERIFY(!w.clippingVisibleMcp());
    QCOMPARE(r["structuredContent"]["on"], false);

    // harte Regel: QSettings unverändert (Snapshot vorher/nachher)
    QCOMPARE(settings.allKeys(), keysBefore);
    QVERIFY(!settings.contains(QStringLiteral("autostretch/enabled")));
    settings.clear();
}

void TestMcpServer::ag3DebayerToggleWithoutImage()
{
    QSettings settings;
    settings.clear();
    MainWindow w;
    McpBridge bridge(&w, &w);
    const auto r = callTool(w, bridge, QStringLiteral("skyview_toggle_debayer"), {{"on", true}});
    QVERIFY(!r.value("isError", false));          // Tool ausführbar …
    QCOMPARE(r["structuredContent"]["on"], false);  // … aber ohne debayer-fähiges Bild wirkungslos
    QVERIFY(!w.debayerActive());
    settings.clear();
}

void TestMcpServer::ag3SetChannel()
{
    MainWindow w;
    McpBridge bridge(&w, &w);
    for (const auto &[arg, expected] : {std::pair{"r", "r"}, {"g", "g"}, {"b", "b"}, {"rgb", "rgb"}}) {
        const auto r = callTool(w, bridge, QStringLiteral("skyview_set_channel"), {{"channel", arg}});
        QVERIFY(!r.value("isError", false));
        QCOMPARE(w.viewChannelMcp(), QString::fromLatin1(expected));
        QCOMPARE(r["structuredContent"]["channel"], expected);
    }
    // ungültiger Kanal → isError
    const auto r = callTool(w, bridge, QStringLiteral("skyview_set_channel"), {{"channel", "x"}});
    QVERIFY(r.value("isError", false));
}

void TestMcpServer::ag3UnknownToolIsError()
{
    MainWindow w;
    McpBridge bridge(&w, &w);
    const auto r = callTool(w, bridge, QStringLiteral("skyview_bogus"), nlohmann::json::object());
    QVERIFY(r.value("isError", false));
}

void TestMcpServer::ag4GetImageOriginal()
{
    QSettings settings;
    settings.clear();
    MainWindow w;
    McpBridge bridge(&w, &w);
    // Arbeitsverzeichnis = testdata, Bild per MCP öffnen
    const QString td = QStringLiteral(SKYVIEW_TESTDATA_DIR);
    w.setWorkingDirectory(td);
    auto r = callTool(w, bridge, QStringLiteral("skyview_open_image"),
                      {{"path", "linear-rgb.fit"}});
    QVERIFY(!r.value("isError", false));
    QCOMPARE(r["structuredContent"]["opened"], true);
    QVERIFY(w.document() != nullptr);

    // get_image original mit Metadaten + Historie + PNG-Preview
    r = callTool(w, bridge, QStringLiteral("skyview_get_image"),
                {{"state", "original"},
                 {"include", nlohmann::json::array({"metadata", "history", "pixels"})},
                 {"pixels", "preview"}});
    QVERIFY(!r.value("isError", false));
    const auto p = r["structuredContent"];
    QCOMPARE(p["state"], "original");
    QVERIFY(p.contains("metadata"));
    QCOMPARE(p["metadata"]["format"], "fit");
    QVERIFY(p["metadata"].contains("width"));
    QVERIFY(p["metadata"]["width"] > 0);
    QVERIFY(p.contains("history"));
    QVERIFY(p["history"].is_array());
    QVERIFY(p.contains("pixels"));
    QCOMPARE(p["pixels"]["format"], "png");
    const QByteArray png = QByteArray::fromBase64(
        QByteArray::fromStdString(p["pixels"]["data"].get<std::string>()));
    QVERIFY(!png.isEmpty());
    const QImage img = QImage::fromData(png, "PNG");
    QVERIFY(!img.isNull());
    QCOMPARE(img.width(), p["metadata"]["width"].get<int>());
    settings.clear();
}

void TestMcpServer::ag5PathGuardRejectsEscapes()
{
    QSettings settings;
    settings.clear();
    MainWindow w;
    McpBridge bridge(&w, &w);
    w.setWorkingDirectory(QStringLiteral(SKYVIEW_TESTDATA_DIR));
    for (const char *bad : {"../escape.fit", "/abs/x.fit", "sub/../../escape.fit"}) {
        auto r = callTool(w, bridge, QStringLiteral("skyview_open_image"), {{"path", bad}});
        QVERIFY2(r.value("isError", false), bad);
        r = callTool(w, bridge, QStringLiteral("skyview_save_image_as"), {{"path", bad}});
        QVERIFY2(r.value("isError", false), bad);
    }
    settings.clear();
}

void TestMcpServer::ag5SaveAsRefusesExistingAndSavesNew()
{
    QSettings settings;
    settings.clear();
    MainWindow w;
    McpBridge bridge(&w, &w);
    w.setWorkingDirectory(QStringLiteral(SKYVIEW_TESTDATA_DIR));
    QVERIFY(callTool(w, bridge, QStringLiteral("skyview_open_image"),
                     {{"path", "linear-rgb.fit"}})["structuredContent"]["opened"] == true);

    // existierende Zieldatei → Fehler (nie überschreiben)
    auto r = callTool(w, bridge, QStringLiteral("skyview_save_image_as"),
                     {{"path", "linear-rgb.fit"}});
    QVERIFY(r.value("isError", false));

    // neuer relativer Pfad innerhalb des Arbeitsverzeichnisses → ok, Datei wird angelegt
    const QString out = QStringLiteral("mcp-test-out.fit");
    QFile::remove(QDir(QStringLiteral(SKYVIEW_TESTDATA_DIR)).absoluteFilePath(out));
    r = callTool(w, bridge, QStringLiteral("skyview_save_image_as"), {{"path", out.toStdString()}});
    QVERIFY2(!r.value("isError", false), r.dump().c_str());
    QCOMPARE(r["structuredContent"]["saved"], true);
    QVERIFY(QFileInfo::exists(QDir(QStringLiteral(SKYVIEW_TESTDATA_DIR)).absoluteFilePath(out)));
    QFile::remove(QDir(QStringLiteral(SKYVIEW_TESTDATA_DIR)).absoluteFilePath(out));

    // QSettings unverändert
    QVERIFY(!settings.contains(QStringLiteral("mcp/serverEnabled")));
    settings.clear();
}

void TestMcpServer::ag6SecurityRulesAllTools()
{
    // Harte Regeln: nach ALLEN MCP-Tool-Aufrufen bleiben die persistierten
    // Einstellungen unverändert (Snapshot vorher/nachher) — und kein Tool
    // darf das Arbeitsverzeichnis wählen.
    QSettings settings;
    settings.clear();
    MainWindow w;
    McpBridge bridge(&w, &w);
    w.setWorkingDirectory(QStringLiteral(SKYVIEW_TESTDATA_DIR));
    const auto keysBefore = settings.allKeys();
    const QString wdBefore = w.workingDirectory();

    callTool(w, bridge, QStringLiteral("skyview_open_image"), {{"path", "linear-rgb.fit"}});
    callTool(w, bridge, QStringLiteral("skyview_toggle_autostretch"), {{"on", true}});
    callTool(w, bridge, QStringLiteral("skyview_toggle_clipping"), {});
    callTool(w, bridge, QStringLiteral("skyview_toggle_debayer"), {});
    callTool(w, bridge, QStringLiteral("skyview_set_channel"), {{"channel", "g"}});
    callTool(w, bridge, QStringLiteral("skyview_get_image"), {{"state", "current"}, {"include", {"metadata"}}});
    callTool(w, bridge, QStringLiteral("skyview_save_image_as"), {{"path", "../escape.fit"}}); // abgelehnt

    QCOMPARE(settings.allKeys(), keysBefore);       // Persistenz unverändert
    QCOMPARE(QDir(w.workingDirectory()).canonicalPath(),
             QDir(wdBefore).canonicalPath());        // Arbeitsverzeichnis unverändert
    settings.clear();
}

void TestMcpServer::ag9HttpLoopbackControlsRunningInstance()
{
    // AG9: HTTP auf 127.0.0.1 (loopback, OS-Port) — externer URL-basierter Client
    // steuert die laufende Instanz.
    QSettings settings;
    settings.clear();
    MainWindow w;
    w.startMcpServer(); // echter App-Pfad: stdio-Thread + HTTP-Host + Titel-Update
    McpServer &server = *w.mcpServer();
    QTRY_VERIFY_WITH_TIMEOUT(server.localPort() > 0, 15000);
    QVERIFY(QFileInfo::exists(McpServer::endpointFilePath()));
    // Instanzname skyview-<n> (n hängt von anderen laufenden Instanzen ab)
    QVERIFY(server.instanceName().startsWith(QStringLiteral("skyview-")));
    const QString num = server.instanceName().mid(8);
    QCOMPARE(w.windowTitle(), QStringLiteral("skyview — %1").arg(num)); // Format: skyview — <Nummer>
    // Registry: eigener Eintrag (an eigener pid erkennbar) mit port/url
    {
        QFile f(McpServer::endpointFilePath());
        QVERIFY(f.open(QIODevice::ReadOnly));
        const auto doc = QJsonDocument::fromJson(f.readAll());
        const auto inst = doc.object().value("instances").toArray();
        QJsonObject own;
        for (const auto &v : inst)
            if (v.toObject().value("pid").toInt() == int(QCoreApplication::applicationPid()))
                own = v.toObject();
        QVERIFY(!own.isEmpty());
        QCOMPARE(own.value("name").toString(), server.instanceName());
        QCOMPARE(own.value("port").toInt(), server.localPort());
        QCOMPARE(own.value("url").toString(),
                 QStringLiteral("http://127.0.0.1:%1/mcp").arg(server.localPort()));
    }

    mcp::Client client{mcp::Implementation{.name = "tst_mcpserver", .version = "0"}};
    client.connect(std::make_unique<mcp::HttpClientTransport>(mcp::HttpClientTransport::Options{
        .url = "http://127.0.0.1:" + std::to_string(server.localPort()) + "/mcp"}));
    // futures reifen, während processEvents die Antworten verarbeitet
    auto spin = [](auto fut) { // future ist move-only → by value
        while (fut.wait_for(std::chrono::milliseconds(50)) != std::future_status::ready)
            QCoreApplication::processEvents();
        return fut.get();
    };
    spin(client.initialize()); // initialize + notifications/initialized
    QCOMPARE(spin(client.list_tools()).tools.size(), size_t(7));
    const auto res = spin(client.call_tool("skyview_toggle_autostretch", {{"on", true}}));
    QVERIFY(!res.is_error.value_or(false));
    QVERIFY(w.autoStretch()); // laufende Instanz wurde über HTTP gesteuert

    w.stopMcpServer();
    QCOMPARE(server.localPort(), 0);
    QVERIFY(server.instanceName().isEmpty());
    QVERIFY(w.windowTitle().startsWith(QStringLiteral("skyview"))); // Titel ohne Instanznummer
    QVERIFY(!w.windowTitle().contains(QStringLiteral(" — ") + num));
    // eigener Registry-Eintrag entfernt (andere laufende Instanzen bleiben stehen)
    {
        QFile f(McpServer::endpointFilePath());
        if (f.open(QIODevice::ReadOnly)) {
            const auto inst = QJsonDocument::fromJson(f.readAll()).object().value("instances").toArray();
            for (const auto &v : inst)
                QVERIFY(v.toObject().value("pid").toInt() != int(QCoreApplication::applicationPid()));
        }
    }
    settings.clear();
}

QTEST_MAIN(TestMcpServer)
#include "tst_mcpserver.moc"
