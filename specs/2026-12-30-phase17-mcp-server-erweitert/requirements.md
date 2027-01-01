# Phase 17 — MCP Server erweitert: Requirements (Scope, Entscheidungen, Kontext)

**Branch:** `feature/2026-12-30-phase17-mcp-server-erweitert`
**Referenzen:** Phase 17 in `specs/roadmap.md`; MCP-Konzept und harte Regeln
Phase 16 in `specs/roadmap.md` + `konzepte/MCP-Server.md`; Kernprinzip 13
(MCP-Server) in `specs/mission.md`; Build/Test/Versionierung in
`specs/tech-stack.md` („Test und Validierung", „Versionierung und Repository").

## Scope

Erweiterung der MCP-Schnittstelle aus Phase 16 (`src/mcp/`, 7 Tools) um:

1. **Histogrammtransformation (MTF):** MTF-Parameter (Schwarzpunkt s /
   Mitteltöne m / Weißpunkt h) lesen und setzen — analog „Anwenden"/OK im
   MTF-Fenster (Manipulation, Dirty-Flag wie GUI; keine Persistenz über MCP).
2. **Bilddateiliste auslesen** (Nur-Lesezugriff, analog Bilddatei-Fenster
   Phase 12): Dateiname, Markierungszustand, Größe/Format.
3. **Verzeichnisbaum auslesen** (Nur-Lesezugriff) zur Navigation innerhalb
   des Arbeitsverzeichnisbaums.
4. **Markierung setzen/lesen** der Bilddateiliste per MCP (analog Strg+Klick /
   Strg+M GUI). **User-Entscheid 2026-12-30 (3.):** Dateioperationen auf der
   Markierungsmenge nehmen stattdessen eine **explizite Dateiliste als
   Tool-Argument** (`files: [...]`) — unabhängig von der GUI-Markierung.
