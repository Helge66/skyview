#pragma once

// Phase 16 AG2 + Phase 17: Definition aller MCP-Tools — menschenlesbare Namen und
// Beschreibungen (de/en) plus JSON-Schema. Menschenlesbar = transparent für den
// Entwickler (roadmap.md Phase 16/17, mission.md Kernprinzip 13).

#include <QString>
#include <nlohmann/json.hpp>
#include <vector>

namespace mcptools {

struct ToolDef {
    QString name;        // z. B. "skyview_toggle_autostretch"
    QString titleDe;
    QString titleEn;
    QString descDe;
    QString descEn;
    nlohmann::json schema; // JSON Schema, "type": "object"
};

// Alle MCP-Tools der Phase 16 (AG3–AG5 implementieren die Handler).
std::vector<ToolDef> toolDefinitions();

// Die Tool-Liste im MCP-/JSON-Format (name/title/description/inputSchema),
// Sprache wählbar (german = de, sonst en) — für tools/list und Doku/Tests.
nlohmann::json toolDefinitionsJson(bool german);

} // namespace mcptools
