# Phase 17 — MCP Server erweitert: Validation (wie wird erfolgreiche Implementierung geprüft)

Referenzen: `specs/roadmap.md` Phase 17 + Querschnitt (Unit-Tests/CTest auf allen
Plattformen), `specs/mission.md` Kernprinzip 13, `specs/tech-stack.md`
„Test und Validierung".

## Automatisiert (CI + lokal, alle drei Plattformen)

1. **Build:** CMake-Configure + Build grün (analog Phase 16, eigenes
   Build-Verzeichnis, z. B. `build-mcp17`).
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
