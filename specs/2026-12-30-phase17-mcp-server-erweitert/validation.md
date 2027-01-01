# Phase 17 — MCP Server erweitert: Validation (wie wird erfolgreiche Implementierung geprüft)

Referenzen: `specs/roadmap.md` Phase 17 + Querschnitt (Unit-Tests/CTest auf allen
Plattformen), `specs/mission.md` Kernprinzip 13, `specs/tech-stack.md`
„Test und Validierung".

## Automatisiert (CI + lokal, alle drei Plattformen)

1. **Build:** CMake-Configure + Build grün (analog Phase 16, eigenes
   Build-Verzeichnis, z. B. `build-debug17`).
2. **Unit-Tests (CTest):** `tst_mcpserver` erweitert um Phase-17-AGs:
   - AG1: `skyview_mtf_get`/`_set` Roundtrip, Dirty-Flag, QSettings-Snapshot.
   - AG2: `skyview_fs_list`/`_tree` gegen Testdaten-Verzeichnis;
     Markierung toggeln/lesen.
   - AG3: mkdir/rmdir im temporären Arbeitsverzeichnis; `../` abgelehnt;
     rmdir nicht-leer → isError.
   - AG4/AG5: move/copy/delete/symlink (Markierungsmenge + Einzeldatei);
     Kollision → isError; Pfad-Escape abgelehnt; Symlink-Ziel außerhalb
     abgelehnt; Windows: Symlink ohne Rechte → isError mit Meldung.
   - AG6: QSettings-Snapshot über alle neuen Tools unverändert;
     Arbeitsverzeichnis unverändert.
   - AG9: Root-Arbeitsverzeichnis — `DirGuard` je Actor: Root setzen nur
     User (MCP → abgelehnt); `skyview_set_working_dir` innerhalb Root ok,
     oberhalb Root / absolut / `..` über Root hinaus → isError; MCP-Datei-
     operationen außerhalb Root → abgelehnt; User „Speichern unter"
     außerhalb Root → abgelehnt; Datei/Öffnen setzt Root = Arbeitsverzeichnis;
     „.." im Root nicht angezeigt, in Unterverzeichnissen vorhanden und
     navigiert eine Ebene hoch; Default-Feld (leer/`.`/Pfad) persistiert
     korrekt; QSettings-Snapshot über alle Tools unverändert.
   - MCP-Protokoll-Ebene: `tools/list` zeigt alle neuen Tools mit de/en
     Titel/Beschreibung + JSON-Schema.
3. **Live-Test gegen laufende Instanz** (wie Phase 16 AG9): MCP-Client per
   HTTP-Loopback (`http://127.0.0.1:<port>/mcp` aus der Endpoint-Registry)
   ruft `initialize` → `tools/list` → `tools/call` auf; jede Tool-Gruppe wird
   einmal erfolgreich ausgeführt (z. B. mkdir → fs_list zeigt neues
   Verzeichnis → rmdir).

## Manuell (durch den User, AG8)

- VS-Code-AI-Console/Copilot-Chat gegen laufende skyview-Instanz: KI führt
  Dateioperationen im Arbeitsverzeichnis aus (anlegen/verschieben/löschen/
  Symlink), MTF setzen/lesen — Ergebnisse in der GUI sichtbar.
- QSettings-Datei vorher/nachher vergleichen: unverändert.
- `manual.md` im Programm (Hilfe → Handbuch) gegen reale Bedienung prüfen.

## Abnahmekriterien

- CTest 100 % grün (inkl. erweitertem tst_mcpserver), CI grün.
- Alle harten Regeln (mission.md Kernprinzip 13) per Test nachgewiesen.
- Doku (`manual.md`, CHANGELOG 0.17.0) konsistent mit `tools/list`.
- **AG10/AG11 (2027-01-01):** zusätzlich `ag17DirDefaultStartupAndSuppression`
  und `ag17PanelOpenDoesNotSetRoot` grün; Doku (manual.md, CHANGELOG 0.17.3/0.17.4,
  konzepte/MCP-Server.md §3.1) konsistent mit Implementierung und `tools/list`
  (weiterhin 24 Tools — AG10/AG11 fügen keine neuen Tools hinzu).

## Wiedereröffnung 2027-01-01 — AG10/AG11 (Releases 0.17.3/0.17.4)

- **AG10:** `ag17DirDefaultStartupAndSuppression` — SV Pfad/`.`/Fallback/leer
  beim Start; ohne Root liefern alle 15 Datei-/Verzeichnis-Tools isError mit
  Root-Hinweis, Lese-Tools bleiben verfügbar.
- **AG11:** `ag17PanelOpenDoesNotSetRoot` — Panel-Klick und MCP-`open_image`
  ändern Root/`lastRoot` nicht; Menü Datei → Öffnen / CLI (`setRoot=true`) schon.
- **Build/CTest 2027-01-01:** CTest 13/13 PASS, tst_mcpserver 25/25, tst_filepanel
  und tst_mainwindow grün (Panel-/Navigations-Tests auf `setRoot=true` umgestellt).

## Abschluss 2027-01-01 — Phase 17 ✅ abgeschlossen (AG1–AG11, Releases 0.17.0–0.17.4)

- **Build:** grün (Linux). **CTest 13/13 PASS** — tst_mcpserver 25/25 (inkl. AG9
  `ag17Ag9RootWorkingDir`, AG10 `ag17DirDefaultStartupAndSuppression`, AG11
  `ag17PanelOpenDoesNotSetRoot`), tst_filepanel und tst_mainwindow grün.
- **AG10/AG11 umgesetzt** (siehe plan.md Ist-Stand 2027-01-01); weiterhin 24
  MCP-Tools (AG10/AG11 fügen keine neuen Tools hinzu).
- **Doku konsistent:** mission.md Kernprinzip 13, roadmap.md Phase 17,
  `konzepte/MCP-Server.md` §3/§3.1, `manual.md`, `CHANGELOG.md` (0.17.3/0.17.4),
  `CLASS-DIAGRAM.md` + `class-diagram.svg`.
- **Manuell offen (User, AG8):** VS-Code-AI-Console gegen laufende Instanz
  durchspielen + QSettings-Datei vorher/nachher vergleichen.

## Abschluss 2026-12-30 — Phase 17 ✅ abgeschlossen (AG1–AG9, Release 0.17.0)

- **Build:** `build-debug` grün (Linux). **CTest 13/13 PASS** (tst_mcpserver 23/23
  inkl. AG9 `ag17Ag9RootWorkingDir`; tst_filepanel 20/20 inkl.
  `ag9DirActivatedNavigates`; tst_mainwindow 30/30).
- **CI Windows:** MSVC C2139 (`tagMSG` vs. nlohmann::json in `QTest::qCompare`)
  behoben durch explizite `.get<T>()`-Konvertierung aller json-QCOMPAREs in
  `tests/tst_mcpserver.cpp`.
- **AG1–AG9 umgesetzt** (siehe plan.md Ist-Stand); 24 MCP-Tools gesamt.
- **Manuell offen (User, AG8):** VS-Code-AI-Console gegen laufende Instanz
  durchspielen + QSettings-Datei vorher/nachher vergleichen.
