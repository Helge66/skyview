// Phase 16 AG3: McpBridge — Tool-Handler im GUI-Thread.
// AG3: Toggles (Autostretch/Debayer/Clipping, nicht-persistierend) + Kanalwahl.
// AG4/AG5 (get_image, open/save) folgen. Harte Regeln (nie QSettings schreiben,
// nie Arbeitsverzeichnis wählen) gelten code-seitig: hier gibt es keinen
// QSettings::setValue-Aufruf.
#include "McpBridge.h"
#include "MainWindow.h"
#include "DirGuard.h" // Phase 17 AG9: zentrale Root-/Arbeitsverzeichnis-Prüfung (ersetzt McpPathGuard-Aufrufe)
#include "OriginalDocument.h"

#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QStringList>
#include <algorithm>
#include <functional>

#include "IImageWriter.h" // PixelFormat
#include "ImageIO.h"       // Phase 17 AG2: supportedExtensions für fs_list/fs_tree
#include "Histogram.h"     // Phase 18 AG2: Histogramm-Berechnung

#include <nlohmann/json.hpp>

#include <mcp/protocol.hpp>

McpBridge::McpBridge(MainWindow *window, QObject *parent)
    : QObject(parent)
    , m_window(window)
{
}

QString McpBridge::handleToolJson(const QString &toolName, const QString &argsJson)
{
    nlohmann::json args = nlohmann::json::object();
    if (!argsJson.isEmpty())
        args = nlohmann::json::parse(argsJson.toStdString());

    mcp::CallToolResult result;
    auto ok = [&result](const nlohmann::json &payload) {
        result.content = {mcp::TextContent{.text = payload.dump()}};
        result.structured_content = payload;
    };
    auto err = [&result](const QString &msg) {
        result.content = {mcp::TextContent{.text = msg.toStdString()}};
        result.is_error = true;
    };
    // Phase 18 AG7: GUI-Rückfrage (QMessageBox) wird als Rückfrage an den
    // MCP-Client zurückgegeben — isError + strukturierte Antwort mit
    // „requiresConfirmation" (kein blockierender GUI-Dialog im MCP-Pfad).
    auto errConfirm = [&result](const QString &tool, const QString &reason, const QString &msg) {
        nlohmann::json p;
        p["tool"] = tool.toStdString();
        p["requiresConfirmation"] = true;
        p["reason"] = reason.toStdString();
        result.content = {mcp::TextContent{.text = msg.toStdString()}};
        result.structured_content = p;
        result.is_error = true;
    };

    // Phase 17 AG9: zentrale Pfad-Prüfung über DirGuard (Actor::Mcp) — relative Pfade
    // ab Arbeitsverzeichnis, kanonisches Ergebnis muss innerhalb des Root liegen.
    // 2027-01-01: errKeyOut liefert den Grund; bei leerem Root (root_not_set) sind
    // sämtliche Datei-/Verzeichnisaktionen unterdrückt (Startverhalten, User-Entscheid
    // 2027-01-01) — der MCP-Client bekommt eine klare Fehlermeldung.
    auto resolveMcp = [this](const QString &rel, QString *absOut, QString *errKeyOut = nullptr) {
        const DirCheck chk = dirguard::checkPathAccess(Actor::Mcp, m_window->rootDirectory(),
                                                       m_window->workingDirectory(), rel);
        if (errKeyOut)
            *errKeyOut = chk.errorKey;
        if (!chk.ok)
            return false;
        if (absOut)
            *absOut = chk.canonicalPath;
        return true;
    };
    // Fehlermeldung zur DirGuard-Prüfung: leeres Root = Unterdrückung (nur der User
    // setzt das Root per GUI), sonst „außerhalb des Root".
    auto guardError = [](const QString &errKey, const QString &rel) {
        if (errKey == QStringLiteral("root_not_set"))
            return QStringLiteral("Unterdrückt: kein Root-Arbeitsverzeichnis gesetzt — "
                                  "Datei-/Verzeichnisaktionen sind erst möglich, nachdem der User "
                                  "per GUI ein Root gesetzt hat: %1").arg(rel);
        return QStringLiteral("Abgelehnt: Pfad liegt außerhalb des Root-Arbeitsverzeichnisses: %1").arg(rel);
    };

    // Toggle-Semantik (User-Entscheid 2026-12-30): ohne „on“ wird der aktuelle
    // Zustand gewechselt (an↔aus); mit „on“ wird gezielt gesetzt.
    if (toolName == QStringLiteral("skyview_toggle_autostretch")) {
        const bool on = args.contains("on") ? args["on"].get<bool>() : !m_window->autoStretch();
        m_window->setAutoStretch(on, /*persist=*/false); // nie persistiert (Kernprinzip 13)
        nlohmann::json p;
        p["tool"] = "skyview_toggle_autostretch";
        p["on"] = m_window->autoStretch();
        ok(p);
    } else if (toolName == QStringLiteral("skyview_toggle_debayer")) {
        const bool on = args.contains("on") ? args["on"].get<bool>() : !m_window->debayerActive();
        // Phase 18 AG7: Dirty-Rückfrage als MCP-Client-Rückfrage (kein GUI-Dialog)
        if (MainWindow::hasUnsavedChanges(m_window->document())) {
            errConfirm(QStringLiteral("skyview_toggle_debayer"), QStringLiteral("dirty"),
                       QStringLiteral("Ungespeicherte Änderungen vorhanden — Debayer-Wechsel per MCP abgelehnt. "
                                      "requiresConfirmation: true (GUI-Rückfrage wird nicht aus MCP gestellt)."));
        } else {
            // Datei-Neuladen ohne Dirty-Rückfrage (loadFileUnchecked-Pfad intern)
            m_window->setDebayerActive(on);
            nlohmann::json p;
            p["tool"] = "skyview_toggle_debayer";
            p["on"] = m_window->debayerActive();
            ok(p);
        }
    } else if (toolName == QStringLiteral("skyview_toggle_clipping")) {
        const bool on = args.contains("on") ? args["on"].get<bool>() : !m_window->clippingVisibleMcp();
        m_window->setClippingVisibleMcp(on); // persist=false
        nlohmann::json p;
        p["tool"] = "skyview_toggle_clipping";
        p["on"] = m_window->clippingVisibleMcp();
        ok(p);
    } else if (toolName == QStringLiteral("skyview_set_channel")) {
        const QString channel = QString::fromStdString(args.value("channel", std::string("rgb")));
        if (!QStringList({QStringLiteral("rgb"), QStringLiteral("r"),
                         QStringLiteral("g"), QStringLiteral("b")}).contains(channel)) {
            err(QStringLiteral("Ungültiger Kanal: %1 (erlaubt: rgb, r, g, b)").arg(channel));
        } else {
            m_window->setViewChannelMcp(channel);
            nlohmann::json p;
            p["tool"] = "skyview_set_channel";
            p["channel"] = m_window->viewChannelMcp().toStdString();
            ok(p);
        }
    } else if (toolName == QStringLiteral("skyview_get_image")) {
        // Phase 16 AG4: Bildzustand lesen (m_current/m_Process/m_original).
        const std::string state = args.value("state", std::string("current"));
        if (state != "current" && state != "process" && state != "original") {
            err(QStringLiteral("Ungültiger state: %1 (erlaubt: current, process, original)")
                    .arg(QString::fromStdString(state)));
        } else {
            const ImageDocument *doc = state == "current"   ? m_window->document()
                                      : state == "process" ? m_window->processDocumentMcp()
                                                          : m_window->originalDocumentMcp();
            if (!doc) {
                err(QStringLiteral("Kein Bild geladen (state=%1).").arg(QString::fromStdString(state)));
            } else {
                nlohmann::json p;
                p["tool"] = "skyview_get_image";
                p["state"] = state;
                const auto include = args.value("include", nlohmann::json::array());
                const bool wantMeta = std::find(include.begin(), include.end(), "metadata") != include.end();
                const bool wantHist = std::find(include.begin(), include.end(), "history") != include.end();
                const bool wantPix = std::find(include.begin(), include.end(), "pixels") != include.end();
                if (wantMeta) {
                    nlohmann::json meta;
                    for (auto it = doc->metadata().constBegin(); it != doc->metadata().constEnd(); ++it)
                        meta[it.key().toStdString()] = it.value().toStdString();
                    meta["sourcePath"] = doc->sourcePath().toStdString();
                    meta["format"] = doc->format().toStdString();
                    meta["dirty"] = doc->isDirty();
                    meta["width"] = doc->image().width();
                    meta["height"] = doc->image().height();
                    meta["qimageFormat"] = int(doc->image().format());
                    meta["bitsPerChannel"] = bitsPerChannelOf(doc->image());
                    meta["debayerPossible"] = doc->debayerInfo().possible;
                    p["metadata"] = meta;
                }
                if (wantHist) {
                    nlohmann::json hist = nlohmann::json::array();
                    if (state == "original")
                        if (auto *orig = m_window->originalDocumentMcp())
                            for (int i = 0; i < orig->history().size(); ++i)
                                hist.push_back({{"index", i},
                                                {"description", orig->history().at(i).description().toStdString()}});
                    p["history"] = hist;
                }
                if (wantPix) {
                    const std::string mode = args.value("pixels", std::string("preview"));
                    const QImage img = doc->image();
                    if (mode == "preview") {
                        QByteArray png;
                        QBuffer buf(&png);
                        buf.open(QIODevice::WriteOnly);
                        img.save(&buf, "PNG");
                        p["pixels"] = {{"format", "png"}, {"encoding", "base64"},
                                       {"data", QString(png.toBase64()).toStdString()}};
                    } else if (mode == "raw") {
                        // verlustfrei inkl. HQ-Float (FPx4): Rohbytes des QImage
                        p["pixels"] = {{"format", "qimage-raw"}, {"qimageFormat", int(img.format())},
                                       {"width", img.width()}, {"height", img.height()},
                                       {"depth", img.depth()},
                                       {"bytesPerLine", img.bytesPerLine()},
                                       {"encoding", "base64"},
                                       {"data", QString(QByteArray::fromRawData(
                                                        reinterpret_cast<const char *>(img.constBits()),
                                                        qsizetype(img.sizeInBytes()))
                                                    .toBase64()).toStdString()}};
                    }
                    // mode "none": kein pixels-Feld
                }
                ok(p);
            }
        }
    } else if (toolName == QStringLiteral("skyview_open_image")) {
        // Phase 16 AG5: Einlesen — nur relativer Pfad innerhalb des Arbeitsverzeichnisses.
        const QString rel = QString::fromStdString(args.value("path", std::string()));
        QString abs, errKey;
        if (!resolveMcp(rel, &abs, &errKey))
            err(guardError(errKey, rel));
        else if (!QFileInfo::exists(abs))
            err(QStringLiteral("Datei nicht gefunden: %1").arg(rel));
        else if (MainWindow::hasUnsavedChanges(m_window->document())) {
            // Phase 18 AG7: Dirty-Rückfrage als MCP-Client-Rückfrage zurückgeben
            // (kein blockierender GUI-Dialog im MCP-Pfad).
            errConfirm(QStringLiteral("skyview_open_image"), QStringLiteral("dirty"),
                       QStringLiteral("Ungespeicherte Änderungen am aktuellen Bild — Öffnen per MCP abgelehnt. "
                                      "requiresConfirmation: true (GUI-Rückfrage wird nicht aus MCP gestellt). path=%1").arg(rel));
        } else if (!m_window->openFile(abs, /*fromMcp=*/true)) // ab hier nicht dirty → keine Rückfrage
            err(QStringLiteral("Öffnen fehlgeschlagen: %1").arg(rel));
        else {
            nlohmann::json p;
            p["tool"] = "skyview_open_image";
            p["path"] = rel.toStdString();
            p["opened"] = true;
            if (m_window->document())
                p["sourcePath"] = m_window->document()->sourcePath().toStdString();
            ok(p);
        }
    } else if (toolName == QStringLiteral("skyview_save_image_as")) {
        // Phase 16 AG5: „Speichern unter“ — nie überschreiben, nie Quelldatei, nie außerhalb.
        const QString rel = QString::fromStdString(args.value("path", std::string()));
        QString abs, errKey;
        if (!resolveMcp(rel, &abs, &errKey))
            err(guardError(errKey, rel));
        else if (!m_window->document())
            err(QStringLiteral("Kein Bild geladen — Speichern nicht möglich."));
        else if (QFileInfo::exists(abs))
            err(QStringLiteral("Zieldatei existiert bereits — Überschreiben ist nicht erlaubt: %1").arg(rel));
        else {
            PixelFormat pf = PixelFormat::Source;
            const std::string fmt = args.value("pixelFormat", std::string());
            if (fmt == "int8") pf = PixelFormat::Int8;
            else if (fmt == "int16") pf = PixelFormat::Int16;
            else if (fmt == "int32") pf = PixelFormat::Int32;
            else if (fmt == "float32") pf = PixelFormat::Float32;
            else if (fmt == "float64") pf = PixelFormat::Float64;
            if (!m_window->saveTo(abs, pf)) {
                err(QStringLiteral("Speichern fehlgeschlagen: %1").arg(rel));
            } else {
                nlohmann::json p;
                p["tool"] = "skyview_save_image_as";
                p["path"] = rel.toStdString();
                p["saved"] = true;
                ok(p);
                m_window->refreshFilePanel(); // neue Datei im Bilddateifenster anzeigen
            }
        }
    } else if (toolName == QStringLiteral("skyview_mtf_get")) {
        // Phase 17 AG1: zuletzt angewendete MTF lesen (History), sonst Identität.
        bool applied = false;
        const MtfStretch::Parameters p = m_window->mtfParametersMcp(&applied);
        nlohmann::json r;
        r["tool"] = "skyview_mtf_get";
        r["applied"] = applied;
        r["s"] = p.s;
        r["m"] = p.m;
        r["h"] = p.h;
        r["channelMask"] = m_window->mtfChannelMaskMcp();
        r["dirty"] = m_window->document() && m_window->document()->isDirty();
        ok(r);
    } else if (toolName == QStringLiteral("skyview_mtf_set")) {
        // Phase 17 AG1: MTF anwenden (Manipulation, Dirty-Flag wie OK).
        // User-Entscheid 2026-12-30 (3.): Dirty → Fehler, keine GUI-Rückfrage.
        const double s = args.value("s", 0.0);
        const double m = args.value("m", 0.5);
        const double h = args.value("h", 1.0);
        const QString channel = QString::fromStdString(args.value("channel", std::string("rgb")));
        if (!m_window->document()) {
            err(QStringLiteral("Kein Bild geladen — MTF nicht anwendbar."));
        } else if (m_window->document()->isDirty()) {
            err(QStringLiteral("Ungespeicherte Änderungen vorhanden (Dirty) — MTF per MCP abgelehnt."));
        } else if (!m_window->applyMtfMcp(s, m, h, channel)) {
            err(QStringLiteral("MTF abgelehnt: ungültige Parameter/Kanal oder laufende MTF-Sitzung."));
        } else {
            nlohmann::json r;
            r["tool"] = "skyview_mtf_set";
            r["applied"] = true;
            r["s"] = s;
            r["m"] = m;
            r["h"] = h;
            r["channel"] = channel.toStdString();
            r["dirty"] = m_window->document()->isDirty();
            ok(r);
        }
    } else if (toolName == QStringLiteral("skyview_mtf_apply")) {
        // Phase 17 AG1 (User-Entscheid 2026-12-30 (4.)): „Anwenden" auf m_Process (kumulativ).
        const double s = args.value("s", 0.0);
        const double m = args.value("m", 0.5);
        const double h = args.value("h", 1.0);
        const QString channel = QString::fromStdString(args.value("channel", std::string("rgb")));
        if (!m_window->document()) {
            err(QStringLiteral("Kein Bild geladen — MTF nicht anwendbar."));
        } else if (!m_window->applyMtfSessionMcp(s, m, h, channel)) {
            err(QStringLiteral("MTF-Anwenden abgelehnt: Dirty, laufende Sitzung oder ungültige Parameter."));
        } else {
            nlohmann::json r;
            r["tool"] = "skyview_mtf_apply";
            r["applied"] = true;
            r["s"] = s;
            r["m"] = m;
            r["h"] = h;
            r["channel"] = channel.toStdString();
            r["sessionActive"] = m_window->mtfSessionActiveMcp();
            r["dirty"] = m_window->document()->isDirty(); // bleibt false bis OK
            ok(r);
        }
    } else if (toolName == QStringLiteral("skyview_mtf_ok")) {
        if (!m_window->mtfSessionOkMcp()) {
            err(QStringLiteral("Keine aktive MTF-Session — OK nicht möglich."));
        } else {
            nlohmann::json r;
            r["tool"] = "skyview_mtf_ok";
            r["committed"] = true;
            r["sessionActive"] = false;
            r["dirty"] = m_window->document() && m_window->document()->isDirty();
            ok(r);
        }
    } else if (toolName == QStringLiteral("skyview_mtf_cancel")) {
        if (!m_window->mtfSessionCancelMcp()) {
            err(QStringLiteral("Keine aktive MTF-Session — Abbrechen nicht möglich."));
        } else {
            nlohmann::json r;
            r["tool"] = "skyview_mtf_cancel";
            r["cancelled"] = true;
            r["sessionActive"] = false;
            r["dirty"] = m_window->document() && m_window->document()->isDirty();
            ok(r);
        }
    } else if (toolName == QStringLiteral("skyview_fs_list")) {
        // Phase 17 AG2: Bilddateiliste des Arbeitsverzeichnisses (Nur-Lesezugriff).
        // Phase 17 AG9: ohne Root-Arbeitsverzeichnis ist kein dateibezogener Zugriff möglich.
        const QString wd = m_window->workingDirectory();
        if (m_window->rootDirectory().isEmpty()) {
            err(QStringLiteral("Unterdrückt: kein Root-Arbeitsverzeichnis gesetzt (Root setzt nur der User per GUI)."));
        } else if (wd.isEmpty()) {
            err(QStringLiteral("Kein Arbeitsverzeichnis gesetzt."));
        } else {
            const QStringList selected = m_window->filePanelSelectedMcp();
            nlohmann::json files = nlohmann::json::array();
            QStringList filters;
            for (const QString &ext : ImageIO::supportedExtensions())
                filters << QStringLiteral("*.") + ext;
            const QDir dir(wd);
            for (const QFileInfo &fi : dir.entryInfoList(filters, QDir::Files, QDir::Name)) {
                nlohmann::json f;
                f["name"] = fi.fileName().toStdString();
                f["selected"] = selected.contains(fi.fileName());
                f["size"] = fi.size();
                files.push_back(f);
            }
            nlohmann::json r;
            r["tool"] = "skyview_fs_list";
            r["files"] = files;
            ok(r);
        }
    } else if (toolName == QStringLiteral("skyview_fs_tree")) {
        // Phase 17 AG2: Verzeichnisbaum unterhalb eines relativen Pfads (Nur-Lesezugriff).
        const QString wd = m_window->workingDirectory();
        const QString rel = QString::fromStdString(args.value("path", std::string(".")));
        const bool recursive = args.value("recursive", false);
        QString abs, errKey;
        if (m_window->rootDirectory().isEmpty())
            err(QStringLiteral("Unterdrückt: kein Root-Arbeitsverzeichnis gesetzt (Root setzt nur der User per GUI)."));
        else if (wd.isEmpty())
            err(QStringLiteral("Kein Arbeitsverzeichnis gesetzt."));
        else if (!resolveMcp(rel, &abs, &errKey))
            err(guardError(errKey, rel));
        else if (!QFileInfo::exists(abs) || !QDir(abs).exists())
            err(QStringLiteral("Verzeichnis nicht gefunden: %1").arg(rel));
        else {
            QStringList filters;
            for (const QString &ext : ImageIO::supportedExtensions())
                filters << QStringLiteral("*.") + ext;
            nlohmann::json entries = nlohmann::json::array();
            std::function<void(const QString &, const QString &)> walk =
                [&](const QString &absDir, const QString &relDir) {
                    const QDir d(absDir);
                    for (const QFileInfo &fi : d.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
                        nlohmann::json e;
                        e["name"] = fi.fileName().toStdString();
                        e["type"] = "dir";
                        e["path"] = (relDir.isEmpty() ? fi.fileName()
                                                       : relDir + QLatin1Char('/') + fi.fileName()).toStdString();
                        entries.push_back(e);
                        if (recursive)
                            walk(fi.absoluteFilePath(), relDir.isEmpty() ? fi.fileName()
                                                                         : relDir + QLatin1Char('/') + fi.fileName());
                    }
                    for (const QFileInfo &fi : d.entryInfoList(filters, QDir::Files, QDir::Name)) {
                        nlohmann::json e;
                        e["name"] = fi.fileName().toStdString();
                        e["type"] = "file";
                        e["size"] = fi.size();
                        e["path"] = (relDir.isEmpty() ? fi.fileName()
                                                       : relDir + QLatin1Char('/') + fi.fileName()).toStdString();
                        entries.push_back(e);
                    }
                };
            walk(abs, rel == QStringLiteral(".") ? QString() : rel);
            nlohmann::json r;
            r["tool"] = "skyview_fs_tree";
            r["path"] = rel.toStdString();
            r["recursive"] = recursive;
            r["entries"] = entries;
            ok(r);
        }
    } else if (toolName == QStringLiteral("skyview_fs_mark")) {
        // Phase 17 AG2: Markierung der Bilddateiliste setzen/aufheben (nur Sitzung).
        const auto &files = args.value("files", nlohmann::json::array());
        const bool on = args.value("on", true);
        QStringList list;
        for (const auto &f : files)
            if (f.is_string())
                list << QString::fromStdString(f.get<std::string>());
        if (list.isEmpty()) {
            err(QStringLiteral("„files“ fehlt oder ist leer."));
        } else if (m_window->rootDirectory().isEmpty()) {
            // 2027-01-01: ohne Root sind sämtliche dateibezogenen Aktionen unterdrückt
            err(QStringLiteral("Unterdrückt: kein Root-Arbeitsverzeichnis gesetzt (Root setzt nur der User per GUI)."));
        } else {
            m_window->setFilePanelSelectionMcp(list, on);
            nlohmann::json r;
            r["tool"] = "skyview_fs_mark";
            r["on"] = on;
            nlohmann::json sel = nlohmann::json::array();
            for (const QString &s : m_window->filePanelSelectedMcp())
                sel.push_back(s.toStdString());
            r["selected"] = sel;
            ok(r);
        }
    } else if (toolName == QStringLiteral("skyview_fs_mkdir")) {
        // Phase 17 AG3: Unterverzeichnis anlegen (existiert bereits → Fehler).
        const QString rel = QString::fromStdString(args.value("path", std::string()));
        QString abs, errKey;
        if (!resolveMcp(rel, &abs, &errKey))
            err(guardError(errKey, rel));
        else if (QFileInfo::exists(abs))
            err(QStringLiteral("Existiert bereits — Überschreiben/Anlegen über existentem Pfad nicht erlaubt: %1").arg(rel));
        else if (!QDir().mkpath(abs))
            err(QStringLiteral("Anlegen fehlgeschlagen: %1").arg(rel));
        else {
            nlohmann::json r;
            r["tool"] = "skyview_fs_mkdir";
            r["path"] = rel.toStdString();
            r["created"] = true;
            ok(r);
            m_window->refreshFilePanel(); // neues Verzeichnis im Bilddateifenster anzeigen
        }
    } else if (toolName == QStringLiteral("skyview_fs_rmdir")) {
        // Phase 17 AG3: Verzeichnis löschen — nur wenn leer (kein rekursives Löschen).
        const QString rel = QString::fromStdString(args.value("path", std::string()));
        QString abs, errKey;
        if (!resolveMcp(rel, &abs, &errKey))
            err(guardError(errKey, rel));
        else if (abs == QDir(m_window->workingDirectory()).canonicalPath())
            err(QStringLiteral("Das Arbeitsverzeichnis selbst darf nicht gelöscht werden."));
        else if (!QDir(abs).exists())
            err(QStringLiteral("Verzeichnis nicht gefunden: %1").arg(rel));
        else if (!QDir(abs).isEmpty())
            err(QStringLiteral("Verzeichnis ist nicht leer — rekursives Löschen ist nicht vorgesehen: %1").arg(rel));
        else if (!QDir().rmdir(abs))
            err(QStringLiteral("Löschen fehlgeschlagen: %1").arg(rel));
        else {
            nlohmann::json r;
            r["tool"] = "skyview_fs_rmdir";
            r["path"] = rel.toStdString();
            r["removed"] = true;
            ok(r);
            m_window->refreshFilePanel(); // entferntes Verzeichnis aus dem Bilddateifenster entfernen
        }
    } else if (toolName == QStringLiteral("skyview_fs_move") || toolName == QStringLiteral("skyview_fs_copy")
               || toolName == QStringLiteral("skyview_fs_delete") || toolName == QStringLiteral("skyview_fs_symlink")) {
        // Phase 17 AG4: Dateioperationen auf einer expliziten Dateiliste
        // (User-Entscheid 2026-12-30 (3.)); dest nur bei move/copy/symlink.
        const QString wd = m_window->workingDirectory();
        const auto &filesJson = args.value("files", nlohmann::json::array());
        const bool needDest = toolName != QStringLiteral("skyview_fs_delete");
        const QString destRel = QString::fromStdString(args.value("dest", std::string()));
        QString destAbs, destErrKey;
        if (filesJson.empty()) {
            err(QStringLiteral("„files“ fehlt oder ist leer."));
        } else if (needDest && !resolveMcp(destRel, &destAbs, &destErrKey)) {
            err(guardError(destErrKey, destRel));
        } else if (needDest && !QDir(destAbs).exists()) {
            err(QStringLiteral("Zielverzeichnis nicht gefunden: %1").arg(destRel));
        } else {
            nlohmann::json done = nlohmann::json::array();
            nlohmann::json failed = nlohmann::json::array();
            for (const auto &fj : filesJson) {
                if (!fj.is_string()) {
                    failed.push_back({{"path", "?"}, {"error", "kein String"}});
                    continue;
                }
                const QString rel = QString::fromStdString(fj.get<std::string>());
                QString abs, errKey;
                if (!resolveMcp(rel, &abs, &errKey)) {
                    failed.push_back({{"path", rel.toStdString()},
                                      {"error", errKey == QStringLiteral("root_not_set")
                                                    ? "kein Root-Arbeitsverzeichnis gesetzt (Unterdrückung)"
                                                    : "außerhalb des Root-Arbeitsverzeichnisses"}});
                    continue;
                }
                if (!QFileInfo::exists(abs)) {
                    failed.push_back({{"path", rel.toStdString()}, {"error", "nicht gefunden"}});
                    continue;
                }
                const QString base = QFileInfo(abs).fileName();
                QString targetAbs;
                if (needDest)
                    targetAbs = destAbs + QLatin1Char('/') + base;
                bool okOp = false;
                QString errMsg;
                if (toolName == QStringLiteral("skyview_fs_delete")) {
                    okOp = QFile::remove(abs);
                    if (!okOp) errMsg = QStringLiteral("Löschen fehlgeschlagen");
                } else {
                    if (QFileInfo::exists(targetAbs)) {
                        errMsg = QStringLiteral("Ziel existiert bereits — nie überschreiben");
                    } else if (toolName == QStringLiteral("skyview_fs_move")) {
                        okOp = QFile::rename(abs, targetAbs);
                        if (!okOp) errMsg = QStringLiteral("Verschieben fehlgeschlagen");
                    } else if (toolName == QStringLiteral("skyview_fs_copy")) {
                        okOp = QFile::copy(abs, targetAbs);
                        if (!okOp) errMsg = QStringLiteral("Kopieren fehlgeschlagen");
                    } else { // fs_symlink: Ziel muss innerhalb auflösen (McpPathGuard auf die Quelldatei)
                        okOp = QFile::link(abs, targetAbs);
                        if (!okOp)
#ifdef Q_OS_WIN
                            errMsg = QStringLiteral("Symlink fehlgeschlagen (Windows: Admin oder Entwicklermodus nötig)");
#else
                            errMsg = QStringLiteral("Symlink fehlgeschlagen");
#endif
                    }
                }
                if (okOp)
                    done.push_back(rel.toStdString());
                else
                    failed.push_back({{"path", rel.toStdString()}, {"error", errMsg.toStdString()}});
            }
            if (!done.empty() || failed.empty()) {
                nlohmann::json r;
                r["tool"] = toolName.toStdString();
                r["done"] = done;
                if (!failed.empty())
                    r["failed"] = failed;
                ok(r);
                if (!done.empty())
                    m_window->refreshFilePanel(); // Bilddateifenster nach Dateioperationen aktualisieren
            } else {
                err(QStringLiteral("Alle Dateien fehlgeschlagen: %1")
                        .arg(QString::fromStdString(failed.dump())));
            }
        }
    } else if (toolName == QStringLiteral("skyview_file_move") || toolName == QStringLiteral("skyview_file_delete")
               || toolName == QStringLiteral("skyview_file_symlink")) {
        // Phase 17 AG5: Einzeldatei-Operationen innerhalb des Arbeitsverzeichnisses.
        const QString wd = m_window->workingDirectory();
        const QString rel = QString::fromStdString(args.value("path", std::string()));
        const bool isDelete = toolName == QStringLiteral("skyview_file_delete");
        const QString destRel = QString::fromStdString(args.value("dest", std::string()));
        const QString linkRel = QString::fromStdString(args.value("link", std::string()));
        QString abs, destAbs, linkAbs, errKey, destErrKey, linkErrKey;
        if (!resolveMcp(rel, &abs, &errKey))
            err(guardError(errKey, rel));
        else if (!QFileInfo::exists(abs))
            err(QStringLiteral("Datei nicht gefunden: %1").arg(rel));
        else if (toolName == QStringLiteral("skyview_file_move")
                 && (!resolveMcp(destRel, &destAbs, &destErrKey) || !QDir(destAbs).exists()))
            err(guardError(destErrKey, destRel));
        else if (toolName == QStringLiteral("skyview_file_symlink")
                 && !resolveMcp(linkRel, &linkAbs, &linkErrKey))
            err(guardError(linkErrKey, linkRel));
        else {
            bool okOp = false;
            QString errMsg;
            if (isDelete) {
                okOp = QFile::remove(abs);
                if (!okOp) errMsg = QStringLiteral("Löschen fehlgeschlagen");
            } else {
                const QString targetAbs = toolName == QStringLiteral("skyview_file_move")
                                              ? destAbs + QLatin1Char('/') + QFileInfo(abs).fileName()
                                              : linkAbs;
                if (QFileInfo::exists(targetAbs))
                    errMsg = QStringLiteral("Ziel existiert bereits — nie überschreiben");
                else if (toolName == QStringLiteral("skyview_file_move")) {
                    okOp = QFile::rename(abs, targetAbs);
                    if (!okOp) errMsg = QStringLiteral("Verschieben fehlgeschlagen");
                } else {
                    okOp = QFile::link(abs, targetAbs);
                    if (!okOp)
#ifdef Q_OS_WIN
                        errMsg = QStringLiteral("Symlink fehlgeschlagen (Windows: Admin oder Entwicklermodus nötig)");
#else
                        errMsg = QStringLiteral("Symlink fehlgeschlagen");
#endif
                }
            }
            if (!okOp) {
                err(QStringLiteral("%1: %2").arg(toolName, errMsg));
            } else {
                nlohmann::json r;
                r["tool"] = toolName.toStdString();
                r["path"] = rel.toStdString();
                r["done"] = true;
                ok(r);
                m_window->refreshFilePanel(); // Bilddateifenster nach Einzeldatei-Operation aktualisieren
            }
        }
    } else if (toolName == QStringLiteral("skyview_set_working_dir")) {
        // Phase 17 AG9: Arbeitsverzeichnis wechseln — nur stumpf innerhalb des
        // Root (DirGuard); das Root selbst kann per MCP nie gesetzt werden.
        const QString rel = QString::fromStdString(args.value("path", std::string()));
        if (m_window->rootDirectory().isEmpty()) {
            err(QStringLiteral("Unterdrückt: kein Root-Arbeitsverzeichnis gesetzt (Root setzt nur der User per GUI)."));
        } else if (!m_window->setWorkingDirectoryMcp(rel)) {
            err(QStringLiteral("Abgelehnt: Ziel liegt nicht innerhalb des Root-Arbeitsverzeichnisses (oder ist kein Verzeichnis): %1").arg(rel));
        } else {
            nlohmann::json r;
            r["tool"] = "skyview_set_working_dir";
            r["path"] = rel.toStdString();
            r["workingDir"] = m_window->workingDirectory().toStdString();
            ok(r);
        }
    } else if (toolName == QStringLiteral("skyview_get_working_dir")) {
        // Phase 17 AG9: Transparenz — aktuelles Arbeitsverzeichnis lesen.
        nlohmann::json r;
        r["tool"] = "skyview_get_working_dir";
        r["workingDir"] = QDir(m_window->workingDirectory()).canonicalPath().toStdString();
        ok(r);
    } else if (toolName == QStringLiteral("skyview_get_root_dir")) {
        // Phase 17 AG9: Transparenz — Root-Arbeitsverzeichnis lesen (nur User setzt es).
        nlohmann::json r;
        r["tool"] = "skyview_get_root_dir";
        r["rootDir"] = QDir(m_window->rootDirectory()).canonicalPath().toStdString();
        ok(r);
    } else if (toolName == QStringLiteral("skyview_histogram_get")) {
        // Phase 18 AG2: Histogramm des gewählten Dokuments (m_current/m_Process).
        const int bits = args.value("bits", 16);
        const std::string docName = args.value("document", std::string("current"));
        if (bits != 16 && bits != 8) {
            err(QStringLiteral("Ungültige Bittiefe: %1 (erlaubt: 16, 8)").arg(bits));
        } else if (docName != "current" && docName != "process") {
            err(QStringLiteral("Ungültiges document: %1 (erlaubt: current, process)")
                    .arg(QString::fromStdString(docName)));
        } else {
            const ImageDocument *doc = docName == "current" ? m_window->document()
                                                            : m_window->processDocumentMcp();
            if (!doc) {
                err(QStringLiteral("Kein Bild geladen (document=%1).").arg(QString::fromStdString(docName)));
            } else {
                const QImage img = doc->image();
                nlohmann::json channels = nlohmann::json::array();
                auto pushChannel = [&channels](const char *name, const char *color,
                                               const auto &bins) {
                    nlohmann::json b = nlohmann::json::array();
                    for (quint32 v : bins)
                        b.push_back(v);
                    channels.push_back({{"name", name}, {"color", color}, {"bins", b}});
                };
                if (bits == 16) {
                    const Histogram::ChannelData16 h = Histogram::computeAll16(img);
                    const bool mono = Histogram::isReplicatedMono(img)
                                      || img.format() == QImage::Format_Grayscale16;
                    if (mono) {
                        pushChannel("Mono", "#808080", h.mono);
                    } else {
                        pushChannel("R", "#ff0000", h.r);
                        pushChannel("G", "#00ff00", h.g);
                        pushChannel("B", "#0000ff", h.b);
                    }
                } else {
                    const Histogram::ChannelData8 h = Histogram::computeAll(img);
                    const bool mono = Histogram::isReplicatedMono(img)
                                      || img.format() == QImage::Format_Grayscale16;
                    if (mono) {
                        pushChannel("Mono", "#808080", h.mono);
                    } else {
                        pushChannel("R", "#ff0000", h.r);
                        pushChannel("G", "#00ff00", h.g);
                        pushChannel("B", "#0000ff", h.b);
                    }
                }
                nlohmann::json r;
                r["tool"] = "skyview_histogram_get";
                r["bits"] = bits;
                r["document"] = docName;
                r["channels"] = channels;
                ok(r);
            }
        }
    } else {
        err(QStringLiteral("Unbekanntes Tool: %1").arg(toolName));
    }

    nlohmann::json j = result;
    return QString::fromStdString(j.dump());
}
