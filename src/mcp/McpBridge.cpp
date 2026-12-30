// Phase 16 AG3: McpBridge — Tool-Handler im GUI-Thread.
// AG3: Toggles (Autostretch/Debayer/Clipping, nicht-persistierend) + Kanalwahl.
// AG4/AG5 (get_image, open/save) folgen. Harte Regeln (nie QSettings schreiben,
// nie Arbeitsverzeichnis wählen) gelten code-seitig: hier gibt es keinen
// QSettings::setValue-Aufruf.
#include "McpBridge.h"
#include "MainWindow.h"
#include "McpPathGuard.h"
#include "OriginalDocument.h"

#include <QBuffer>
#include <QFileInfo>
#include <QImage>
#include <algorithm>

#include "IImageWriter.h" // PixelFormat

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
        // Datei-Neuladen inkl. GUI-Rückfrage bei Dirty; ohne debayer-fähiges Bild wirkungslos.
        m_window->setDebayerActive(on);
        nlohmann::json p;
        p["tool"] = "skyview_toggle_debayer";
        p["on"] = m_window->debayerActive();
        ok(p);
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
        QString abs;
        if (!mcppathguard::resolveWithin(m_window->workingDirectory(), rel, &abs))
            err(QStringLiteral("Abgelehnt: Pfad liegt außerhalb des Arbeitsverzeichnisses: %1").arg(rel));
        else if (!QFileInfo::exists(abs))
            err(QStringLiteral("Datei nicht gefunden: %1").arg(rel));
        else if (!m_window->openFile(abs)) // Dirty-Rückfrage bleibt GUI-seitig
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
        QString abs;
        if (!mcppathguard::resolveWithin(m_window->workingDirectory(), rel, &abs))
            err(QStringLiteral("Abgelehnt: Pfad liegt außerhalb des Arbeitsverzeichnisses: %1").arg(rel));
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
            }
        }
    } else {
        err(QStringLiteral("Unbekanntes Tool: %1").arg(toolName));
    }

    nlohmann::json j = result;
    return QString::fromStdString(j.dump());
}
