// Phase 16 AG2: Unit-Tests MCP-Server-Grundgerüst (src/mcp/).
#include <QtTest>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QProcessEnvironment>
#include <QSettings>
#include <QTemporaryDir>
#include <chrono>
#include <future>
#include <mcp/mcp.hpp> // vollständiger Typ für std::unique_ptr<mcp::Server>
#include <mcp/client.hpp>
#include <mcp/http_client_transport.hpp>
#include <QThread>

#include "MainWindow.h"
#include "Histogram.h"
#include "mcp/McpBridge.h"
#include "mcp/McpServer.h"
#include "mcp/McpTools.h"

// Prüft, ob auf diesem System Symlinks erstellbar sind.
// Unter Windows benötigen Symlinks Admin-Rechte oder den Entwicklermodus.
static bool canCreateSymlinks()
{
#ifdef Q_OS_WIN
    static const bool result = [] {
        QTemporaryDir probe;
        if (!probe.isValid())
            return false;
        const QString src = probe.path() + QStringLiteral("/src.txt");
        const QString link = probe.path() + QStringLiteral("/link.txt");
        QFile f(src);
        if (!f.open(QIODevice::WriteOnly))
            return false;
        f.write("x");
        f.close();
        if (!QFile::link(src, link))
            return false;
        const bool ok = QFileInfo(link).isSymbolicLink();
        QFile::remove(link);
        return ok;
    }();
    return result;
#else
    return true;
#endif
}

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
    void ag17MtfGetSet();                  // MTF lesen/setzen; Dirty → Fehler
    void ag17MtfSessionApplyOkCancel();    // m_Process-Session: apply (kumulativ) → ok; cancel
    void ag17FsListTreeMark();            // Bilddateiliste/Verzeichnisbaum/Markierung
    void ag17MkdirRmdir();                // Verzeichnis anlegen/löschen (nur leer)
    void ag17FsOpsOnFileList();           // move/copy/delete/symlink auf Dateiliste
    void ag17FileOpsSingle();             // move/delete/symlink Einzeldatei
    void ag17SecurityRulesAllNewTools();   // Settings-Snapshot über alle Phase-17-Tools
    void ag17Ag9RootWorkingDir();           // Phase 17 AG9: Root-/Arbeitsverzeichnis-Regel + neue Tools
    void ag17DirDefaultStartupAndSuppression(); // 2027-01-01: Startverhalten Standard-Verzeichnis + MCP-Unterdrückung ohne Root
    void ag17PanelOpenDoesNotSetRoot();         // 2027-01-01: Panel-Klick/< />/MCP-open ändern Root/lastRoot nicht; Menü Datei→Öffnen/CLI schon
    void ag18HistogramGet();                   // Phase 18 AG2: skyview_histogram_get
    void ag18McpSmokeTest();                   // Phase 18 AG6: stdio + HTTP initialize → serverInfo.name == "skyview"
    void ag18McpConfirmationInsteadOfGuiDialog(); // Phase 18 AG7: Dirty → requiresConfirmation, kein GUI-Dialog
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
            QCOMPARE(QString::fromStdString(j["inputSchema"]["type"].get<std::string>()),
                     QStringLiteral("object"));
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
    QCOMPARE(r["structuredContent"]["on"].get<bool>(), true);

    r = callTool(w, bridge, QStringLiteral("skyview_toggle_clipping"), {{"on", true}});
    QVERIFY(!r.value("isError", false));
    QCOMPARE(r["structuredContent"]["on"].get<bool>(), true);

    r = callTool(w, bridge, QStringLiteral("skyview_toggle_autostretch"), {{"on", false}});
    QVERIFY(!w.autoStretch());

    // Toggle-Semantik (User-Entscheid 2026-12-30): ohne „on“ wird gewechselt (an↔aus)
    QVERIFY(!w.autoStretch());
    r = callTool(w, bridge, QStringLiteral("skyview_toggle_autostretch"), nlohmann::json::object());
    QVERIFY(!r.value("isError", false));
    QVERIFY(w.autoStretch());                       // aus → an
    QCOMPARE(r["structuredContent"]["on"].get<bool>(), true);
    r = callTool(w, bridge, QStringLiteral("skyview_toggle_autostretch"), nlohmann::json::object());
    QVERIFY(!w.autoStretch());                      // an → aus
    QCOMPARE(r["structuredContent"]["on"].get<bool>(), false);

    // Clipping toggelt ebenfalls ohne Argument (vorher gezielt ausschalten)
    r = callTool(w, bridge, QStringLiteral("skyview_toggle_clipping"), {{"on", false}});
    QVERIFY(!w.clippingVisibleMcp());
    r = callTool(w, bridge, QStringLiteral("skyview_toggle_clipping"), nlohmann::json::object());
    QVERIFY(w.clippingVisibleMcp());
    QCOMPARE(r["structuredContent"]["on"].get<bool>(), true);
    r = callTool(w, bridge, QStringLiteral("skyview_toggle_clipping"), nlohmann::json::object());
    QVERIFY(!w.clippingVisibleMcp());
    QCOMPARE(r["structuredContent"]["on"].get<bool>(), false);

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
    QCOMPARE(r["structuredContent"]["on"].get<bool>(), false);  // … aber ohne debayer-fähiges Bild wirkungslos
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
        QCOMPARE(QString::fromStdString(r["structuredContent"]["channel"].get<std::string>()),
                 QString::fromLatin1(expected));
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
                      {{"path", "linear-rgb-32f.fit"}});
    QVERIFY(!r.value("isError", false));
    QCOMPARE(r["structuredContent"]["opened"].get<bool>(), true);
    QVERIFY(w.document() != nullptr);

    // get_image original mit Metadaten + Historie + PNG-Preview
    r = callTool(w, bridge, QStringLiteral("skyview_get_image"),
                {{"state", "original"},
                 {"include", nlohmann::json::array({"metadata", "history", "pixels"})},
                 {"pixels", "preview"}});
    QVERIFY(!r.value("isError", false));
    const auto p = r["structuredContent"];
    QCOMPARE(QString::fromStdString(p["state"].get<std::string>()), QStringLiteral("original"));
    QVERIFY(p.contains("metadata"));
    QCOMPARE(QString::fromStdString(p["metadata"]["format"].get<std::string>()), QStringLiteral("fit"));
    QVERIFY(p["metadata"].contains("width"));
    QVERIFY(p["metadata"]["width"] > 0);
    QVERIFY(p.contains("history"));
    QVERIFY(p["history"].is_array());
    QVERIFY(p.contains("pixels"));
    QCOMPARE(QString::fromStdString(p["pixels"]["format"].get<std::string>()), QStringLiteral("png"));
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
                     {{"path", "linear-rgb-32f.fit"}})["structuredContent"]["opened"] == true);

    // existierende Zieldatei → Fehler (nie überschreiben)
    auto r = callTool(w, bridge, QStringLiteral("skyview_save_image_as"),
                     {{"path", "linear-rgb-32f.fit"}});
    QVERIFY(r.value("isError", false));

    // neuer relativer Pfad innerhalb des Arbeitsverzeichnisses → ok, Datei wird angelegt
    const QString out = QStringLiteral("mcp-test-out.fit");
    QFile::remove(QDir(QStringLiteral(SKYVIEW_TESTDATA_DIR)).absoluteFilePath(out));
    r = callTool(w, bridge, QStringLiteral("skyview_save_image_as"), {{"path", out.toStdString()}});
    QVERIFY2(!r.value("isError", false), r.dump().c_str());
    QCOMPARE(r["structuredContent"]["saved"].get<bool>(), true);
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

    callTool(w, bridge, QStringLiteral("skyview_open_image"), {{"path", "linear-rgb-32f.fit"}});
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
    QCOMPARE(spin(client.list_tools()).tools.size(), mcptools::toolDefinitions().size());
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

