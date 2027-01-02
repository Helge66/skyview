// skyview — Phase 1 (Release 0.01): GUI-Grundgerüst + FITS-Anzeige.
#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>
#include <QLocale>
#include <QSettings>

#include "MainWindow.h"

int main(int argc, char *argv[])
{
    // 2027-01-02: MCP-Client-Spawn (`--mcp`, z. B. Mistral Desktop) läuft headless
    // ohne DISPLAY → Qt-Platform „offscreen", sonst qFatal/abort beim Start der
    // QApplication (xcb-Plugin kann nicht initialisieren). Nur bei explizitem
    // --mcp; normaler GUI-Start (auch mit persistierter MCP-Checkbox) bleibt davon
    // unberührt.
    for (int i = 1; i < argc; ++i) {
        if (QLatin1String(argv[i]) == QLatin1String("--mcp")) {
            qputenv("QT_QPA_PLATFORM", "offscreen");
            break;
        }
    }

    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("skyview"));
    QApplication::setApplicationName(QStringLiteral("skyview"));

    // Programm-Icon (SVG, fallback PNG — resources/icons.qrc).
    QIcon icon(QStringLiteral(":/icons/icon.svg"));
    if (icon.isNull())
        icon = QIcon(QStringLiteral(":/icons/icon-256.png"));
    app.setWindowIcon(icon);

    // i18n-Scaffolding (AG1): Deutsch (Default) und Englisch, umstellbar
    // per --lang=de|en; die Wahl wird persistiert.
    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addOption({{QStringLiteral("l"), QStringLiteral("lang")},
                      QStringLiteral("Sprache (de|en)"),
                      QStringLiteral("lang"),
                      QStringLiteral("de")});
    // Phase 16 AG2: MCP-Server (stdio) unabhängig von der Checkbox starten.
    parser.addOption({QStringLiteral("mcp"),
                      QStringLiteral("MCP-Server (stdio) mit skyview starten")});
    parser.addPositionalArgument(QStringLiteral("file"),
                                 QStringLiteral("Zu öffnende Bilddatei (optional)"));
    parser.process(app);

    // Phase 9 AG3 (User-Entscheid 2026-12-19): Default = Systemspracheinstellung
    // (Fallback Deutsch); explizite Wahl (--lang oder Menü) wird persistiert und
    // gewinnt gegenüber dem System. Translatoren installiert MainWindow::initLanguage.
    QSettings settings;
    QString language;
    if (parser.isSet(QStringLiteral("lang"))) {
        language = parser.value(QStringLiteral("lang"));
        settings.setValue(QStringLiteral("language"), language);
    } else if (settings.contains(QStringLiteral("language"))) {
        language = settings.value(QStringLiteral("language")).toString();
    } else {
        const QString sys = QLocale::system().name().left(2); // z. B. "de_DE" -> "de"
        language = (sys == QStringLiteral("en")) ? QStringLiteral("en") : QStringLiteral("de");
    }
    MainWindow::initLanguage(language);

    MainWindow window;
    window.show();

    const QString file = parser.positionalArguments().value(0);
    if (!file.isEmpty())
        window.openFile(file, /*fromMcp=*/false, /*setRoot=*/true); // 2027-01-01: CLI-Dateiargument ("Öffnen mit") wie Menü Datei → Öffnen: setzt Root

    // Phase 16 AG2: MCP-Server starten, wenn --mcp gesetzt ODER die persistierte
    // Checkbox (Einstellungen → MCP → MCP Server) an ist.
    const bool mcpEnabled = parser.isSet(QStringLiteral("mcp"))
                            || settings.value(QStringLiteral("mcp/serverEnabled"), false).toBool();
    if (mcpEnabled)
        window.startMcpServer();

    // 2027-01-01 (Verzeichnisregeln, User-Entscheid 2027-01-01): leeres
    // Standard-Verzeichnis + aktiver MCP-Server (User-Start mit Checkbox oder
    // Start durch MCP-Client per --mcp/stdio bzw. http) → User-Prompt + Dialog
    // zum Setzen des Standard-Verzeichnisses; bis dahin sind MCP-Datei- und
    // Verzeichnisaktionen unterdrückt (DirGuard: root_not_set).
    window.promptStandardDirAtStartup(mcpEnabled);

    return app.exec();
}
