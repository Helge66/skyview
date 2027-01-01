# Phase 16 — MCP Server integration: Plan (Aufgabengruppen)

**Branch:** `feature/2026-12-30-phase16-mcp-server`
Jede AG ist einzeln committbar und testbar (Querschnitt roadmap.md: Unit-Tests via
Qt Test/CTest auf allen drei Plattformen, CI grün = Build ok).

## AG1 — SDK-Einbindung und Build
- Neumann-Labs/mcp-cpp als CMake-Abhängigkeit via **FetchContent, Tag `v0.1.0` gepinnt**
  (Core-Target `mcp::mcp`, stdio; HTTP-Target `mcp::http` wird nicht gebraucht;
  nlohmann/json löst das SDK selbst per FetchContent). C++20 (Projekt hebt von
  C++17 auf C++20, kompatibel). Sourcelink in CMakeLists.txt, `src/mcp/` folgt ab AG2.
- **Erstellungsort des SDK:** `external/mcp-cpp` (Repo-Root; Tag `v0.1.0`; wird nicht
  committet, siehe `.gitignore`) — Ablage des SDK als lokale Quelle statt Download.
- CI: keine Paket-Änderung nötig (FetchContent auf den GitHub-Runnern mit Netz);
  Windows-vcpkg-Cache-Key hasht `CMakeLists.txt` und greift automatisch.
- **Prüfung:** `cmake` + Build + CTest lokal und in der CI grün.
  **Ist-Stand 2026-12-30:** SDK unter `external/mcp-cpp` (Tag `v0.1.0`) abgelegt;
  Configure + Build in `build-debug` grün (exit 0, Target `mcp` gebaut, `skyview`
  gelinkt), CTest 12/12 bestanden.

## AG2 — MCP-Server-Grundgerüst in `src/mcp/`
- MCP-Server-Klasse(n) unter `src/mcp/` (stdio-Transport, JSON-RPC-Loop via SDK).
- Start über persistierte Checkbox **Einstellungen → MCP → Sektion „MCP Server“**
  (An/Aus, Default aus, QSettings — GUI-seitig persistiert, nicht über MCP änderbar)
  **und** CLI-Flag **`skyview --mcp`** (startet den MCP-Server unabhängig von der
  Checkbox; User-Entscheid 2026-12-30).
- MCP-Aufrufe asynchron auf den Qt-Hauptthread (queued) an `MainWindow` delegieren.
- `tools/list` liefert menschenlesbare Tool-Beschreibungen (de/en, JSON-Schema).
- **Prüfung:** Unit-Test — Server startet bei „an“ **und** bei `--mcp`,
  stdio-Handshake (`initialize`/`tools/list`) antwortet; bei „aus“ (ohne Flag)
  kein stdio-Verkehr.
  **Ist-Stand 2026-12-30:** umgesetzt — `src/mcp/` (McpServer/McpBridge/McpTools),
  Checkbox Einstellungen → MCP → MCP Server (persistiert `mcp/serverEnabled`,
  Default aus), CLI `--mcp`, 7 Tools mit de/en-Beschreibung + JSON-Schema
  registriert, Handler-Stub (AG3–AG5), queued-Delegation in den GUI-Thread.
  Build in `build-debug` grün, CTest 13/13 (inkl. tst_mcpserver). Manueller
  stdio-Handshake bleibt AG8 (validation.md).

## AG3 — Tools: Toggles und Kanalwahl
- `skyview_toggle_autostretch` → `setAutoStretch(on, persist=false)`
- `skyview_toggle_debayer` → `setDebayerActive(on)` (Datei-Neuladen inkl. GUI-Rückfrage bei Dirty)
- `skyview_toggle_clipping` → `setClippingVisible(on, persist=false)`
- `skyview_set_channel` → Kanal-Actions (Strg+1–4)
- **Prüfung:** Unit-Test — nach Aufruf stimmen GUI-Zustand/Toolbar und Rückgabewert;
  QSettings unverändert (Snapshot vorher/nachher).
  **Ist-Stand 2026-12-30:** umgesetzt — McpBridge dispatcht die 4 Tools
  (setAutoStretch/setDebayerActive/setClippingVisibleMcp mit persist=false,
  setViewChannelMcp rgb/r/g/b); Rückgabe als structuredContent + Text.
  **Toggle-Semantik (User-Entscheid 2026-12-30):** ohne „on“ wird der Zustand
  gewechselt (an↔aus), mit „on“ gezielt gesetzt; Schema „on“ optional.
  MainWindow um öffentliche MCP-Schnittstelle ergänzt (setClippingVisibleMcp,
  clippingVisibleMcp, setViewChannelMcp, viewChannelMcp). tst_mcpserver erweitert
  (Toggle ohne Arg flips state, QSettings-Snapshot, Kanalwahl, Unknown-Tool).
  Build `build-debug` grün, CTest 13/13.