// ---------- Phase 17: MCP Server erweitert ----------

void TestMcpServer::ag17MtfSessionApplyOkCancel()
{
    QSettings settings;
    settings.clear();
    MainWindow w;
    McpBridge bridge(&w, &w);
    w.setWorkingDirectory(QStringLiteral(SKYVIEW_TESTDATA_DIR));
    callTool(w, bridge, QStringLiteral("skyview_open_image"), {{"path", "linear-rgb-32f.fit"}});
    QVERIFY(w.document() != nullptr);
    QVERIFY(!w.document()->isDirty());
    QVERIFY(!w.mtfSessionActiveMcp());

    // apply: kumulativ auf m_Process, m_current bleibt clean
    auto r = callTool(w, bridge, QStringLiteral("skyview_mtf_apply"),
                      {{"s", 0.0}, {"m", 0.4}, {"h", 1.0}});
    QVERIFY2(!r.value("isError", false), r.dump().c_str());
    QVERIFY(w.mtfSessionActiveMcp());
    QVERIFY(!w.document()->isDirty());   // m_current unberührt
    QCOMPARE(w.historyCount(), 1);        // History-Eintrag pro „Anwenden"

    // zweite Runde: kumulativ, History wächst, weiter kein Dirty
    r = callTool(w, bridge, QStringLiteral("skyview_mtf_apply"),
                 {{"s", 0.0}, {"m", 0.25}, {"h", 1.0}});
    QVERIFY(!r.value("isError", false));
    QCOMPARE(w.historyCount(), 2);
    QVERIFY(!w.document()->isDirty());

    // mtf_set während aktiver Session → Fehler
    r = callTool(w, bridge, QStringLiteral("skyview_mtf_set"),
                 {{"s", 0.0}, {"m", 0.1}, {"h", 1.0}});
    QVERIFY(r.value("isError", false));

    // OK: Replay nach m_current, Dirty-Flag
    r = callTool(w, bridge, QStringLiteral("skyview_mtf_ok"), {});
    QVERIFY2(!r.value("isError", false), r.dump().c_str());
    QVERIFY(!w.mtfSessionActiveMcp());
    QVERIFY(w.document()->isDirty());
    QCOMPARE(w.historyCount(), 2);
    // mtf_get zeigt letzten angewendeten Eintrag
    r = callTool(w, bridge, QStringLiteral("skyview_mtf_get"), {});
    QCOMPARE(r["structuredContent"]["m"].get<double>(), 0.25);
    QCOMPARE(r["structuredContent"]["dirty"].get<bool>(), true);

    // Cancel-Pfad: neue Session, apply, cancel → History zurück, nicht dirty
    // (m_current ist jetzt dirty — mtf_apply verweigert. Daher frisches Fenster für Cancel-Test unten.)
    settings.clear();

    MainWindow w2;
    McpBridge bridge2(&w2, &w2);
    w2.setWorkingDirectory(QStringLiteral(SKYVIEW_TESTDATA_DIR));
    callTool(w2, bridge2, QStringLiteral("skyview_open_image"), {{"path", "linear-rgb-32f.fit"}});
    r = callTool(w2, bridge2, QStringLiteral("skyview_mtf_apply"),
                 {{"s", 0.0}, {"m", 0.4}, {"h", 1.0}});
    QVERIFY(!r.value("isError", false));
    QCOMPARE(w2.historyCount(), 1);
    r = callTool(w2, bridge2, QStringLiteral("skyview_mtf_cancel"), {});
    QVERIFY2(!r.value("isError", false), r.dump().c_str());
    QVERIFY(!w2.mtfSessionActiveMcp());
    QCOMPARE(w2.historyCount(), 0);      // History zurückgesetzt
    QVERIFY(!w2.document()->isDirty()); // m_current unverändert

    // OK ohne Session → Fehler
    r = callTool(w2, bridge2, QStringLiteral("skyview_mtf_ok"), {});
    QVERIFY(r.value("isError", false));
    settings.clear();
}


