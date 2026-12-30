# Phase 17 — MCP Server erweitert: Plan (Aufgabengruppen)

**Branch:** `feature/2026-12-30-phase17-mcp-server-erweitert`
Jede AG ist einzeln committbar und testbar (Querschnitt roadmap.md: Unit-Tests
via Qt Test/CTest auf allen drei Plattformen, CI grün = Build ok).
Referenzen: `specs/roadmap.md` Phase 17, `specs/mission.md` Kernprinzip 13,
`specs/tech-stack.md`, `konzepte/MCP-Server.md`, Phase-16-Spec
`specs/2026-12-30-phase16-mcp-server/`.

## AG1 — MTF-Tools: `skyview_mtf_get` / `skyview_mtf_set`
- MTF-Parameter (s/m/h) des aktuellen Bildes lesen; setzen analog „Anwenden"
  (Manipulation, Dirty-Flag wie GUI; kein Persistieren über MCP; OK/Abbrechen
  des MTF-Fensters bleibt GUI vorbehalten).
- Bei Dirty-Flag: kein GUI-Dialog aus MCP — definiertes Verhalten (Fehler
  oder Anwenden laut Detail-Spec — vor Umsetzung klären).
- **Prüfung:** Unit-Test — get/set roundtrip, Dirty-Flag gesetzt, QSettings
  unverändert (Snapshot), Kanalwahl (RGB/R/G/B) gespiegelt.

## AG2 — Lese-Tools: `skyview_fs_list` / `skyview_fs_tree` / `skyview_fs_mark`
- Bilddateiliste des Arbeitsverzeichnisses auslesen (Dateiname, Markierung,
  Größe/Format); Verzeichnisbaum (rekursiv oder Ebene für Ebene).
- Markierungsmenge setzen/aufheben/auslesen (GUI-Markierung der
  Bilddateiliste) — Alternative explizite Dateiliste als Argument im
  Detail-Spec entscheiden.
- **Prüfung:** Unit-Test mit Testdaten-Verzeichnis; Markierung toggelt;
  QSettings unverändert.

## AG3 — Verzeichnis-Tools: `skyview_fs_mkdir` / `skyview_fs_rmdir`
- Unterverzeichnis im Arbeitsverzeichnis anlegen; Verzeichnis löschen
  (nur leer — kein rekursives Löschen).
- **Prüfung:** Unit-Test — anlegen/löschen im temporären Arbeitsverzeichnis,
  Escape-Pfade (`../`) abgelehnt (McpPathGuard), nicht-leer → isError,
  QSettings unverändert.

## AG4 — Dateioperationen auf der Markierungsmenge: `skyview_fs_move` / `_copy` / `_delete` / `_symlink`
- Markierte Bilddateien verschieben (Ziel innerhalb Arbeitsverzeichnis),
  kopieren, löschen, Softlink anlegen.
- Kollisionsregel: existierendes Ziel → isError (nie überschreiben).
- **Prüfung:** Unit-Tests je Operation im temporären Arbeitsverzeichnis;
  Kollision → isError; `..`-Pfade abgelehnt; Symlink-Ziel außerhalb →
  abgelehnt; QSettings unverändert.

## AG5 — Einzeldatei-Tools: `skyview_file_move` / `_delete` / `_symlink`
- Einzelne Datei innerhalb des Arbeitsverzeichnisbaums verschieben, löschen,
  Softlink erstellen (gleiche Pfadregeln und Kollisionsregel wie AG4).
- **Prüfung:** Unit-Tests analog AG4; Windows-Symlink-Fehlerfall
  (`ERROR_PRIVILEGE_NOT_HELD`) als isError mit klarer Meldung spezifizieren.

## AG6 — Sicherheits-Unit-Tests (harte Regeln)
- QSettings-Snapshot über ALLE neuen Tools unverändert; Arbeitsverzeichnis
  unverändert; keine Pfad-Escapes; keine Symlink-Escapes.
- **Prüfung:** CTest grün auf allen drei Plattformen.

