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

## AG9 — Root-Arbeitsverzeichnis (User-Entscheid 2026-12-30, Phase 17)
- **Zentrale Prüffunktion `DirGuard`** (Umzug/Erweiterung von `McpPathGuard`
  aus `src/mcp/` nach `src/`): `enum class Actor { User, Mcp }` +
  `checkSetRoot` (nur User), `checkSetWorkingDir` (User + MCP, Ziel ⊆ Root),
  `checkPathAccess` (MCP: ⊆ Root, Pfade relativ zum Arbeitsverzeichnis;
  User: GUI-Dialoge frei, Datei/Öffnen setzt Root neu, Speichern-unter
  außerhalb Root → abgelehnt). **Alle** Datei-/Verzeichniszugriffe in
  `MainWindow`, `FilePanelWidget` und `McpBridge` laufen über `DirGuard`.
- **GUI:** Button „Arbeitsverzeichnis wählen" → „Root-Verzeichnis wählen"
  (ersetzt den alten Dialog komplett); Datei/Öffnen setzt Root =
  Arbeitsverzeichnis = Dateiverzeichnis; Doppelklick/Enter auf
  Verzeichniseintrag wechselt das Arbeitsverzeichnis; „.."-Eintrag nur wenn
  Arbeitsverzeichnis ≠ Root, Doppelklick/Enter auf „.." wechselt eine Ebene hoch.
- **MCP-Tools neu:** `skyview_set_working_dir { path }` (nur innerhalb Root,
  nie Root selbst setzen), `skyview_get_working_dir`, `skyview_get_root_dir`.
- **Persistenz:** Feld unter Einstellungen → Allgemein → Bilddateien für
  Default von Root und Arbeitsverzeichnis (` leer` / `.` = letzte Session /
  direkter Pfad); QSettings-Sperre für MCP bleibt (User darf persistieren).