- **MTF-Session (User-Entscheid 2026-12-30 (4.)):** zusätzlich zu
  `skyview_mtf_get`/`_set` (direkt/OK-Semantik) die Tools `skyview_mtf_apply`
  („Anwenden" kumulativ auf `m_Process`, m_current bleibt unberührt),
  `skyview_mtf_ok` (Replay nach `m_current`, Dirty-Flag) und `skyview_mtf_cancel`
  (History zurücksetzen, Sitzung verwerfen) — analog GUI-MTF-Dialog.
5. **Unterverzeichnis im Arbeitsverzeichnis anlegen.**
6. **Markierte Bilddateien verschieben, kopieren, löschen, Softlink anlegen.**
7. **Verzeichnis anlegen/löschen innerhalb des Arbeitsverzeichnisses**
   (rmdir nur bei leerem Verzeichnis; kein rekursives Löschen).
8. **Symlink (Softlink) innerhalb des Arbeitsverzeichnisbaums erstellen**
   (Ziel und Linkziel müssen innerhalb auflösen). **User-Entscheid
   2026-12-30 (3.): bestätigt — nur innerhalb des Arbeitsverzeichnisbaums.**
9. **Einzeldatei innerhalb des Arbeitsverzeichnisbaums:** verschieben,
   löschen, Softlink erstellen.
10. **Root-Arbeitsverzeichnis (User-Entscheid 2026-12-30, Phase 17 AG9):**
    Zweistufiges Verzeichnismodell — Root-Arbeitsverzeichnis (nur per GUI
    setzbar: Button „Root-Verzeichnis wählen" im Bilddateifenster oder Menü
    Datei → Öffnen; Verzeichnis der geöffneten Datei wird Root **und**
    Arbeitsverzeichnis) und Arbeitsverzeichnis (gleich oder unterhalb Root;
    wechselbar durch User per Doppelklick/„.." im Bilddateifenster **und**
    per neuem MCP-Tool `skyview_set_working_dir`; „.." wird im Root nicht
    angezeigt). Alle Datei-/Verzeichniszugriffe laufen über eine zentrale
    Prüffunktion mit Actor-Parameter (`User`/`Mcp`, `DirGuard` — Nachfolger
    von `McpPathGuard`): MCP-Dateioperationen nur innerhalb des Root-Baums
    (Pfade relativ zum Arbeitsverzeichnis, kanonisches Ergebnis innerhalb
    Root); MCP darf Root nie setzen. Neues Info-Tool-Paar
    `skyview_get_working_dir` / `skyview_get_root_dir`. Default-Feld unter
    Einstellungen → Allgemein → Bilddateien (persistiert): ` leer` = keine
    Auswahl, `.` = Verzeichnis der letzten Session, sonst direkter Pfad.
    Root extern gelöscht/umbenannt → Root und Arbeitsverzeichnis leer.

## Harte Regeln (aus Phase 16 + Erweiterung Phase 17 AG9, Kernprinzip 13 mission.md)

- Nur relative Pfade innerhalb/unterhalb des Arbeitsverzeichnisses, deren
  kanonisches Ergebnis innerhalb des **Root-Arbeitsverzeichnisses** liegt
  (`DirGuard`); Symlink-Ziele müssen ebenfalls innerhalb des Root auflösen.
- Das **Root-Arbeitsverzeichnis darf nur der User per GUI setzen** — nie
  per MCP-Tool; `skyview_set_working_dir` darf nur innerhalb des Root wechseln.
- Nie überschreiben (auch nicht bei Verschieben/Kopieren/Symlink auf
  existierendes Ziel → isError; nie GUI-Rückfrage aus MCP heraus).
- Nie persistierte Einstellungen (QSettings) ändern.
- Nie das Arbeitsverzeichnis wählen.
- MCP löst keine GUI-Rückfragen aus. **User-Entscheid 2026-12-30 (3.):**
  MTF bei Dirty-Flag → isError („Nur get/set, Dirty→Fehler"); Löschen von
  Dateien/Verzeichnissen ohne GUI-Rückfrage, direkt (isError bei Fehler).
- MCP-Aufrufe asynchron auf den GUI-Thread delegieren (BlockingQueuedConnection
  aus Nicht-GUI-Threads, wie Phase 16).
- Tool-NamenVorschlag: `skyview_mtf_get` / `skyview_mtf_set`,
  `skyview_fs_list` / `skyview_fs_tree`, `skyview_fs_mark`,
  `skyview_fs_mkdir`, `skyview_fs_rmdir`, `skyview_fs_move` / `_copy` /
  `_delete` / `_symlink`, `skyview_file_move` / `_delete` / `_symlink`.
  Jedes Tool mit de/en-Titel und -Beschreibung (menschenlesbar, wie Phase 16).

## AG10/AG11 — Wiedereröffnung 2027-01-01 (User-Entscheid 2027-01-01)

Phase 17 wurde 2027-01-01 um AG10/AG11 ergänzt (Nachtrag zu AG9, Releases
0.17.3/0.17.4) und am selben Tag wieder abgeschlossen.

**AG10 — Verzeichnisregeln: Standard-/Root-/Arbeitsverzeichnis + Startverhalten:**
Drei Verzeichnisebenen — Standard-Verzeichnis (persistiert `dirguard/defaultDir`:
leer / `.` = Root der letzten Sitzung dieser Instanz (`dirguard/lastRoot`) /
direkter Pfad), Root-Verzeichnis (nur User per GUI), Arbeitsverzeichnis (Basis
aller relativen Dateioperationen von User und MCP; bei Root-Wahl = Root). Start-
verhaltens-Matrix: User-Start + MCP aus + leer → keine Aktivität; User-Start + MCP
aktiv + leer → User-Prompt (Hinweis MCP-Server aktiv) + Dialog zum Setzen des
Standard-Verzeichnisses (Verzeichnisauswahldialog neben dem Feld in den
Einstellungen); MCP-Start (stdio `--mcp` oder http in laufender Instanz) + leer →
derselbe Prompt + **Unterdrückung sämtlicher Datei-/Verzeichnisaktionen des MCP**
(isError „kein Root-Arbeitsverzeichnis gesetzt", bis der User per GUI ein Root
setzt; GUI bleibt voll bedienbar; reine Lese-Tools bleiben verfügbar). `.`/Pfad →
Root = Arbeitsverzeichnis = letzter-Session-Root/Pfad; nicht mehr existierendes
Verzeichnis → wie „leer“.

**AG11 — Root-Wahl nur über Root-Button / Menü Datei → Öffnen / CLI-Argument:**
Nur Root-Verzeichnis-Button, Menü Datei → Öffnen und CLI-Dateiargument
(`skyview <datei>`, z. B. „Öffnen mit“ aus dem Dateibrowser) setzen Root =
Arbeitsverzeichnis = Dateiverzeichnis und persistieren `dirguard/lastRoot`
(`openFile(…, setRoot=true)`). Klick im Bilddateifenster, `<`/`>`, Debayer-Neuladen
und MCP `skyview_open_image` setzen das Root nicht (`setRoot=false`) — MCP änderte
bisher implizit das Sitzungs-Root (behoben). SV `.` = zuletzt so gewähltes Root.

## Plattform-Hinweise

- **Symlink unter Windows:** Privileg `SeCreateSymbolicLinkPrivilege` nötig —
  ohne Admin nur mit aktiviertem Entwicklermodus, sonst
  `ERROR_PRIVILEGE_NOT_HELD` (1314). Fehlerfall als isError mit klarer Meldung.
- **manual.md:** Bei Umsetzung sind die MCP-Symlink-Funktion und die
  Windows-Rechtevoraussetzung (Admin/Entwicklermodus) im Handbuch zu
  dokumentieren (Hinweis in roadmap.md Phase 17).

## Kontext

- Phase 16 ist abgeschlossen (Branch `feature/2026-12-30-phase16-mcp-server`,
  CTest 13/13, Release 0.16.0). Phase 17 baut auf `src/mcp/` auf, Source bleibt
  ausschließlich dort.
- Versionierung (tech-stack.md): Phase 17 = Release 0.17.0.
- Tests: Qt Test/CTest in `tests/` (erweitert `tst_mcpserver.cpp`), CI auf
  Linux/Windows/macOS; Build-Verzeichnis analog Phase 16.
- Doku: `manual.md` (MCP-Abschnitte), `CHANGELOG.md`, `CLASS-DIAGRAM.md`,
  `konzepte/MCP-Server.md` fortschreiben.
