// Phase 16 AG2: MCP-Tool-Definitionen (menschenlesbar, de/en).
#include "McpTools.h"

#include <QStringLiteral>

namespace mcptools {

static nlohmann::json objectSchema(std::initializer_list<std::pair<const std::string, nlohmann::json>> props,
                                   std::initializer_list<std::string> required = {})
{
    nlohmann::json s;
    s["type"] = "object";
    s["properties"] = props;
    s["required"] = required;
    s["additionalProperties"] = false;
    return s;
}

static nlohmann::json boolProp(const std::string &desc)
{
    return {{"type", "boolean"}, {"description", desc}};
}

std::vector<ToolDef> toolDefinitions()
{
    return {
        {QStringLiteral("skyview_toggle_autostretch"),
         QStringLiteral("Autostretch an/aus"),
         QStringLiteral("Toggle autostretch"),
         QStringLiteral("Toggelt den Autostretch-Toggle in der Werkzeugleiste: ohne „on“ wird der Zustand gewechselt (an↔aus), mit „on“ gezielt gesetzt (nicht-persistierend; persistierte Einstellungen werden nicht geändert)."),
         QStringLiteral("Toggles the autostretch toolbar button: without „on“ the state flips, with „on“ it is set explicitly (non-persistent; persisted settings are never changed)."),
         objectSchema({{"on", boolProp("optional; ohne Angabe wird getoggelt")}}, {})},
        {QStringLiteral("skyview_toggle_debayer"),
         QStringLiteral("Debayer an/aus"),
         QStringLiteral("Toggle debayer"),
         QStringLiteral("Toggelt den Debayer-Toggle: ohne „on“ Zustand wechseln, mit „on“ gezielt setzen; lädt die Bilddatei mit der neuen Debayer-Vorgabe neu (bei ungespeicherten Änderungen bleibt die Rückfrage in der GUI)."),
         QStringLiteral("Toggles the debayer toolbar button: without „on“ flip state, with „on“ set explicitly; reloads the image file with the new debayer setting (unsaved-changes prompt stays in the GUI)."),
         objectSchema({{"on", boolProp("optional; ohne Angabe wird getoggelt")}}, {})},
        {QStringLiteral("skyview_toggle_clipping"),
         QStringLiteral("Clipping an/aus"),
         QStringLiteral("Toggle clipping overlay"),
         QStringLiteral("Toggelt das Clipping-Overlay: ohne „on“ Zustand wechseln, mit „on“ gezielt setzen (nicht-persistierend)."),
         QStringLiteral("Toggles the clipping overlay: without „on“ flip state, with „on“ set explicitly (non-persistent)."),
         objectSchema({{"on", boolProp("optional; ohne Angabe wird getoggelt")}}, {})},
        {QStringLiteral("skyview_get_image"),
         QStringLiteral("Bildzustand lesen"),
         QStringLiteral("Read image state"),
         QStringLiteral("Liest den Bildinhalt: m_current, m_Process oder m_original — inklusive Metadaten, Manipulationshistorie (bei original) und Bilddaten (base64-PNG-Preview und/oder raw)."),
         QStringLiteral("Reads the image state: m_current, m_Process or m_original — including metadata, manipulation history (for original) and pixel data (base64 PNG preview and/or raw)."),
         objectSchema({{"state", {{"type", "string"}, {"enum", {"current", "process", "original"}}, {"description", "Welches Bilddokument gelesen wird"}}},
                        {"include", {{"type", "array"}, {"items", {{"type", "string"}, {"enum", {"metadata", "history", "pixels"}}}}}},
                        {"pixels", {{"type", "string"}, {"enum", {"none", "preview", "raw"}}, {"description", "Bilddaten: none/preview/raw"}}}},
                       {"state"})},
        {QStringLiteral("skyview_set_channel"),
         QStringLiteral("Farbkanal wählen"),
         QStringLiteral("Set color channel"),
         QStringLiteral("Schaltet die Anzeige auf RGB, R, G oder B um."),
         QStringLiteral("Switches the display to RGB, R, G or B."),
         objectSchema({{"channel", {{"type", "string"}, {"enum", {"rgb", "r", "g", "b"}}}}}, {"channel"})},
        {QStringLiteral("skyview_open_image"),
         QStringLiteral("Bild einlesen"),
         QStringLiteral("Open image"),
         QStringLiteral("Lädt eine Bilddatei ein — nur relativer Pfad innerhalb/unterhalb des Arbeitsverzeichnisses; das Arbeitsverzeichnis wird nie gewechselt."),
         QStringLiteral("Loads an image file — only a relative path inside/below the working directory; the working directory is never changed."),
         objectSchema({{"path", {{"type", "string"}, {"description", "Relativer Pfad unterhalb des Arbeitsverzeichnisses"}}}}, {"path"})},
        {QStringLiteral("skyview_save_image_as"),
         QStringLiteral("Speichern unter"),
         QStringLiteral("Save as"),
         QStringLiteral("Speichert das aktuelle Bild unter einem neuen Namen — nur relativer Pfad innerhalb/unterhalb des Arbeitsverzeichnisses; existierende Dateien werden nie überschrieben, die Quelldatei nie überschrieben."),
         QStringLiteral("Saves the current image under a new name — only a relative path inside/below the working directory; existing files are never overwritten, the source file never."),
         objectSchema({{"path", {{"type", "string"}, {"description", "Relativer Zielpfad unterhalb des Arbeitsverzeichnisses"}}},
                        {"format", {{"type", "string"}, {"description", "Ziel-Dateiformat (optional, Default = Einleseformat)"}}},
                        {"pixelFormat", {{"type", "string"}, {"description", "Ziel-Pixelformat (optional, Default = Quelle)"}}}},
                       {"path"})},
    };
}

nlohmann::json toolDefinitionsJson(bool german)
{
    nlohmann::json arr = nlohmann::json::array();
    for (const auto &t : toolDefinitions()) {
        nlohmann::json j;
        j["name"] = t.name.toStdString();
        j["title"] = (german ? t.titleDe : t.titleEn).toStdString();
        j["description"] = (german ? t.descDe : t.descEn).toStdString();
        j["inputSchema"] = t.schema;
        arr.push_back(std::move(j));
    }
    return arr;
}

} // namespace mcptools
