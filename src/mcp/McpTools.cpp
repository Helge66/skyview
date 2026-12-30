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
        // ---- Phase 17: MCP Server erweitert ----
        {QStringLiteral("skyview_mtf_get"),
         QStringLiteral("MTF-Parameter lesen"),
         QStringLiteral("Read MTF parameters"),
         QStringLiteral("Liest die zuletzt angewendete MTF-Histogrammtransformation (Schwarzpunkt s, Mitteltöne m, Weißpunkt h, Kanalmaske) und das Dirty-Flag. Ohne bisherige MTF: Identität (s=0, m=0,5, h=1)."),
         QStringLiteral("Reads the last applied MTF histogram transformation (shadows s, midtones m, highlights h, channel mask) and the dirty flag. Without a previous MTF: identity (s=0, m=0.5, h=1)."),
         objectSchema({}, {})},
        {QStringLiteral("skyview_mtf_set"),
         QStringLiteral("MTF-Histogrammtransformation anwenden"),
         QStringLiteral("Apply MTF histogram transformation"),
         QStringLiteral("Wendet eine MTF-Histogrammtransformation auf das aktuelle Bild an (Manipulation, Dirty-Flag wie GUI-OK; nicht persistiert). Fehler bei Dirty-Flag oder laufender MTF-Sitzung — keine GUI-Rückfrage aus MCP. Kanal optional (rgb/r/g/b, Default rgb)."),
         QStringLiteral("Applies an MTF histogram transformation to the current image (manipulation, dirty flag like GUI OK; not persisted). Error on dirty flag or running MTF session — no GUI prompt from MCP. Channel optional (rgb/r/g/b, default rgb)."),
         objectSchema({{"s", {{"type", "number"}, {"description", "Schwarzpunkt 0..1"}}},
                        {"m", {{"type", "number"}, {"description", "Mitteltöne, exklusiv 0..1"}}},
                        {"h", {{"type", "number"}, {"description", "Weißpunkt 0..1"}}},
                        {"channel", {{"type", "string"}, {"enum", {"rgb", "r", "g", "b"}}, {"description", "Kanal (Default rgb)"}}}},
                       {"s", "m", "h"})},
        {QStringLiteral("skyview_mtf_apply"),
         QStringLiteral("MTF-Streckung anwenden (kumulativ, m_Process)"),
         QStringLiteral("Apply MTF stretch (cumulative, m_Process)"),
         QStringLiteral("„Anwenden” einer MTF-Histogrammtransformation: kumulativ auf m_Process (Sitzungs-Basis), History-Eintrag; m_current bleibt unberührt (kein Dirty-Flag) bis skyview_mtf_ok. Fehler bei Dirty oder laufender Sitzung."),
         QStringLiteral("„Apply” of an MTF histogram transformation: cumulative on m_Process (session base), history entry; m_current stays untouched (no dirty flag) until skyview_mtf_ok. Error on dirty or running session."),
         objectSchema({{"s", {{"type", "number"}, {"description", "Schwarzpunkt 0..1"}}},
                        {"m", {{"type", "number"}, {"description", "Mitteltöne, exklusiv 0..1"}}},
                        {"h", {{"type", "number"}, {"description", "Weißpunkt 0..1"}}},
                        {"channel", {{"type", "string"}, {"enum", {"rgb", "r", "g", "b"}}, {"description", "Kanal (Default rgb)"}}}},
                       {"s", "m", "h"})},
        {QStringLiteral("skyview_mtf_ok"),
         QStringLiteral("MTF-Session mit OK übernehmen"),
         QStringLiteral("Commit MTF session (OK)"),
         QStringLiteral("„OK” der MTF-Session: m_current wird per Replay (Original + History) neu erzeugt, Dirty-Flag gesetzt, Sitzung beendet. Fehler wenn keine Sitzung aktiv."),
         QStringLiteral("„OK” of the MTF session: m_current is rebuilt via replay (original + history), dirty flag set, session closed. Error if no session active."),
         objectSchema({}, {})},
        {QStringLiteral("skyview_mtf_cancel"),
         QStringLiteral("MTF-Session abbrechen"),
         QStringLiteral("Cancel MTF session"),
         QStringLiteral("„Abbrechen” der MTF-Session: History wird auf den Stand beim Sitzungsbeginn zurückgesetzt, Sitzung verworfen, m_current unverändert. Fehler wenn keine Sitzung aktiv."),
         QStringLiteral("„Cancel” of the MTF session: history is reset to the session start, session discarded, m_current unchanged. Error if no session active."),
         objectSchema({}, {})},
        {QStringLiteral("skyview_fs_list"),
         QStringLiteral("Bilddateiliste auslesen"),
         QStringLiteral("List image files"),
         QStringLiteral("Listet die Bilddateien des Arbeitsverzeichnisses (Name, Markierung, Größe in Bytes). Nur-Lesezugriff."),
         QStringLiteral("Lists the image files of the working directory (name, selection state, size in bytes). Read-only."),
         objectSchema({}, {})},
        {QStringLiteral("skyview_fs_tree"),
         QStringLiteral("Verzeichnisbaum auslesen"),
         QStringLiteral("Read directory tree"),
         QStringLiteral("Listet Verzeichnisse und Bilddateien unterhalb eines Unterverzeichnisses des Arbeitsverzeichnisses (relativer Pfad, Default „.“; rekursiv optional). Nur-Lesezugriff."),
         QStringLiteral("Lists directories and image files below a subdirectory of the working directory (relative path, default „.“; recursive optional). Read-only."),
         objectSchema({{"path", {{"type", "string"}, {"description", "Relativer Pfad unterhalb des Arbeitsverzeichnisses (Default „.“)"}}},
                        {"recursive", boolProp("optional; Default false = nur eine Ebene")}}, {})},
        {QStringLiteral("skyview_fs_mark"),
         QStringLiteral("Bilddateien markieren/demarkieren"),
         QStringLiteral("Mark/unmark image files"),
         QStringLiteral("Setzt oder hebt die Markierung von Bilddateien der Bilddateiliste auf (nur Sitzung, nicht persistiert). „on“ Default true; mit on=false werden die Dateien demarkiert."),
         QStringLiteral("Sets or clears the selection of image files in the file panel (session only, not persisted). „on“ defaults to true; with on=false the files are deselected."),
         objectSchema({{"files", {{"type", "array"}, {"items", {{"type", "string"}}}, {"description", "Dateinamen relativ zum Arbeitsverzeichnis"}}},
                        {"on", boolProp("optional; Default true = markieren")}},
                       {"files"})},
        {QStringLiteral("skyview_fs_mkdir"),
         QStringLiteral("Unterverzeichnis anlegen"),
         QStringLiteral("Create subdirectory"),
         QStringLiteral("Legt ein Unterverzeichnis innerhalb des Arbeitsverzeichnisses an. Existiert es bereits → Fehler (nie überschreiben)."),
         QStringLiteral("Creates a subdirectory inside the working directory. If it already exists → error (never overwrite)."),
         objectSchema({{"path", {{"type", "string"}, {"description", "Relativer Pfad unterhalb des Arbeitsverzeichnisses"}}}}, {"path"})},
        {QStringLiteral("skyview_fs_rmdir"),
         QStringLiteral("Verzeichnis löschen (nur leer)"),
         QStringLiteral("Remove directory (empty only)"),
         QStringLiteral("Löscht ein Verzeichnis innerhalb des Arbeitsverzeichnisses — nur wenn leer (kein rekursives Löschen). Nicht leer oder nicht gefunden → Fehler."),
         QStringLiteral("Removes a directory inside the working directory — only if empty (no recursive delete). Not empty or not found → error."),
         objectSchema({{"path", {{"type", "string"}, {"description", "Relativer Pfad unterhalb des Arbeitsverzeichnisses"}}}}, {"path"})},
        {QStringLiteral("skyview_fs_move"),
         QStringLiteral("Bilddateien verschieben"),
         QStringLiteral("Move image files"),
         QStringLiteral("Verschiebt Bilddateien (Dateiliste „files“, relativ zum Arbeitsverzeichnis) in das Zielverzeichnis „dest“ (relativ, innerhalb des Arbeitsverzeichnisses). Existiert das Ziel bereits → Fehler (nie überschreiben)."),
         QStringLiteral("Moves image files (list „files“, relative to the working directory) into the target directory „dest“ (relative, inside the working directory). If the target exists → error (never overwrite)."),
         objectSchema({{"files", {{"type", "array"}, {"items", {{"type", "string"}}}}},
                        {"dest", {{"type", "string"}, {"description", "Zielverzeichnis, relativ unterhalb des Arbeitsverzeichnisses"}}}},
                       {"files", "dest"})},
        {QStringLiteral("skyview_fs_copy"),
         QStringLiteral("Bilddateien kopieren"),
         QStringLiteral("Copy image files"),
         QStringLiteral("Kopiert Bilddateien (Dateiliste „files“) in das Zielverzeichnis „dest“ (relativ, innerhalb des Arbeitsverzeichnisses). Existiert das Ziel bereits → Fehler (nie überschreiben)."),
         QStringLiteral("Copies image files (list „files“) into the target directory „dest“ (relative, inside the working directory). If the target exists → error (never overwrite)."),
         objectSchema({{"files", {{"type", "array"}, {"items", {{"type", "string"}}}}},
                        {"dest", {{"type", "string"}, {"description", "Zielverzeichnis, relativ unterhalb des Arbeitsverzeichnisses"}}}},
                       {"files", "dest"})},
        {QStringLiteral("skyview_fs_delete"),
         QStringLiteral("Bilddateien löschen"),
         QStringLiteral("Delete image files"),
         QStringLiteral("Löscht Bilddateien (Dateiliste „files“, relativ zum Arbeitsverzeichnis) — ohne GUI-Rückfrage (User-Entscheid 2026-12-30 (3.)). Nicht gefunden → Fehler."),
         QStringLiteral("Deletes image files (list „files“, relative to the working directory) — without GUI prompt (user decision 2026-12-30 (3.)). Not found → error."),
         objectSchema({{"files", {{"type", "array"}, {"items", {{"type", "string"}}}}}}, {"files"})},
        {QStringLiteral("skyview_fs_symlink"),
         QStringLiteral("Softlinks für Bilddateien anlegen"),
         QStringLiteral("Create symlinks for image files"),
         QStringLiteral("Legt für Bilddateien (Dateiliste „files“) im Zielverzeichnis „dest“ einen Softlink (Symlink) mit gleichem Dateinamen an; Ziel und Linkziel müssen innerhalb des Arbeitsverzeichnisses liegen. Existiert der Link bereits → Fehler. Unter Windows werden Admin-Rechte oder Entwicklermodus benötigt."),
         QStringLiteral("Creates a symlink with the same file name in the target directory „dest“ for image files (list „files“); target and link must resolve inside the working directory. If the link exists → error. On Windows, admin rights or developer mode are required."),
         objectSchema({{"files", {{"type", "array"}, {"items", {{"type", "string"}}}}},
                        {"dest", {{"type", "string"}, {"description", "Zielverzeichnis für die Links, relativ unterhalb des Arbeitsverzeichnisses"}}}},
                       {"files", "dest"})},
        {QStringLiteral("skyview_file_move"),
         QStringLiteral("Einzeldatei verschieben"),
         QStringLiteral("Move single file"),
         QStringLiteral("Verschiebt eine Datei innerhalb des Arbeitsverzeichnisses in das Zielverzeichnis „dest“. Existiert das Ziel bereits → Fehler (nie überschreiben)."),
         QStringLiteral("Moves a single file inside the working directory into the target directory „dest“. If the target exists → error (never overwrite)."),
         objectSchema({{"path", {{"type", "string"}, {"description", "Quelldatei, relativ zum Arbeitsverzeichnis"}}},
                        {"dest", {{"type", "string"}, {"description", "Zielverzeichnis, relativ unterhalb des Arbeitsverzeichnisses"}}}},
                       {"path", "dest"})},
        {QStringLiteral("skyview_file_delete"),
         QStringLiteral("Einzeldatei löschen"),
         QStringLiteral("Delete single file"),
         QStringLiteral("Löscht eine Datei innerhalb des Arbeitsverzeichnisses — ohne GUI-Rückfrage. Nicht gefunden → Fehler."),
         QStringLiteral("Deletes a single file inside the working directory — without GUI prompt. Not found → error."),
         objectSchema({{"path", {{"type", "string"}, {"description", "Datei, relativ zum Arbeitsverzeichnis"}}}}, {"path"})},
        {QStringLiteral("skyview_file_symlink"),
         QStringLiteral("Softlink für Einzeldatei anlegen"),
         QStringLiteral("Create symlink for single file"),
         QStringLiteral("Legt einen Softlink „link“ für die Datei „path“ an; Ziel und Linkziel müssen innerhalb des Arbeitsverzeichnisses liegen. Existiert der Link bereits → Fehler. Unter Windows werden Admin-Rechte oder Entwicklermodus benötigt."),
         QStringLiteral("Creates a symlink „link“ for the file „path“; target and link must resolve inside the working directory. If the link exists → error. On Windows, admin rights or developer mode are required."),
         objectSchema({{"path", {{"type", "string"}, {"description", "Zieldatei, relativ zum Arbeitsverzeichnis"}}},
                        {"link", {{"type", "string"}, {"description", "Link-Pfad, relativ unterhalb des Arbeitsverzeichnisses"}}}},
                       {"path", "link"})},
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