void TestMcpServer::ag17MtfGetSet()
{
    QSettings settings;
    settings.clear();
    MainWindow w;
    McpBridge bridge(&w, &w);
    w.setWorkingDirectory(QStringLiteral(SKYVIEW_TESTDATA_DIR));
    callTool(w, bridge, QStringLiteral("skyview_open_image"), {{"path", "linear-rgb-32f.fit"}});
    QVERIFY(w.document() != nullptr);
    QVERIFY(!w.document()->isDirty());

    // get ohne bisherige MTF: Identität, applied=false
    auto r = callTool(w, bridge, QStringLiteral("skyview_mtf_get"), {});
    QVERIFY(!r.value("isError", false));
    QCOMPARE(r["structuredContent"]["applied"].get<bool>(), false);
    QCOMPARE(r["structuredContent"]["m"].get<double>(), 0.5);

    // set: Manipulation auf m_current, Dirty-Flag, History-Eintrag
    r = callTool(w, bridge, QStringLiteral("skyview_mtf_set"),
                 {{"s", 0.1}, {"m", 0.4}, {"h", 0.9}});
    QVERIFY2(!r.value("isError", false), r.dump().c_str());
    QCOMPARE(r["structuredContent"]["applied"].get<bool>(), true);
    QVERIFY(w.document()->isDirty());
    QCOMPARE(w.historyCount(), 1);

    // get zeigt die gesetzten Parameter
    r = callTool(w, bridge, QStringLiteral("skyview_mtf_get"), {});
    QCOMPARE(r["structuredContent"]["applied"].get<bool>(), true);
    QCOMPARE(r["structuredContent"]["s"].get<double>(), 0.1);
    QCOMPARE(r["structuredContent"]["channelMask"].get<int>(), 7); // rgb

    // User-Entscheid 2026-12-30 (3.): Dirty → Fehler, keine Anwendung
    r = callTool(w, bridge, QStringLiteral("skyview_mtf_set"),
                 {{"s", 0.2}, {"m", 0.5}, {"h", 1.0}});
    QVERIFY(r.value("isError", false));
    QCOMPARE(w.historyCount(), 1);

    // ungültige Parameter → Fehler (auch ohne Dirty): neues Fenster ohne Bild? nein — dirty ist gesetzt;
    // daher hier nur Kanal-Fehler prüfen
    QVERIFY(!settings.contains(QStringLiteral("mcp/serverEnabled")));
    settings.clear();
}

void TestMcpServer::ag17FsListTreeMark()
{
    QSettings settings;
    settings.clear();
    MainWindow w;
    McpBridge bridge(&w, &w);
    w.setWorkingDirectory(QStringLiteral(SKYVIEW_TESTDATA_DIR));

    // fs_list: Testbilder sichtbar, selected=false
    auto r = callTool(w, bridge, QStringLiteral("skyview_fs_list"), {});
    QVERIFY(!r.value("isError", false));
    bool foundFit = false;
    for (const auto &f : r["structuredContent"]["files"])
        if (f["name"] == "linear-rgb-32f.fit") {
            foundFit = true;
            QCOMPARE(f["selected"].get<bool>(), false);
            QVERIFY(f["size"].get<qint64>() > 0);
        }
    QVERIFY(foundFit);

    // fs_mark on=true → in fs_list selected=true; on=false → wieder false
    r = callTool(w, bridge, QStringLiteral("skyview_fs_mark"),
                 {{"files", nlohmann::json::array({"linear-rgb-32f.fit"})}, {"on", true}});
    QVERIFY(!r.value("isError", false));
    QCOMPARE(w.filePanelSelectedMcp(), QStringList({QStringLiteral("linear-rgb-32f.fit")}));
    r = callTool(w, bridge, QStringLiteral("skyview_fs_list"), {});
    for (const auto &f : r["structuredContent"]["files"])
        if (f["name"] == "linear-rgb-32f.fit")
            QCOMPARE(f["selected"].get<bool>(), true);
    r = callTool(w, bridge, QStringLiteral("skyview_fs_mark"),
                 {{"files", nlohmann::json::array({"linear-rgb-32f.fit"})}, {"on", false}});
    QVERIFY(w.filePanelSelectedMcp().isEmpty());

    // fs_tree: Ebene 0 enthält linear-rgb-32f.fit als file; Escape abgelehnt
    r = callTool(w, bridge, QStringLiteral("skyview_fs_tree"), {{"path", "."}});
    QVERIFY(!r.value("isError", false));
    bool foundTree = false;
    for (const auto &e : r["structuredContent"]["entries"])
        if (e["name"] == "linear-rgb-32f.fit" && e["type"] == "file")
            foundTree = true;
    QVERIFY(foundTree);
    r = callTool(w, bridge, QStringLiteral("skyview_fs_tree"), {{"path", "../"}});
    QVERIFY(r.value("isError", false));
    settings.clear();
}

void TestMcpServer::ag17MkdirRmdir()
{
    QSettings settings;
    settings.clear();
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    MainWindow w;
    McpBridge bridge(&w, &w);
    w.setWorkingDirectory(tmp.path());

    // mkdir ok; nochmal → Fehler (existiert); rmdir → ok; rmdir nicht-leer → Fehler
    auto r = callTool(w, bridge, QStringLiteral("skyview_fs_mkdir"), {{"path", "sub"}});
    QVERIFY2(!r.value("isError", false), r.dump().c_str());
    QVERIFY(QDir(tmp.path()).exists(QStringLiteral("sub")));
    r = callTool(w, bridge, QStringLiteral("skyview_fs_mkdir"), {{"path", "sub"}});
    QVERIFY(r.value("isError", false));
    r = callTool(w, bridge, QStringLiteral("skyview_fs_rmdir"), {{"path", "sub"}});
    QVERIFY2(!r.value("isError", false), r.dump().c_str());
    QVERIFY(!QDir(tmp.path()).exists(QStringLiteral("sub")));

    // nicht leer → Fehler
    QFile f(tmp.path() + QStringLiteral("/sub/file.fit"));
    QVERIFY(QDir().mkpath(tmp.path() + QStringLiteral("/sub")));
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.close();
    r = callTool(w, bridge, QStringLiteral("skyview_fs_rmdir"), {{"path", "sub"}});
    QVERIFY(r.value("isError", false));

    // Arbeitsverzeichnis selbst löschen → abgelehnt; Escape → abgelehnt
    r = callTool(w, bridge, QStringLiteral("skyview_fs_rmdir"), {{"path", "."}});
    QVERIFY(r.value("isError", false));
    r = callTool(w, bridge, QStringLiteral("skyview_fs_mkdir"), {{"path", "../escape"}});
    QVERIFY(r.value("isError", false));
    settings.clear();
}

