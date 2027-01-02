# Phase 16 — MCP Server integration: Requirements

**Branch:** `feature/2026-12-30-phase16-mcp-server`
**Datum:** 2026-12-30
**Status:** Spec — Freigabe durch User vor Implementierung erforderlich.

## Scope

skyview wird selbst zum **MCP-Server** (Model Context Protocol), damit eine KI
(MCP-Client) die laufende Instanz bedienen und den Bildzustand lesen kann.

- **Transport:** stdio (JSON-RPC 2.0 über stdin/stdout). Der MCP-Client startet
  skyview als Subprozess. Kein Netzwerk, kein Port. **Headless (2027-01-02,
  Phase 17):** Beim Start mit `--mcp` wird in `main.cpp` vor dem `QApplication`
  `qputenv("QT_QPA_PLATFORM", "offscreen")` gesetzt — der Subprozess läuft ohne
  DISPLAY (kein Abbruch des xcb-Plugins), das Fenster ist unsichtbar. Nur bei
  explizitem `--mcp`; GUI-Start mit Checkbox bleibt unverändert.
- **SDK:** Neumann-Labs/mcp-cpp (C++20, MCP-Protokollrevision 2025-11-25),
  eingebunden als CMake-Abhängigkeit; Build/Unit-Tests/CI auf Linux, Windows, macOS.
- **Sourcecode:** vollständig im Unterverzeichnis `src/mcp/`.
- **Lebenszyklus:** nur die laufende Instanz wird gesteuert; skyview startet keine
  weiteren Prozesse und beendet sich nicht selbst.
- **Start-Schalter:** persistierte Checkbox **Einstellungen → MCP → Sektion
  „MCP Server“** (An/Aus, Default aus, QSettings) **und** CLI-Flag **`skyview --mcp`**
  (User-Entscheid 2026-12-30: Flag startet den MCP-Server unabhängig von der
  Checkbox). Bei „an“ startet der MCP-Server mit skyview; stdio-Schleife parallel
  zur GUI, MCP-Aufrufe werden auf den Qt-Hauptthread delegiert.
- **Plattformen:** Linux, Windows, macOS (tech-stack.md „Test und Validierung“).

## MCP-Tools (Scope)

| Tool | Funktion |
|---|---|
| `skyview_toggle_autostretch { on }` | Toolbar-Toggle Autostretch (nicht-persistierend) |
| `skyview_toggle_debayer { on }` | Toolbar-Toggle Debayer (lädt Datei neu; bei Dirty bleibt die GUI-Rückfrage — die KI kann nicht bestätigen, Tool meldet „Rückfrage offen“) |
| `skyview_toggle_clipping { on }` | Toolbar-Toggle Clipping (nicht-persistierend) |
| `skyview_get_image { state: current\|process\|original, include: metadata/history/pixels }` | Liest `m_current` / `m_Process` / `m_original` inkl. Metadaten, Historie (bei original), Bilddaten (**Preview base64-PNG und raw verlustfrei inkl. HQ-Float — beides in Phase 16**, User-Entscheid 2026-12-30) |
| `skyview_set_channel { channel: rgb\|r\|g\|b }` | Kanalwahl der Anzeige umschalten |
| `skyview_open_image { path }` | Bild **einlesen** — nur relativer Pfad innerhalb/unterhalb des Arbeitsverzeichnisses |
| `skyview_save_image_as { path, format?, pixelFormat? }` | **„Speichern unter“** — nur relativer Pfad innerhalb/unterhalb des Arbeitsverzeichnisses; nie Quelldatei überschreiben (bei existierender Zieldatei Fehler) |

## Grundsätzliche Vorgaben (harte Regeln)

1. **Arbeitsverzeichnis-Regel:** Der MCP-Server arbeitet nur innerhalb und
   unterhalb des Arbeitsverzeichnisses (relative Pfade, Realpath-Prüfung);
   er darf **nie das Arbeitsverzeichnis wählen** (obliegt dem User in der GUI).
2. **Nie persistierte Einstellungen ändern:** kein Schreibzugriff auf QSettings
   über MCP (auch nicht den MCP-An/Aus-Schalter); nur nicht-persistierende
   Zustände (Toolbar-Toggles, Kanalwahl) und Lesezugriffe. Per Unit-Test
   verifiziert.
3. **Nie die Quelldatei überschreiben:** „Speichern“ (Strg+S) ist über MCP nicht
   erreichbar; `skyview_save_image_as` verweigert existierende Zieldateien.
   Überschreiben nur per GUI-Rückfrage (mission.md Kernprinzip 3).
4. **Transparenz:** menschenlesbare Tool-Namen/-Beschreibungen (de/en,
   JSON-Schema via `tools/list`); Doku in `konzepte/MCP-Server.md`,
   `manual.md`, `CLASS-DIAGRAM.md`.
5. **Mitpflege:** MCP-Server und Schnittstelle werden in jeder Phase per
   User-Entscheid mitgepflegt und automatisch eingepflegt.

## Kontext und Referenzen

- `specs/roadmap.md` Phase 16 (alle Festlegungen, User-Entscheid 2026-12-30)
- `specs/mission.md` Kernprinzip 13 (MCP-Schnittstelle), Kernprinzip 3 (User-Kontrolle)
- `specs/tech-stack.md` Architektur + Modulzuordnung (Phase 16, `src/mcp/`)
- `konzepte/MCP-Server.md` — vollständiges Architekturkonzept inkl. Beispiele
- `src/MainWindow.h` — vorhandene nicht-persistierende Setter
  (`setAutoStretch(on,false)`, `setDebayerActive`, `setClippingVisible(on,false)`,
  Kanal-Actions Strg+1–4), `openFile()`, `saveTo()`, `workingDirectory()`
- `src/OriginalDocument.h` — `history()` für das Tool `skyview_get_image`

## Out of Scope

- MCP über Netzwerk/HTTP (nur stdio).
- Fernsteuerung mehrerer Instanzen (erst Phase 22 Synchronbetrieb).
- Änderung persistierter Einstellungen oder Arbeitsverzeichnis-Wahl durch die KI.
- Modale Rückfragen durch die KI bestätigen — GUI bleibt maßgeblich.
