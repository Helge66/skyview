// skyview — Phase 1 (Release 0.01): GUI-Grundgerüst + FITS-Anzeige.
#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>
#include <QLibraryInfo>
#include <QSettings>
#include <QTranslator>

#include "MainWindow.h"

int main(int argc, char *argv[])
{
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
    parser.addPositionalArgument(QStringLiteral("file"),
                                 QStringLiteral("Zu öffnende Bilddatei (optional)"));
    parser.process(app);

    QSettings settings;
    QString language = parser.value(QStringLiteral("lang"));
    if (parser.isSet(QStringLiteral("lang")))
        settings.setValue(QStringLiteral("language"), language);
    else
        language = settings.value(QStringLiteral("language"), QStringLiteral("de")).toString();

    QTranslator translator;
    if (translator.load(QStringLiteral(":/i18n/skyview_%1.qm").arg(language)))
        app.installTranslator(&translator);

    // Qt-Standard-Buttons (OK, Abbrechen, Ja, Nein …) lokalisieren —
    // tech-stack.md: Dialoge samt Buttons in der gewählten UI-Sprache.
    QTranslator qtTranslator;
    const QString qtTranslationsDir = QLibraryInfo::path(QLibraryInfo::TranslationsPath);
    if (qtTranslator.load(QStringLiteral("qtbase_%1.qm").arg(language), qtTranslationsDir))
        app.installTranslator(&qtTranslator);

    MainWindow window;
    window.show();

    const QString file = parser.positionalArguments().value(0);
    if (!file.isEmpty())
        window.openFile(file);

    return app.exec();
}