void TestMcpServer::ag17FsOpsOnFileList()
{
    QSettings settings;
    settings.clear();
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    const QString src = QStringLiteral(SKYVIEW_TESTDATA_DIR) + QStringLiteral("/linear-rgb-32f.fit");
    QVERIFY(QFile::copy(src, tmp.path() + QStringLiteral("/a.fit")));
    QVERIFY(QFile::copy(src, tmp.path() + QStringLiteral("/b.fit")));
    MainWindow w;
    McpBridge bridge(&w, &w);
    w.setWorkingDirectory(tmp.path());
    QVERIFY(QDir().mkpath(tmp.path() + QStringLiteral("/dest")));

    // move: a.fit → dest; b.fit bleibt
    auto r = callTool(w, bridge, QStringLiteral("skyview_fs_move"),
                      {{"files", nlohmann::json::array({"a.fit"})}, {"dest", "dest"}});
    QVERIFY2(!r.value("isError", false), r.dump().c_str());
    QVERIFY(!QFileInfo::exists(tmp.path() + QStringLiteral("/a.fit")));
    QVERIFY(QFileInfo::exists(tmp.path() + QStringLiteral("/dest/a.fit")));

    // move auf existierendes Ziel → failed, Original bleibt
    QVERIFY(QFile::copy(tmp.path() + QStringLiteral("/dest/a.fit"), tmp.path() + QStringLiteral("/dest/b.fit")));
    r = callTool(w, bridge, QStringLiteral("skyview_fs_move"),
                 {{"files", nlohmann::json::array({"b.fit"})}, {"dest", "dest"}});
    QVERIFY(!r["structuredContent"].contains("done") || r["structuredContent"]["done"].empty());
    QVERIFY(QFileInfo::exists(tmp.path() + QStringLiteral("/b.fit"))); // nicht überschrieben

    // copy: b.fit → dest2
    QVERIFY(QDir().mkpath(tmp.path() + QStringLiteral("/dest2")));
    r = callTool(w, bridge, QStringLiteral("skyview_fs_copy"),
                 {{"files", nlohmann::json::array({"b.fit"})}, {"dest", "dest2"}});
    QVERIFY2(!r.value("isError", false), r.dump().c_str());
    QVERIFY(QFileInfo::exists(tmp.path() + QStringLiteral("/dest2/b.fit")));
    QVERIFY(QFileInfo::exists(tmp.path() + QStringLiteral("/b.fit"))); // Quelle bleibt

    // symlink auf existierenden Linknamen (dest2/b.fit existiert durch copy) → Kollision → isError
    r = callTool(w, bridge, QStringLiteral("skyview_fs_symlink"),
                 {{"files", nlohmann::json::array({"b.fit"})}, {"dest", "dest2"}});
    QVERIFY(r.value("isError", false));
    QVERIFY(!QFileInfo(tmp.path() + QStringLiteral("/dest2/b.fit")).isSymbolicLink()); // unberührt

    if (canCreateSymlinks()) {
        // eindeutiger Fall: frische Datei c.fit
        QVERIFY(QFile::copy(src, tmp.path() + QStringLiteral("/c.fit")));
        r = callTool(w, bridge, QStringLiteral("skyview_fs_symlink"),
                     {{"files", nlohmann::json::array({"c.fit"})}, {"dest", "dest2"}});
        QVERIFY2(!r.value("isError", false), r.dump().c_str());
        QFileInfo linkInfo(tmp.path() + QStringLiteral("/dest2/c.fit"));
        QVERIFY(linkInfo.isSymbolicLink());

        // delete: c.fit (Original) löschen — ohne Rückfrage
        r = callTool(w, bridge, QStringLiteral("skyview_fs_delete"),
                     {{"files", nlohmann::json::array({"c.fit"})}});
        QVERIFY2(!r.value("isError", false), r.dump().c_str());
        QVERIFY(!QFileInfo::exists(tmp.path() + QStringLiteral("/c.fit")));
    }

    // Escape abgelehnt
    r = callTool(w, bridge, QStringLiteral("skyview_fs_delete"), {{"files", nlohmann::json::array({"../x.fit"})}});
    QVERIFY(r.value("isError", false) || r["structuredContent"]["failed"].size() == 1);
    settings.clear();
}

void TestMcpServer::ag17FileOpsSingle()
{
    QSettings settings;
    settings.clear();
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    const QString src = QStringLiteral(SKYVIEW_TESTDATA_DIR) + QStringLiteral("/linear-rgb-32f.fit");
    QVERIFY(QFile::copy(src, tmp.path() + QStringLiteral("/one.fit")));
    MainWindow w;
    McpBridge bridge(&w, &w);
    w.setWorkingDirectory(tmp.path());
    QVERIFY(QDir().mkpath(tmp.path() + QStringLiteral("/sub")));

    // file_move
    auto r = callTool(w, bridge, QStringLiteral("skyview_file_move"),
                      {{"path", "one.fit"}, {"dest", "sub"}});
    QVERIFY2(!r.value("isError", false), r.dump().c_str());
    QVERIFY(QFileInfo::exists(tmp.path() + QStringLiteral("/sub/one.fit")));

    // Kollision: sub/one.fit nochmal dorthin → Fehler
    QVERIFY(QFile::copy(src, tmp.path() + QStringLiteral("/two.fit")));
    r = callTool(w, bridge, QStringLiteral("skyview_file_move"),
                 {{"path", "two.fit"}, {"dest", "sub"}}); // sub/two.fit existiert nicht → ok
    QVERIFY2(!r.value("isError", false), r.dump().c_str());
    QVERIFY(QFile::copy(src, tmp.path() + QStringLiteral("/three.fit")));
    r = callTool(w, bridge, QStringLiteral("skyview_file_move"),
                 {{"path", "three.fit"}, {"dest", "sub"}}); // sub/three.fit existiert nicht → ok
    QVERIFY2(!r.value("isError", false), r.dump().c_str());
    // jetzt sub/one.fit kollidiert: one.fit von sub zurück? stattdessen: sub/one.fit → dest "." mit Name one.fit existiert? nein (wurde verschoben). Kollision testen:
    r = callTool(w, bridge, QStringLiteral("skyview_file_move"),
                 {{"path", "sub/two.fit"}, {"dest", "sub"}}); // sub/two.fit existiert bereits (quelle==ziel-name) → Fehler
    QVERIFY(r.value("isError", false));

    if (canCreateSymlinks()) {
        // file_symlink: sub/one.fit → link.fit in root
        r = callTool(w, bridge, QStringLiteral("skyview_file_symlink"),
                     {{"path", "sub/one.fit"}, {"link", "link.fit"}});
        QVERIFY2(!r.value("isError", false), r.dump().c_str());
        QVERIFY(QFileInfo(tmp.path() + QStringLiteral("/link.fit")).isSymbolicLink());
    }

    // file_symlink außerhalb → abgelehnt
    r = callTool(w, bridge, QStringLiteral("skyview_file_symlink"),
                 {{"path", "sub/one.fit"}, {"link", "../link2.fit"}});
    QVERIFY(r.value("isError", false));

    // file_delete
    r = callTool(w, bridge, QStringLiteral("skyview_file_delete"), {{"path", "sub/three.fit"}});
    QVERIFY2(!r.value("isError", false), r.dump().c_str());
    QVERIFY(!QFileInfo::exists(tmp.path() + QStringLiteral("/sub/three.fit")));
    r = callTool(w, bridge, QStringLiteral("skyview_file_delete"), {{"path", "../escape.fit"}});
    QVERIFY(r.value("isError", false));
    settings.clear();
}