## AG4 — Tool: `skyview_get_image`
- Liest `m_current` / `m_Process` / `m_original` inkl. Metadaten
  (`ImageDocument::metadata()`, Quellpfad, Format, Quell-Bittiefe, Dirty, Debayer-Info),
  Historie bei `state=original` (`OriginalDocument::history()`, menschenlesbar aufbereitet),
  Bilddaten als base64-PNG (Preview) **und raw** (verlustfrei auch für HQ-Float;
  beides in Phase 16, User-Entscheid 2026-12-30).
- **Prüfung:** Unit-Test mit Testbild (`testdata/linear-rgb-32f.fit`) — Metadaten,
  History-Einträge und PNG-Roundtrip korrekt; `m_Process` während laufender MTF-Sitzung.
  **Ist-Stand 2026-12-30:** umgesetzt — McpBridge liest `document()`/
  `processDocumentMcp()`/`originalDocumentMcp()`; metadata (inkl. sourcePath,
  format, dirty, Auflösung, bitsPerChannel, debayerInfo), history (description()),
  pixels als base64-PNG (preview) oder qimage-raw (raw, verlustfrei inkl. FPx4).
  Test: open via MCP + get_image original + PNG-Decode-Roundtrip. CTest 13/13.

## AG5 — Tools: `skyview_open_image` / `skyview_save_image_as`
- Pfad-Validierung: nur relative Pfade, Realpath innerhalb/unterhalb des
  Arbeitsverzeichnisses; absolute Pfade und `..`-Escapes ablehnen.
- `skyview_open_image` → `MainWindow::openFile()` (Dirty-Rückfrage GUI-seitig).
- `skyview_save_image_as` → `MainWindow::saveTo()`; existierende Zieldatei → Fehler
  (nie Quelldatei überschreiben); nie `save()`.
- **Prüfung:** Unit-Tests — `../escape.fit` abgelehnt, `/abs/x.fit` abgelehnt,
  relativer Pfad ok, save_as auf existierende Datei → Fehler, QSettings unverändert.
  **Ist-Stand 2026-12-30:** umgesetzt — `src/mcp/McpPathGuard` (nur relative Pfade,
  cleanPath + kanonische Symlink-Auflösung, Präfix-Check gegen Arbeitsverzeichnis);
  open_image → `openFile()` (Dirty-Rückfrage GUI-seitig), save_image_as → `saveTo()`
  mit Exists-Check (nie überschreiben, nie `save()`), optional pixelFormat.
  Tests: Escape-Pfade abgelehnt, existierende Zieldatei → isError, neuer Pfad wird
  gespeichert. CTest 13/13.

## AG6 — Sicherheits-Unit-Tests (harte Regeln)
- QSettings-Snapshot-Test: nach allen MCP-Tool-Aufrufen unverändert.
- Arbeitsverzeichnis-Regel: Pfad-Escape-Tests (AG5) + kein MCP-Pfad zu
  `setWorkingDirectory()`.
- **Prüfung:** CTest grün auf allen drei Plattformen.
  **Ist-Stand 2026-12-30:** umgesetzt — tst_mcpserver::ag6SecurityRulesAllTools
  (Settings-Snapshot über alle 7 Tools unverändert; Arbeitsverzeichnis unverändert).

## AG7 — Doku und Version
- `manual.md`: MCP-Funktion + Bedienbeispiel aktualisieren (Stand 0.16.0).
- `CLASS-DIAGRAM.md`: MCP-Modul `src/mcp/` und Schnittstelle zu `MainWindow` ergänzen.
- `konzepte/MCP-Server.md` fortschreiben (Ist-Stand), `CHANGELOG.md` (0.16.0).
- Version auf 0.16.0 (tech-stack.md Hochzähl-Regel: Minor = Phasennummer).
- **Prüfung:** Doku konsistent mit implementierten Tools; `tools/list`-Ausgabe
  deckt Doku ab.

## AG8 — Manuelle Endprüfung
- Siehe `validation.md` — u. a. VS-Code-AI-Console-Beispiel aus `manual.md`
  durchspielen, QSettings vorher/nachher vergleichen.
  **Ist-Stand 2026-12-30:** automatisierter Teil grün — Build `build-debug`, CTest
  13/13 (tst_mcpserver: AG2–AG6 + AG9 HTTP-Loopback-Test). Manueller Teil (VS-Code-Chat,
  QSettings-Datei vergleichen) bleibt dem User (Sandbox-Hinweis unten).