- **Prüfung:** Unit-Tests je Actor und Regel (Root nur User; Arbeitsverzeichnis
  ⊆ Root; MCP-Pfad außerhalb Root abgelehnt; `..` bis Root-Grenze erlaubt,
  darüber abgelehnt; „.." im Root nicht angezeigt; QSettings-Snapshot).

## AG10 — Verzeichnisregeln/Startverhalten (2027-01-01, Release 0.17.3)
- **Umsetzung (Ist-Stand):** `MainWindow::applyDirDefaultAtStartup` löst das
  Standard-Verzeichnis mit Fallback (nicht existierend → „leer");
  `MainWindow::promptStandardDirAtStartup(mcpActive)` (Aufruf aus `main.cpp` nach
  dem MCP-Start): leeres SV + aktiver MCP → Prompt (Hinweis MCP aktiv) + Dialog
  zum Setzen des Standard-Verzeichnisses; gewählter Pfad wird persistiert und als
  Root = Arbeitsverzeichnis gesetzt. `McpBridge`: alle dateibezogenen Tools liefern
  bei leerem Root isError „Unterdrückt: kein Root-Arbeitsverzeichnis gesetzt"
  (`DirGuard` → `root_not_set`); Lese-/Status-Tools bleiben verfügbar.
- **Prüfung:** `ag17DirDefaultStartupAndSuppression` (tst_mcpserver).

## AG11 — Root-Wahl nur Button/Menü/CLI (2027-01-01, Release 0.17.4)
- **Umsetzung (Ist-Stand):** `openFile(path, fromMcp, setRoot)` /
  `loadFileUnchecked(…)`: `setRoot=true` nur Menü Datei → Öffnen und CLI-Argument
  (`main.cpp`) → Root = Arbeitsverzeichnis = Dateiverzeichnis + `lastRoot`
  persistieren; `setRoot=false` (Klick im Bilddateifenster, `<`/`>`, Debayer-
  Neuladen, MCP `skyview_open_image`) ändert Root/`lastRoot` nicht.
- **Prüfung:** `ag17PanelOpenDoesNotSetRoot` (tst_mcpserver 25/25); bestehende
  Panel-/Navigations-Tests auf Menü-Öffnen-Semantik (`setRoot=true`) umgestellt.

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
  `manual.md` (24 Tools + Windows-Symlink-Hinweis + Root-Arbeitsverzeichnis AG9), `CHANGELOG.md`,
  `CLASS-DIAGRAM.md`, `konzepte/MCP-Server.md`.
- **AG8 automatisierter Teil umgesetzt/getestet:** Live-Test über HTTP-Loopback
  (`ag9HttpLoopbackControlsRunningInstance`): MCP-Client per
  `http://127.0.0.1:<port>/mcp` gegen die laufende Instanz — initialize,
  `tools/list` (24 Tools = alle Phase-16+17+AG9-Tools), `tools/call` PASS.
  **Manueller Teil offen (User):** VS-Code-AI-Console/Copilot gegen laufende
  Instanz durchspielen + QSettings-Datei vorher/nachher vergleichen
  (siehe validation.md „Manuell“). GUI-Binär-Start im Sandbox nur mit
  User-Freigabe.
- **AG9 umgesetzt:** `src/DirGuard.{h,cpp}` (zentrale Prüffunktion, `Actor::User/Mcp`,
  `checkSetRoot`/`checkSetWorkingDir`/`checkPathAccess`/`checkSaveTarget`);
  MainWindow: `m_rootDir`, `setRootDirectory`/`chooseRootDirectory` (Button „Root-Verzeichnis
  wählen", ersetzt alten Dialog), Datei/Öffnen setzt Root=Arbeitsverzeichnis=Dateiverzeichnis
  (`fromMcp` verhindert QSettings-Schreibzugriff auf MCP-Pfad), `setWorkingDirectory`
  per DirGuard auf Root beschränkt, `setWorkingDirectoryMcp`, Default-Feld
  Einstellungen → Allgemein → Bilddateien (`dirguard/defaultDir`, leer/„.“/Pfad,
  `dirguard/lastRoot`), User-„Speichern unter" außerhalb Root abgelehnt
  (`checkSaveTarget`). Root-Auswahldialog (`chooseRootDirectory`): Bilddateien
  werden im Dialog SICHTBAR aber deaktiviert (ausgegraut) angezeigt
  (`QFileDialog` Directory-Modus + Proxy-Modell `GreyFilesProxyModel`, das
  Nicht-Verzeichnissen `Qt::ItemIsEnabled` entfernt — `ShowDirsOnly` würde sie
  komplett ausblenden — + Namensfilter der Bildformate; gegen Qt 6 verifiziert).
  FilePanelWidget: Doppelklick/Enter auf Ordner emittiert
  `dirSelected`, „.."-Eintrag nur außerhalb des Root. MCP: 3 neue Tools
  (`skyview_set_working_dir`/`_get_working_dir`/`_get_root_dir`, gesamt 24 Tools),
  alle dateibezogenen Tools über `DirGuard::checkPathAccess(Actor::Mcp, root, …)`
  auf den Root-Baum beschränkt. Tests: `ag17Ag9RootWorkingDir` (tst_mcpserver),
  `ag9DirActivatedNavigates` + angepasster `chooseWorkingDirButton` (tst_filepanel) PASS.
- Build `build-debug` grün, CTest 13/13 PASS (tst_mcpserver 23/23 inkl. AG9).
- **Ist-Stand 2027-01-01 (AG10/AG11, Releases 0.17.3/0.17.4):** umgesetzt wie in den
  AG10/AG11-Sektionen oben beschrieben; Build grün, CTest 13/13 PASS,
  tst_mcpserver 25/25 (inkl. `ag17DirDefaultStartupAndSuppression` und
  `ag17PanelOpenDoesNotSetRoot`), tst_filepanel/tst_mainwindow grün.