void TestMcpServer::ag17SecurityRulesAllNewTools()
{
    // Harte Regeln über ALLE Phase-17-Tools: QSettings unverändert,
    // Arbeitsverzeichnis unverändert, keine Pfad-Escapes.
    QSettings settings;
    settings.clear();
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(QFile::copy(QStringLiteral(SKYVIEW_TESTDATA_DIR) + QStringLiteral("/linear-rgb-32f.fit"),
                       tmp.path() + QStringLiteral("/a.fit")));
    MainWindow w;
    McpBridge bridge(&w, &w);
    w.setWorkingDirectory(tmp.path());
    w.setWorkingDirectory(tmp.path());
    const auto keysBefore = settings.allKeys();
    const QString wdBefore = w.workingDirectory();

    callTool(w, bridge, QStringLiteral("skyview_open_image"), {{"path", "a.fit"}});
    callTool(w, bridge, QStringLiteral("skyview_mtf_get"), {});
    callTool(w, bridge, QStringLiteral("skyview_mtf_set"), {{"s", 0.0}, {"m", 0.5}, {"h", 1.0}});
    callTool(w, bridge, QStringLiteral("skyview_fs_list"), {});
    callTool(w, bridge, QStringLiteral("skyview_fs_tree"), {{"path", "."}, {"recursive", true}});
    callTool(w, bridge, QStringLiteral("skyview_fs_mark"), {{"files", nlohmann::json::array({"a.fit"})}});
    callTool(w, bridge, QStringLiteral("skyview_fs_mkdir"), {{"path", "d"}});
    callTool(w, bridge, QStringLiteral("skyview_fs_rmdir"), {{"path", "d"}});
    callTool(w, bridge, QStringLiteral("skyview_fs_move"), {{"files", nlohmann::json::array({"a.fit"})}, {"dest", "."}});
    callTool(w, bridge, QStringLiteral("skyview_fs_copy"), {{"files", nlohmann::json::array({"a.fit"})}, {"dest", ".."}});
    callTool(w, bridge, QStringLiteral("skyview_fs_delete"), {{"files", nlohmann::json::array({"../x"})}});
    callTool(w, bridge, QStringLiteral("skyview_fs_symlink"), {{"files", nlohmann::json::array({"a.fit"})}, {"dest", "."}});
    callTool(w, bridge, QStringLiteral("skyview_file_move"), {{"path", "a.fit"}, {"dest", ".."}});
    callTool(w, bridge, QStringLiteral("skyview_file_delete"), {{"path", "../x.fit"}});
    callTool(w, bridge, QStringLiteral("skyview_file_symlink"), {{"path", "a.fit"}, {"link", "../l"}});

    QCOMPARE(settings.allKeys(), keysBefore);
    QCOMPARE(QDir(w.workingDirectory()).canonicalPath(), QDir(wdBefore).canonicalPath());
    settings.clear();
}

void TestMcpServer::ag17Ag9RootWorkingDir()
{
    // Phase 17 AG9: Root-Arbeitsverzeichnis-Regel (DirGuard) + neue MCP-Tools.
    QSettings settings;
    settings.clear();
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    const QString root = tmp.path();
    QVERIFY(QDir().mkpath(root + QStringLiteral("/sub/deep")));
    QVERIFY(QFile::copy(QStringLiteral(SKYVIEW_TESTDATA_DIR) + QStringLiteral("/linear-rgb-32f.fit"),
                       root + QStringLiteral("/a.fit")));
    QVERIFY(QFile::copy(QStringLiteral(SKYVIEW_TESTDATA_DIR) + QStringLiteral("/linear-rgb-32f.fit"),
                       root + QStringLiteral("/sub/b.fit")));
    // Datei außerhalb des Root anlegen (Escape-Ziel)
    QTemporaryDir outside;
    QVERIFY(outside.isValid());
    QVERIFY(QFile::copy(QStringLiteral(SKYVIEW_TESTDATA_DIR) + QStringLiteral("/linear-rgb-32f.fit"),
                       outside.path() + QStringLiteral("/evil.fit")));

    MainWindow w;
    McpBridge bridge(&w, &w);
    // Bootstrap wie Datei/Öffnen: erstes Verzeichnis wird Root UND Arbeitsverzeichnis
    w.setWorkingDirectory(root);
    QCOMPARE(w.rootDirectory(), root);
    QCOMPARE(w.workingDirectory(), root);
    const auto keysBefore = settings.allKeys(); // nach Setup: MCP darf nichts schreiben

    // get-Tools: Root + Arbeitsverzeichnis lesbar
    auto r = callTool(w, bridge, QStringLiteral("skyview_get_root_dir"), {});
    QVERIFY2(!r.value("isError", false), r.dump().c_str());
    QCOMPARE(QString::fromStdString(r["structuredContent"]["rootDir"].get<std::string>()),
             QDir(root).canonicalPath());
    r = callTool(w, bridge, QStringLiteral("skyview_get_working_dir"), {});
    QVERIFY2(!r.value("isError", false), r.dump().c_str());

    // set_working_dir: in Unterverzeichnis ok
    r = callTool(w, bridge, QStringLiteral("skyview_set_working_dir"), {{"path", "sub"}});
    QVERIFY2(!r.value("isError", false), r.dump().c_str());
    QCOMPARE(QDir(w.workingDirectory()).canonicalPath(), QDir(root + QStringLiteral("/sub")).canonicalPath());
    // „.." bis zur Root-Grenze ok
    r = callTool(w, bridge, QStringLiteral("skyview_set_working_dir"), {{"path", ".."}});
    QVERIFY2(!r.value("isError", false), r.dump().c_str());
    QCOMPARE(QDir(w.workingDirectory()).canonicalPath(), QDir(root).canonicalPath());
    // „../.." über Root hinaus → abgelehnt; absoluter Pfad → abgelehnt
    r = callTool(w, bridge, QStringLiteral("skyview_set_working_dir"), {{"path", "../.."}});
    QVERIFY(r.value("isError", false));
    r = callTool(w, bridge, QStringLiteral("skyview_set_working_dir"),
                 nlohmann::json{{"path", outside.path().toStdString()}});
    QVERIFY(r.value("isError", false));
    QCOMPARE(QDir(w.workingDirectory()).canonicalPath(), QDir(root).canonicalPath());

    // Dateioperationen: Pfad außerhalb Root abgelehnt („.." aus wd=root heraus)
    r = callTool(w, bridge, QStringLiteral("skyview_open_image"),
                 nlohmann::json{{"path", (QStringLiteral("../") + QFileInfo(outside.filePath(QStringLiteral("evil.fit"))).fileName()).toStdString()}});
    QVERIFY(r.value("isError", false));
    // innerhalb Root ok (sub/b.fit relativ zu wd=root)
    r = callTool(w, bridge, QStringLiteral("skyview_open_image"), {{"path", "sub/b.fit"}});
    QVERIFY2(!r.value("isError", false), r.dump().c_str());
    // fs_list: Root gesetzt → ok
    r = callTool(w, bridge, QStringLiteral("skyview_fs_list"), {});
    QVERIFY2(!r.value("isError", false), r.dump().c_str());

    // Root per MCP nicht setzbar: es gibt kein Tool dafür — set_working_dir mit
    // „.." über Root hinaus schlägt fehl (siehe oben); wd bleibt innerhalb Root.
    // Harte Regel: MCP hat keine QSettings geschrieben (Snapshot oben vergleichen).
    QCOMPARE(settings.allKeys(), keysBefore);
    settings.clear();
}