## AG7 — Doku und Version
- `manual.md` (MCP-Abschnitte + Symlink/Windows-Hinweis), `CHANGELOG.md`
  (0.17.0), `CLASS-DIAGRAM.md`, `konzepte/MCP-Server.md` fortschreiben.
- Version auf 0.17.0 (tech-stack.md Hochzähl-Regel: Minor = Phasennummer).
- **Prüfung:** Doku konsistent mit `tools/list`-Ausgabe (de/en).

## AG8 — Manuelle Endprüfung
- Siehe `validation.md` — MCP-Client (z. B. curl gegen HTTP-Loopback oder
  VS-Code-AI-Console) spielt die neuen Tools durch; QSettings vorher/nachher
  vergleichen.

## Sandbox-Hinweis (Schritte durch den User)

Commit der Spec-Änderungen auf diesem Branch, Push, Pull Request gegen `main`
(siehe tech-stack.md „Versionierung und Repository") — übernimmt der User.

---

## Ist-Stand 2026-12-30 (Umsetzung durch Vibe auf Branch `feature/2026-12-30-phase17-mcp-server-erweitert`)

- **AG1 umgesetzt:** `MainWindow::applyMtfMcp/mtfParametersMcp/mtfChannelMaskMcp` +
  Bridge-Handler `skyview_mtf_get`/`_set`; Dirty → isError (User-Entscheid
  2026-12-30 (3.)); Test `ag17MtfGetSet` PASS. **Ergänzung User-Entscheid
  2026-12-30 (4.):** MTF-Session-Tools `skyview_mtf_apply`/`_ok`/`_cancel`
  (`MainWindow::applyMtfSessionMcp/mtfSessionOkMcp/mtfSessionCancelMcp`) —
  „Anwenden" kumulativ auf m_Process (m_current bleibt clean), OK per Replay
  nach m_current, Cancel setzt History zurück; Test `ag17MtfSessionApplyOkCancel` PASS.
- **AG2 umgesetzt:** `skyview_fs_list` / `skyview_fs_tree` / `skyview_fs_mark` +
  `MainWindow::filePanelSelectedMcp/setFilePanelSelectionMcp`; Test `ag17FsListTreeMark` PASS.
- **AG3 umgesetzt:** `skyview_fs_mkdir` / `skyview_fs_rmdir` (nur leer, nie
  Arbeitsverzeichnis selbst); Test `ag17MkdirRmdir` PASS.
- **AG4 umgesetzt:** `skyview_fs_move` / `_copy` / `_delete` / `_symlink` mit
  expliziter Dateiliste (`files`), Kollision → Fehler; Test `ag17FsOpsOnFileList` PASS.
- **AG5 umgesetzt:** `skyview_file_move` / `_delete` / `_symlink`; Test `ag17FileOpsSingle` PASS.
- **AG6 umgesetzt:** `ag17SecurityRulesAllNewTools` (QSettings-Snapshot +
  Arbeitsverzeichnis unverändert über alle Phase-17-Tools) PASS.
- **AG7 umgesetzt:** Version 0.17.0 (CMakeLists, McpServer-Implementierung),
  `manual.md` (21 Tools + Windows-Symlink-Hinweis), `CHANGELOG.md`,
  `CLASS-DIAGRAM.md`, `konzepte/MCP-Server.md`.
- **AG8 automatisierter Teil umgesetzt/getestet:** Live-Test über HTTP-Loopback
  (`ag9HttpLoopbackControlsRunningInstance`): MCP-Client per
  `http://127.0.0.1:<port>/mcp` gegen die laufende Instanz — initialize,
  `tools/list` (21 Tools = alle Phase-16+17-Tools), `tools/call` PASS.
  **Manueller Teil offen (User):** VS-Code-AI-Console/Copilot gegen laufende
  Instanz durchspielen + QSettings-Datei vorher/nachher vergleichen
  (siehe validation.md „Manuell“). GUI-Binär-Start im Sandbox nur mit
  User-Freigabe.
- Build `build-mcp` grün, CTest tst_mcpserver 21/21 PASS.