## AG9 — HTTP-Loopback-Transport neben stdio (User-Entscheid 2026-12-30; Unix-Socket-Variante entfernt)
- Sobald MCP aktiv (Checkbox oder `--mcp`): skyview hostet MCP zusätzlich über
  **Streamable HTTP nur auf 127.0.0.1** (pro Instanz freier OS-assigned Port; Pfad `/mcp`;
  `mcp::HttpServerHost`, MCP_ENABLE_HTTP=ON). Kein externer Netzwerkzugriff.
- Externe MCP-Clients mit URL-Konfiguration (`http://127.0.0.1:<port>/mcp`) können
  sich mit einer **laufenden** Instanz verbinden (gestartet via GUI, Debugger/
  launch.json, Dateizuordnung) und dieselben 7 Tools aufrufen. Jede Instanz
  registriert sich fortlaufend nummeriert als `skyview-<n>` (pid/port/url) in der
  Registry `$XDG_RUNTIME_DIR/skyview-mcp.json` (`{"instances":[…]}`, Locking via
  QLockFile, Stale-Cleanup über PID-Lebendcheck).
- Gleiche harten Regeln: nie QSettings ändern, nur innerhalb/unterhalb des
  Arbeitsverzeichnisses, nie Quelldatei überschreiben, nie Arbeitsverzeichnis wählen.
- **Prüfung:** Unit-Test — HTTP lauscht bei MCP an, externer mcp::Client (URL)
  ruft initialize/tools/list/tools/call auf; `skyview_toggle_autostretch` steuert
  die laufende Instanz; bei MCP aus kein Port. CTest grün auf allen drei Plattformen.
  **Ist-Stand 2026-12-30:** umgesetzt und getestet (ag9 PASS: initialize →
  tools/list 7 Tools → toggle autostretch `{"on":true}` über HTTP auf laufender
  Instanz; stop() räumt Port + Endpoint-Datei ab). Unix-Socket-Variante
  (QLocalServer/LocalSocketTransport) entfernt. Build `build-debug` grün, CTest 13/13.

## AG9 — Lokaler Socket-Transport neben stdio (User-Entscheid 2026-12-30)
- Sobald MCP aktiv (Checkbox oder `--mcp`): skyview hört zusätzlich auf einem
  **lokalen Socket** — QLocalServer: Unix-Domain-Socket unter Linux/macOS
  (`$XDG_RUNTIME_DIR/skyview-mcp.sock`), Named Pipe unter Windows
  (`\\.\pipe\skyview-mcp`). Kein TCP, kein externer Netzwerkzugriff.
- Externe MCP-Clients können sich damit mit einer **laufenden** Instanz verbinden
  (gestartet via GUI, Debugger/launch.json, Dateizuordnung) und dieselben 7 Tools
  aufrufen. Socket-Name/Pfad wird in `$XDG_RUNTIME_DIR/skyview-mcp.json` publiziert.
- Transport: `src/mcp/LocalSocketTransport` (mcp::Transport über QLocalSocket,
  newline-delimited JSON-RPC wie stdio); je Verbindung ein Session-Thread
  (Event-Loop) + blockierendes `server->run()` in einem std::thread.
- Gleiche harten Regeln: nie QSettings ändern, nur innerhalb/unterhalb des
  Arbeitsverzeichnisses, nie Quelldatei überschreiben, nie Arbeitsverzeichnis wählen.
- **Prüfung:** Unit-Test — Socket lauscht bei MCP an, externer Client (rohe
  JSON-RPC-Frames über QLocalSocket) ruft initialize/tools/list/tools/call auf;
  `skyview_toggle_autostretch` steuert die laufende Instanz; bei MCP aus kein
  Socket. CTest grün auf allen drei Plattformen.
  **Ist-Stand 2026-12-30:** umgesetzt und getestet (ag9 PASS: initialize →
  tools/list 7 Tools → toggle autostretch `{"on":true}` auf laufender Instanz;
  stop() räumt Socket + Endpoint-Datei ab). Qt6::Network ergänzt.
  Build `build-debug` grün, CTest siehe AG8/validation.md.

## AG7 — Doku und Version (Ist-Stand 2026-12-30: umgesetzt — Version 0.16.0 in
CMakeLists, CHANGELOG-Eintrag, manual.md Stand 0.16.0 + Socket/--mcp, CLASS-DIAGRAM
mit src/mcp-Modulen, konzept Ist-Stand)

## Sandbox-Hinweis (Schritte durch den User)

Die folgenden Schritte kann die Sandbox nicht selbst ausführen und werden
durch den User übernommen: Commit der Spec-Änderungen auf diesem Branch,
Push des Branches, Anlegen des Pull Requests gegen `main` (siehe auch
`tech-stack.md` „Versionierung und Repository“).