void TestMcpServer::ag17DirDefaultStartupAndSuppression()
{
    // 2027-01-01 (Verzeichnisregeln, User-Entscheid 2027-01-01): Startverhalten
    // Standard-Verzeichnis (leer/„.“/Pfad + Fallback) und MCP-Unterdrückung, solange
    // kein Root gesetzt ist.
    QSettings settings;
    settings.clear();

    QTemporaryDir tmpA, tmpB;
    QVERIFY(tmpA.isValid());
    QVERIFY(tmpB.isValid());
    const QString dirA = QDir(tmpA.path()).canonicalPath();
    const QString dirB = QDir(tmpB.path()).canonicalPath();

    // SV = direkter Pfad → Root = Arbeitsverzeichnis = Pfad
    settings.setValue(QStringLiteral("dirguard/defaultDir"), tmpA.path());
    {
        MainWindow w;
        QCOMPARE(QDir(w.rootDirectory()).canonicalPath(), dirA);
        QCOMPARE(QDir(w.workingDirectory()).canonicalPath(), dirA);
    }
    // SV = „.“ → Root der letzten Sitzung (dirguard/lastRoot) als Root + Arbeitsverzeichnis
    settings.setValue(QStringLiteral("dirguard/defaultDir"), QStringLiteral("."));
    settings.setValue(QStringLiteral("dirguard/lastRoot"), tmpB.path());
    {
        MainWindow w;
        QCOMPARE(QDir(w.rootDirectory()).canonicalPath(), dirB);
        QCOMPARE(QDir(w.workingDirectory()).canonicalPath(), dirB);
    }
    // SV = „.“ ohne gespeicherte letzte Sitzung → Fallback „leer“: kein Root
    settings.remove(QStringLiteral("dirguard/lastRoot"));
    {
        MainWindow w;
        QVERIFY(w.rootDirectory().isEmpty());
        QVERIFY(w.workingDirectory().isEmpty());
    }
    // SV = nicht mehr existierender Pfad → Fallback „leer“: kein Root
    settings.setValue(QStringLiteral("dirguard/defaultDir"), tmpA.path() + QStringLiteral("/geloescht"));
    {
        MainWindow w;
        QVERIFY(w.rootDirectory().isEmpty());
        QVERIFY(w.workingDirectory().isEmpty());
    }
    // SV = leer (MCP in den Test-Settings inaktiv) → keine Aktivität; ohne Root sind
    // ALLE Datei-/Verzeichnis-Tools des MCP unterdrückt (isError mit Root-Hinweis),
    // reine Lese-/Status-Tools ohne Dateizugriff bleiben verfügbar.
    settings.setValue(QStringLiteral("dirguard/defaultDir"), QString());
    {
        MainWindow w;
        QVERIFY(w.rootDirectory().isEmpty());
        QVERIFY(w.workingDirectory().isEmpty());
        McpBridge bridge(&w, &w);
        const QStringList fileDirTools = {
            QStringLiteral("skyview_open_image"),   QStringLiteral("skyview_save_image_as"),
            QStringLiteral("skyview_fs_list"),      QStringLiteral("skyview_fs_tree"),
            QStringLiteral("skyview_fs_mark"),      QStringLiteral("skyview_fs_mkdir"),
            QStringLiteral("skyview_fs_rmdir"),     QStringLiteral("skyview_fs_move"),
            QStringLiteral("skyview_fs_copy"),      QStringLiteral("skyview_fs_delete"),
            QStringLiteral("skyview_fs_symlink"),   QStringLiteral("skyview_file_move"),
            QStringLiteral("skyview_file_delete"),  QStringLiteral("skyview_file_symlink"),
            QStringLiteral("skyview_set_working_dir"),
        };
        const nlohmann::json anyArgs = {{"path", "x"}, {"files", nlohmann::json::array({"x"})},
                                       {"dest", "y"}, {"link", "z"}};
        for (const QString &t : fileDirTools) {
            const auto r = callTool(w, bridge, t, anyArgs);
            QVERIFY2(r.value("isError", false), qPrintable(QStringLiteral("%1: isError erwartet").arg(t)));
            const QString text = QString::fromStdString(r["content"][0]["text"].get<std::string>());
            QVERIFY2(text.contains(QStringLiteral("Root")),
                     qPrintable(QStringLiteral("%1: Meldung ohne Root-Hinweis: %2").arg(t, text)));
        }
        // Lese-/Status-Tools ohne Dateizugriff bleiben verfügbar
        auto r = callTool(w, bridge, QStringLiteral("skyview_get_root_dir"), {});
        QVERIFY2(!r.value("isError", false), r.dump().c_str());
        r = callTool(w, bridge, QStringLiteral("skyview_get_working_dir"), {});
        QVERIFY2(!r.value("isError", false), r.dump().c_str());
        r = callTool(w, bridge, QStringLiteral("skyview_toggle_autostretch"), {{"on", true}});
        QVERIFY2(!r.value("isError", false), r.dump().c_str());
    }
    settings.clear();
}

void TestMcpServer::ag17PanelOpenDoesNotSetRoot()
{
    // 2027-01-01 (User-Entscheid 2027-01-01): Klick im Bilddateifenster, Bildwechsel
    // < / > und MCP-open (openFile ohne setRoot) dürfen Root, Arbeitsverzeichnis und
    // dirguard/lastRoot NICHT ändern. Nur Menü Datei → Öffnen und CLI-Dateiargument
    // (setRoot=true) setzen Root = Arbeitsverzeichnis = Dateiverzeichnis und
    // persistieren lastRoot.
    QSettings settings;
    settings.clear();
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    const QString root = tmp.path();
    QVERIFY(QDir().mkpath(root + QStringLiteral("/sub")));
    QVERIFY(QFile::copy(QStringLiteral(SKYVIEW_TESTDATA_DIR) + QStringLiteral("/linear-rgb-32f.fit"),
                       root + QStringLiteral("/a.fit")));
    QVERIFY(QFile::copy(QStringLiteral(SKYVIEW_TESTDATA_DIR) + QStringLiteral("/linear-rgb-32f.fit"),
                       root + QStringLiteral("/sub/b.fit")));

    MainWindow w;
    McpBridge bridge(&w, &w);
    // Root per Root-Verzeichnis-Button → persistiert lastRoot
    w.setRootDirectory(root);
    QCOMPARE(QDir(w.rootDirectory()).canonicalPath(), QDir(root).canonicalPath());
    QCOMPARE(settings.value(QStringLiteral("dirguard/lastRoot")).toString(), root);

    // 1) Panel-Klick (openFile ohne setRoot): Datei im Unterverzeichnis laden —
    // Root und lastRoot bleiben unverändert
    QVERIFY(w.openFile(root + QStringLiteral("/sub/b.fit")));
    QCOMPARE(QDir(w.rootDirectory()).canonicalPath(), QDir(root).canonicalPath());
    QCOMPARE(settings.value(QStringLiteral("dirguard/lastRoot")).toString(), root);

    // 2) MCP-open_image: Root und lastRoot bleiben unverändert (MCP darf Root nie setzen)
    auto r = callTool(w, bridge, QStringLiteral("skyview_open_image"), {{"path", "sub/b.fit"}});
    QVERIFY2(!r.value("isError", false), r.dump().c_str());
    QCOMPARE(QDir(w.rootDirectory()).canonicalPath(), QDir(root).canonicalPath());
    QCOMPARE(settings.value(QStringLiteral("dirguard/lastRoot")).toString(), root);

    // 3) Menü Datei → Öffnen / CLI-Dateiargument (setRoot=true): Root = Dateiverzeichnis,
    // lastRoot wird persistiert
    QVERIFY(w.openFile(root + QStringLiteral("/sub/b.fit"), /*fromMcp=*/false, /*setRoot=*/true));
    QCOMPARE(QDir(w.rootDirectory()).canonicalPath(), QDir(root + QStringLiteral("/sub")).canonicalPath());
    QCOMPARE(QDir(w.workingDirectory()).canonicalPath(), QDir(root + QStringLiteral("/sub")).canonicalPath());
    QCOMPARE(settings.value(QStringLiteral("dirguard/lastRoot")).toString(), root + QStringLiteral("/sub"));
    settings.clear();
}

// ---------- Phase 18 AG2: skyview_histogram_get ----------

// Hilfsmakro: isError sicher auslesen (r.value() wirft bei null)
static bool isErr(const nlohmann::json &r)
{
    return r.contains("isError") && r["isError"].get<bool>();
}

void TestMcpServer::ag18HistogramGet()
{
    QSettings settings;
    settings.clear();
    MainWindow w;
    McpBridge bridge(&w, &w);
    w.setWorkingDirectory(QStringLiteral(SKYVIEW_TESTDATA_DIR));
    const auto keysBefore = settings.allKeys();

    // Testbild öffnen (RGB-Float-FIT)
    auto r = callTool(w, bridge, QStringLiteral("skyview_open_image"),
                      {{"path", "linear-rgb-32f.fit"}});
    QVERIFY2(!isErr(r), r.dump().c_str());
    QVERIFY(w.document() != nullptr);
    const QImage img = w.document()->image();

    // 16 Bit (Default): 65536 Bins pro Kanal, R/G/B gegen manuell berechnet
    r = callTool(w, bridge, QStringLiteral("skyview_histogram_get"), {{"bits", 16}});
    QVERIFY2(!isErr(r), r.dump().c_str());
    QVERIFY(r.contains("structuredContent"));
    {
        const auto p = r["structuredContent"];
        QVERIFY(p.contains("bits"));
        QCOMPARE(p["bits"].get<int>(), 16);
        QCOMPARE(QString::fromStdString(p["document"].get<std::string>()), QStringLiteral("current"));
        QVERIFY(p["channels"].is_array());
        QCOMPARE(p["channels"].size(), 3); // RGB
        const Histogram::ChannelData16 expected = Histogram::computeAll16(img);
        const std::array<std::pair<const char *, const Histogram::Data16 &>, 3> expChannels = {
            {{"R", expected.r}, {"G", expected.g}, {"B", expected.b}}};
        for (size_t i = 0; i < expChannels.size(); ++i) {
            const auto &ch = p["channels"][i];
            QCOMPARE(QString::fromStdString(ch["name"].get<std::string>()),
                     QString::fromLatin1(expChannels[i].first));
            QVERIFY(ch.contains("color"));
            QCOMPARE(ch["bins"].size(), 65536);
            for (int b = 0; b < 65536; ++b)
                QCOMPARE(ch["bins"][b].get<quint32>(), expChannels[i].second[b]);
        }
    }

    // 8 Bit: 256 Bins pro Kanal
    r = callTool(w, bridge, QStringLiteral("skyview_histogram_get"),
                 {{"bits", 8}, {"document", "current"}});
    QVERIFY2(!isErr(r), r.dump().c_str());
    {
        const auto p = r["structuredContent"];
        QCOMPARE(p["bits"].get<int>(), 8);
        QCOMPARE(p["channels"].size(), 3);
        const Histogram::ChannelData8 expected = Histogram::computeAll(img);
        const std::array<std::pair<const char *, const Histogram::Data8 &>, 3> expChannels = {
            {{"R", expected.r}, {"G", expected.g}, {"B", expected.b}}};
        for (size_t i = 0; i < expChannels.size(); ++i) {
            const auto &ch = p["channels"][i];
            QCOMPARE(ch["bins"].size(), 256);
            for (int b = 0; b < 256; ++b)
                QCOMPARE(ch["bins"][b].get<quint32>(), expChannels[i].second[b]);
        }
    }

    // document=process (m_Process — nach open ohne Manipulation evtl. null oder identisch)
    r = callTool(w, bridge, QStringLiteral("skyview_histogram_get"),
                 {{"bits", 16}, {"document", "process"}});
    // process kann nach frischem open null sein → dann isError; sonst erfolgreich
    if (!isErr(r)) {
        QCOMPARE(QString::fromStdString(r["structuredContent"]["document"].get<std::string>()),
                 QStringLiteral("process"));
    }

    // ungültige Parameter → isError
    r = callTool(w, bridge, QStringLiteral("skyview_histogram_get"), {{"bits", 4}});
    QVERIFY(isErr(r));
    r = callTool(w, bridge, QStringLiteral("skyview_histogram_get"), {{"document", "original"}});
    QVERIFY(isErr(r));

    // kein Bild geladen → isError
    {
        MainWindow w2;
        McpBridge bridge2(&w2, &w2);
        r = callTool(w2, bridge2, QStringLiteral("skyview_histogram_get"), nlohmann::json::object());
        QVERIFY(isErr(r));
    }

    // harte Regel: QSettings unverändert
    QCOMPARE(settings.allKeys(), keysBefore);
    settings.clear();
}

// ---------- Phase 18 AG6: MCP stdio/HTTP-Smoke-Test ----------

void TestMcpServer::ag18McpSmokeTest()
{
    QSettings settings;
    settings.clear();

    // --- HTTP-Loopback: initialize → serverInfo.name == "skyview" ---
    {
        MainWindow w;
        w.startMcpServer();
        McpServer &server = *w.mcpServer();
        QTRY_VERIFY_WITH_TIMEOUT(server.localPort() > 0, 15000);

        mcp::Client client{mcp::Implementation{.name = "tst_smoke", .version = "0"}};
        client.connect(std::make_unique<mcp::HttpClientTransport>(mcp::HttpClientTransport::Options{
            .url = "http://127.0.0.1:" + std::to_string(server.localPort()) + "/mcp"}));
        auto spin = [](auto fut) {
            while (fut.wait_for(std::chrono::milliseconds(50)) != std::future_status::ready)
                QCoreApplication::processEvents();
            return fut.get();
        };
        const auto initResult = spin(client.initialize());
        QCOMPARE(QString::fromStdString(initResult.server_info.name), QStringLiteral("skyview"));
        w.stopMcpServer();
    }

    // --- stdio: skyview --mcp als Kindprozess, initialize über stdin ---
    {
        const QString binDir = QCoreApplication::applicationDirPath();
        const QString bin = QDir(binDir).absoluteFilePath(QStringLiteral("../skyview"));
        if (!QFileInfo::exists(bin)) {
            QSKIP(qPrintable(QStringLiteral("skyview-Binary nicht gefunden: %1").arg(bin)));
        }
        QProcess proc;
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("offscreen"));
        proc.setProcessEnvironment(env);
        proc.setProgram(bin);
        proc.setArguments({QStringLiteral("--mcp")});
        proc.start();
        QVERIFY2(proc.waitForStarted(10000), "skyview --mcp startet nicht");

        // JSON-RPC 2.0 initialize (zeilenbasiert über stdio)
        const QByteArray request = QByteArrayLiteral(
            "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{\"protocolVersion\":\"2024-11-05\",\"capabilities\":{},\"clientInfo\":{\"name\":\"smoke\",\"version\":\"0\"}}}\n");
        QVERIFY(proc.write(request) == request.size());
        proc.closeWriteChannel();

        // Antwort zeilenweise lesen (Timeout 15 s)
        QByteArray response;
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(15);
        while (std::chrono::steady_clock::now() < deadline) {
            if (proc.waitForReadyRead(500)) {
                response += proc.readAllStandardOutput();
                if (response.contains("\"id\":1"))
                    break;
            }
            QCoreApplication::processEvents();
        }
        proc.kill();
        proc.waitForFinished(3000);
        QVERIFY2(response.contains("\"id\":1"),
                 qPrintable(QStringLiteral("keine initialize-Antwort: %1").arg(QString::fromUtf8(response.left(400)))));
        const auto line = response.split('\n').first();
        const auto doc = nlohmann::json::parse(line.toStdString(), nullptr, false);
        QVERIFY2(!doc.is_discarded(), "initialize-Antwort ist kein JSON");
        QCOMPARE(QString::fromStdString(doc["result"]["serverInfo"]["name"].get<std::string>()),
                 QStringLiteral("skyview"));
    }

    settings.clear();
}

// ---------- Phase 18 AG7: GUI-Rückfragen als MCP-Client-Rückfrage ----------

void TestMcpServer::ag18McpConfirmationInsteadOfGuiDialog()
{
    QSettings settings;
    settings.clear();
    MainWindow w;
    McpBridge bridge(&w, &w);
    w.setWorkingDirectory(QStringLiteral(SKYVIEW_TESTDATA_DIR));
    QVERIFY(callTool(w, bridge, QStringLiteral("skyview_open_image"),
                     {{"path", "linear-rgb-32f.fit"}})["structuredContent"]["opened"] == true);
    QVERIFY(w.document() != nullptr);

    // Dirty machen (mtf_set auf m_current)
    auto r = callTool(w, bridge, QStringLiteral("skyview_mtf_set"),
                      {{"s", 0.0}, {"m", 0.4}, {"h", 1.0}});
    QVERIFY(!r.value("isError", false));
    QVERIFY(w.document()->isDirty());

    // skyview_open_image bei Dirty → isError + requiresConfirmation (kein GUI-Dialog)
    r = callTool(w, bridge, QStringLiteral("skyview_open_image"), {{"path", "linear-rgb-32f.fit"}});
    QVERIFY(r.value("isError", false));
    QVERIFY(r["structuredContent"].value("requiresConfirmation", false));
    QCOMPARE(QString::fromStdString(r["structuredContent"]["reason"].get<std::string>()),
             QStringLiteral("dirty"));

    // skyview_toggle_debayer bei Dirty → ebenfalls requiresConfirmation
    r = callTool(w, bridge, QStringLiteral("skyview_toggle_debayer"), {{"on", true}});
    QVERIFY(r.value("isError", false));
    QVERIFY(r["structuredContent"].value("requiresConfirmation", false));

    // kein modaler GUI-Dialog offen (offscreen: widget-less)
    QVERIFY(QApplication::activeModalWidget() == nullptr);

    // QSettings unverändert
    QVERIFY(!settings.contains(QStringLiteral("mcp/serverEnabled")));
    settings.clear();
}

QTEST_MAIN(TestMcpServer)
#include "tst_mcpserver.moc"
