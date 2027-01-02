# MCP-Server — Konzeptvorschlag (Phase 16)

**Status:** Konzept (User-Entscheid 2026-12-30) — **umgesetzt in Phase 16** (AG1–AG9, Branch `feature/2026-12-30-phase16-mcp-server`) **und Phase 17** (14 weitere Tools, Release 0.17.0, Branch `feature/2026-12-30-phase17-mcp-server-erweitert`; Ist-Stand siehe `specs/2026-12-30-phase16-mcp-server/plan.md` und `specs/2026-12-30-phase17-mcp-server-erweitert/plan.md`).
**Bezug:** roadmap.md Phase 16, mission.md Kernprinzip 13, tech-stack.md Architektur.
**Ziel:** Eine KI (MCP-Client) soll das laufende skyview bedienen und seinen
Bildzustand lesen können — ohne jemals persistierte Einstellungen zu verändern.

---

## 1. Architektur

```
MCP-Client (KI, z. B. Claude Desktop / Agent)
        │  stdio (JSON-RPC 2.0, MCP-Protokoll)
        ▼
┌──────────────────────────────┐
│ skyview (einzige Instanz)    │  ← MCP-Server, eingebettet via SDK
│  ┌────────────────────────┐  │
│  │ MCP-Server (src/mcp/)   │  │  übersetzt MCP-Tools → MainWindow-Aufrufe
│  └──────────┬─────────────┘  │
│             ▼                │
│  MainWindow / ImageView /    │
│  m_original · m_current ·     │
│  m_Process                   │
└──────────────────────────────┘
```

- **Transport: stdio und HTTP auf 127.0.0.1 (User-Entscheid 2026-12-30).**
  - **stdio:** Der MCP-Client startet skyview als Subprozess und kommuniziert
    über stdin/stdout (MCP-Standardtransport, plattformneutral auf Linux,
    Windows und macOS).
  - **HTTP auf 127.0.0.1 zusätzlich:** Sobald MCP aktiv ist, hostet skyview
    außerdem MCP über Streamable HTTP **nur auf Loopback** (127.0.0.1,
    pro Instanz ein freier OS-assigned Port; Pfad `/mcp`; mcp::HttpServerHost). Darüber können
    externe MCP-Clients mit URL-Konfiguration (`http://127.0.0.1:<port>/mcp`)
    sich mit einer **laufenden** Instanz verbinden (z. B. gestartet via GUI,
    Debugger/launch.json oder Dateizuordnung). Jede Instanz registriert sich
    fortlaufend nummeriert als **skyview-1**, **skyview-2**, … mit pid/port/url
    in der Registry `$XDG_RUNTIME_DIR/skyview-mcp.json`
    (`{"instances":[{"name":"skyview-1","pid":…,"port":…,"url":"http://127.0.0.1:<port>/mcp"}]}`;
    Locking via QLockFile, Stale-Cleanup über PID-Lebendcheck). Kein Netzwerkzugriff von außen.
  - Beide Transporte bedienen dieselben Tools; die harten Regeln gelten
    unverändert.
- **SDK: Neumann-Labs/mcp-cpp** (C++20, MCP-Protokollrevision 2025-11-25,
  JSON-RPC 2.0, stdio-Transport). Einbindung als Abhängigkeit im CMake-Projekt;
  Build und Unit-Tests (Qt Test/CTest) laufen wie gehabt auf allen drei
  Plattformen in der CI.
- **Lebenszyklus: nur die laufende Instanz.** Der MCP-Server steuert ausschließlich
  die skyview-Instanz, in der er läuft. Er startet keine weiteren Prozesse und
  beendet skyview nicht.
- **Start-Schalter:** Menü **Einstellungen → MCP → Sektion „MCP Server"** mit
  persistierter Checkbox **„An/Aus"** (QSettings, Default **aus**). Bei „an"
  startet der MCP-Server zusammen mit skyview; die stdio-Schleife läuft parallel
  zur GUI (GUI bleibt sichtbar — der Mensch sieht, was die KI tut; auf headless-
  Systemen ist die Qt-Offscreen-Plattform möglich). Bei „aus" verhält sich
  skyview wie bisher.
- **Nebenläufigkeit:** MCP-Aufrufe treffen asynchron zur GUI ein und werden auf den
  Qt-Hauptthread (queued) an `MainWindow` delegiert, damit GUI und MCP-Server nie
  gleichzeitig auf den Bildzustand zugreifen.

## 2. MCP-Tools (die Werkzeuge der KI)

Alle Tool-Namen und -Beschreibungen sind **selbsterklärend und menschenlesbar**
(de/en analog der UI-Sprache), inklusive JSON-Schema für Ein-/Ausgabe.

| Tool | Wirkung | Interner Aufruf (nicht-persistierend) |
|---|---|---|
| `skyview_toggle_autostretch { on: bool }` | Toolbar-Toggle **Autostretch** an/aus | `MainWindow::setAutoStretch(on, /*persist=*/false)` |
| `skyview_toggle_debayer { on: bool }` | Toolbar-Toggle **Debayer** an/aus (lädt die Datei mit neuer Debayer-Vorgabe neu, inkl. üblicher Rückfrage bei ungespeicherten Änderungen) | `MainWindow::setDebayerActive(on)` |
| `skyview_toggle_clipping { on: bool }` | Toolbar-Toggle **Clipping** an/aus | `MainWindow::setClippingVisible(on, /*persist=*/false)` |
| `skyview_get_image { state: "current" \| "process" \| "original", include: ["metadata","history","pixels"] }` | Liest **Bildinhalt** `m_current` / `m_Process` / `m_original` | Lesezugriff auf die `ImageDocument`-Objekte |
| `skyview_histogram_get { bits?: 16 \| 8, document?: "current" \| "process" }` (Phase 18 AG2) | Liest das **Histogramm** des gewählten Dokuments: 16 Bit = 65536 Bins (Default), 8 Bit = 256 Bins; Antwort pro Kanal (R/G/B bzw. Mono) mit Name, Farbe, Bins-Array. Nur-Lesezugriff | `Histogram::computeAll16()` / `computeAll()` auf dem Dokument |
| `skyview_set_channel { channel: "rgb" \| "r" \| "g" \| "b" }` | Kanalwahl der Anzeige **RGB / R / G / B** umschalten | `MainWindow`-Kanal-Actions (Strg+1–4) |
| `skyview_open_image { path: string }` | Bilddatei **einlesen** — nur relativer Pfad innerhalb/unterhalb des Arbeitsverzeichnisses; nur von skyview lesbare Formate | `MainWindow::openFile()` nach Pfad-Validierung; übliche Dirty-Rückfrage bleibt GUI-seitig |
| `skyview_save_image_as { path: string, format?: string, pixelFormat?: string }` | **„Speichern unter“** — nur relativer Pfad innerhalb/unterhalb des Arbeitsverzeichnisses; **nie die Quelldatei überschreiben** (bei existierender Zieldatei Fehler, das Überschreiben bleibt der GUI-Rückfrage vorbehalten) | `MainWindow::saveTo()` nach Pfad-Validierung |
| `skyview_mtf_get {}` / `skyview_mtf_set { s, m, h, channel? }` (ab 0.17.0) | MTF-Histogrammtransformation lesen/setzen (direkt/OK-Semantik: Manipulation auf m_current, Dirty-Flag; bei Dirty oder laufender MTF-Sitzung **Fehler**, keine GUI-Rückfrage aus MCP) | `MainWindow::mtfParametersMcp()` / `applyMtfMcp()` |
| `skyview_mtf_apply { s, m, h, channel? }` / `skyview_mtf_ok {}` / `skyview_mtf_cancel {}` (ab 0.17.0, User-Entscheid 2026-12-30 (4.)) | MTF-Session wie GUI-MTF-Dialog: „Anwenden" kumulativ auf `m_Process` (m_current bleibt unberührt, kein Dirty), „OK" spielt per Replay nach `m_current` (Dirty-Flag), „Abbrechen" setzt die History zurück | `MainWindow::applyMtfSessionMcp()` / `mtfSessionOkMcp()` / `mtfSessionCancelMcp()` |
| `skyview_fs_list {}` / `skyview_fs_tree { path?, recursive? }` (ab 0.17.0) | Bilddateiliste / Verzeichnisbaum des Arbeitsverzeichnisses auslesen (Nur-Lesezugriff) | `MainWindow::imageFilesInWorkingDir()`, `filePanelSelectedMcp()` |
| `skyview_fs_mark { files: string[], on?: bool }` (ab 0.17.0) | Markierung der Bilddateiliste setzen/aufheben (nur Sitzung) | `MainWindow::setFilePanelSelectionMcp()` |
| `skyview_fs_mkdir { path }` / `skyview_fs_rmdir { path }` (ab 0.17.0) | Verzeichnis anlegen / löschen (nur leer; nie das Arbeitsverzeichnis selbst) | `QDir::mkpath` / `rmdir` nach Pfad-Validierung |
| `skyview_fs_move { files, dest }` / `_copy` / `_delete { files }` / `_symlink { files, dest }` (ab 0.17.0) | Dateioperationen auf expliziter Dateiliste innerhalb des Arbeitsverzeichnisses; Kollision → Fehler (nie überschreiben); Löschen ohne GUI-Rückfrage | `QFile::rename/copy/remove/link` nach Pfad-Validierung |
| `skyview_file_move { path, dest }` / `_delete { path }` / `_symlink { path, link }` (ab 0.17.0) | Einzeldatei-Operationen innerhalb des Arbeitsverzeichnisses (gleiche Regeln) | wie oben |
| `skyview_set_working_dir { path }` (ab 0.17.0, AG9) | **Arbeitsverzeichnis wechseln** — nur relativer Pfad, Ziel muss gleich oder unterhalb des **Root-Arbeitsverzeichnisses** liegen; das Root selbst darf nie per MCP gesetzt werden | `DirGuard::checkSetWorkingDir(Actor::Mcp, …)` + `MainWindow::setWorkingDirectory()` |
| `skyview_get_working_dir {}` / `skyview_get_root_dir {}` (ab 0.17.0, AG9) | Aktuelles Arbeitsverzeichnis / Root-Arbeitsverzeichnis lesen (Transparenz) | Lesezugriff auf `MainWindow` |

*Plattform-Hinweis (ab 0.17.0):* Symlinks benötigen unter Windows das Privileg
`SeCreateSymbolicLinkPrivilege` (Admin oder Entwicklermodus, sonst
`ERROR_PRIVILEGE_NOT_HELD`); in `manual.md` dokumentiert.

### 2.1 `skyview_get_image` — Aufbau der Antwort

- `metadata`: alle Metadaten des Dokuments (`QMap<QString,QString>`), plus
  Quellpfad, Formatkennung, Quell-Bittiefe/Datentyp, Auflösung, Dirty-Flag,
  Debayer-Info.
- `history` (nur bei `state="original"`): chronologische Liste der
  Manipulationen (Typ, Parameter s/m/h, Kanalmaske, Autostretch-Parameter) —
  1:1 die Einträge aus `OriginalDocument::history()`, menschenlesbar aufbereitet
  (z. B. „MTF-Streckung (s=…, m=…, h=…, Kanäle RGB)" wie im Historie-Dialog).
- `pixels`: Bilddaten als base64-kodiertes PNG (Preview, plattformneutral) und auf
  Wunsch als Rohdaten (internes QImage-Format bzw. FITS-Rohwerte), damit auch
  HQ-Float-Bilder (`Format_RGBX32FPx4`) verlustfrei gelesen werden können.
  Preview vs. Rohdaten ist Schalter im Tool (`pixels: "preview" | "raw" | "none"`).

### 2.2 Rückgabewerte / Fehler

Jedes Tool antwortet mit strukturiertem JSON: Erfolg mit dem neuen Zustand
(z. B. aktueller Toggle-State, Kanal, Bild-Metadaten) oder einem Klartext-Fehler
mit Angabe der fehlerliefernden Funktion (analog `SkyviewError`-Konvention).

## 3. Root-Arbeitsverzeichnis-Regel (grundsätzliche Vorgabe, ab 0.17.0 AG9)

Zwei Verzeichnisebenen: **Root-Arbeitsverzeichnis** (höchstes wählbares
Verzeichnis, nur per GUI durch den User setzbar — Button „Root-Verzeichnis
wählen" im Bilddateifenster oder Menü Datei → Öffnen) und
**Arbeitsverzeichnis** (gleich oder unterhalb des Root; wechselbar durch
User per Doppelklick/„.." im Bilddateifenster und per MCP-Tool
`skyview_set_working_dir`). Alle Datei-/Verzeichniszugriffe laufen über die
**zentrale Prüffunktion `DirGuard` mit Actor-Parameter (`User`/`Mcp`)**.

Der MCP-Server darf **nur innerhalb und unterhalb des Root-Arbeitsverzeichnisses**
arbeiten:

- Jeder dateibezogene MCP-Zugriff (Lesen/Schreiben/Löschen/Verchieben/Verknüpfen
  von Dateien und Verzeichnissen) ist auf Pfade **innerhalb des Root-Baums**
  beschränkt — betrifft neben
  `skyview_open_image`/`skyview_save_image_as` alle `skyview_fs_*`/`skyview_file_*`-Tools
  (inkl. Symlink-Zielen). Sie akzeptieren
  **nur relative Pfade**, aufgelöst gegen das aktuelle Arbeitsverzeichnis; das
  kanonische Ergebnis muss innerhalb des Root liegen. Absolute Pfade und
  `..`-Escapes über die Root-Grenze hinaus werden abgelehnt. Technische
  Absicherung: `DirGuard::checkPathAccess(Actor::Mcp, root, workingDir, path)`
  per `QDir::cleanPath` + Realpath-Auflösung; alles außerhalb des Root wird
  abgelehnt (Tool-Ergebnis: Fehler „Pfad liegt außerhalb des
  Root-Arbeitsverzeichnisses").
- Der MCP-Server darf **nie das Root-Arbeitsverzeichnis wählen** — Root setzen
  ist ausschließlich dem User in der GUI vorbehalten: **Root-Verzeichnis-Button**,
  **Menü Datei → Öffnen** oder **CLI-Dateiargument** (`skyview <datei>` /
  „Öffnen mit" aus dem Dateibrowser); Klick im Bilddateifenster, `<`/`>` und
  Debayer-Neuladen zählen nicht (User-Entscheid 2027-01-01).
  (`DirGuard::checkSetRoot(Actor::Mcp, …)` → immer abgelehnt; `skyview_open_image`
  ändert das Root der Sitzung nicht). Das
  **Arbeitsverzeichnis** darf per `skyview_set_working_dir` gewechselt werden,
  aber nur innerhalb des Root (`DirGuard::checkSetWorkingDir`).
- **„Speichern“ auf die Quelldatei ist über MCP nicht erreichbar** (kein
  Tool-Pfad zu `MainWindow::save()`); `skyview_save_image_as` verweigert bei
  existierender Zieldatei mit Fehler — ein Überschreiben ist nur über die
  GUI-Rückfrage durch den User möglich (Kernprinzip 3). User-„Speichern unter"
  außerhalb des Root wird abgelehnt (Root wechselt nie „heimlich").
- Reine In-Memory-Operationen (Toggles, Kanalwahl, Lesen der geladenen
  Bilddokumente `m_current`/`m_Process`/`m_original` inkl. Historie/Metadaten)
  berühren keine Dateien und sind von der Regel nicht betroffen.
- **„Speichern“ auf die Quelldatei ist über MCP nicht erreichbar** (kein
  Tool-Pfad zu `MainWindow::save()`); `skyview_save_image_as` verweigert bei
  existierender Zieldatei mit Fehler — ein Überschreiben ist nur über die
  GUI-Rückfrage durch den User möglich (Kernprinzip 3).
- Reine In-Memory-Operationen (Toggles, Kanalwahl, Lesen der geladenen
  Bilddokumente `m_current`/`m_Process`/`m_original` inkl. Historie/Metadaten)
  berühren keine Dateien und sind von der Regel nicht betroffen.

### 3.1 Standard-Verzeichnis und Startverhalten (ab 0.17.3, User-Entscheid 2027-01-01)

Drei Verzeichnisebenen: **Standard-Verzeichnis** (persistiertes Feld Einstellungen →
Allgemein → Bilddateien, `dirguard/defaultDir`: `leer` / `.` = Root der letzten
Sitzung dieser Instanz (`dirguard/lastRoot`) / direkter Pfad), **Root-Verzeichnis**
(nur User per GUI) und **Arbeitsverzeichnis** (Basis aller relativen Dateioperationen;
bei Root-Wahl = Root; wechselbar durch User im Bilddateifenster und per MCP innerhalb
des Root). Startverhalten:

- User-Start, MCP deaktiviert, Standard-Verzeichnis leer → keine Aktivität.
- User-Start, MCP aktiv, Standard-Verzeichnis leer → Aufforderung an den User zum
  Setzen des Standard-Verzeichnisses (Hinweis: MCP-Server aktiv) und Öffnen des
  Verzeichnisauswahldialogs neben dem Feld in den Einstellungen
  (`MainWindow::promptStandardDirAtStartup`).
- MCP-Start (stdio via `--mcp` oder http in der laufenden Instanz), Standard-Verzeichnis
  leer → dieselbe Aufforderung; **sämtliche Datei-/Verzeichnisaktionen des MCP sind
  unterdrückt**, bis der User per GUI ein Root setzt (GUI bleibt voll bedienbar).
- Standard-Verzeichnis = `.` → Root der letzten Sitzung (zuletzt per Root-Button,
  Menü Datei → Öffnen oder CLI-Dateiargument gewähltes Root, `dirguard/lastRoot`),
  = Pfad → dieser Pfad, jeweils als Root **und** Arbeitsverzeichnis; existiert das
  aufgelöste Verzeichnis nicht mehr, wird es wie `leer` behandelt
  (`MainWindow::applyDirDefaultAtStartup`). Klick im Bilddateifenster und `<`/`>`
  ändern `lastRoot` nicht (User-Entscheid 2027-01-01).

**Unterdrückung (technisch):** Solange kein Root gesetzt ist, liefern alle
dateibezogenen MCP-Tools (`skyview_open_image`, `skyview_save_image_as`,
`skyview_fs_*`, `skyview_file_*`, `skyview_set_working_dir`) `isError` mit dem
Hinweis „kein Root-Arbeitsverzeichnis gesetzt" (`DirGuard` → `root_not_set`,
Meldung über `McpBridge`). Reine Lese-/Status-Tools (`skyview_get_root_dir`,
`skyview_get_working_dir`, Toggles, Bild lesen, MTF) bleiben verfügbar.

## 4. Absolute Sperre: keine persistierten Einstellungen ändern

Der MCP-Server darf **niemals** QSettings/persistierte Einstellungen verändern.

- **Erlaubt:** nicht-persistierende Zustände — Toolbar-Toggles (Autostretch,
  Debayer, Clipping) mit `persist=false` bzw. `setDebayerActive()`, Kanalwahl,
  sowie alle Lesezugriffe.
- **Verboten:** jeglicher Schreibzugriff auf QSettings (alle Menü-Einstellungen,
  inkl. des MCP-An/Aus-Schalters selbst, Sprache, Overlay-Parameter, Debayer-
  Pattern/Algorithmus, HQ Mode, Werkzeugleisten-Sichtbarkeit …).
- **Technische Absicherung:** Das MCP-Layer ruft ausschließlich die explizit als
  nicht-persistierend gekennzeichneten Pfade; es gibt im MCP-Code keinen Pfad zu
  `QSettings::setValue`. **Unit-Test:** nach einer Folge von MCP-Aufrufen wird
  verifiziert, dass die QSettings unverändert sind.

## 5. Transparenz für den Entwickler (Mensch)

- Dieses Dokument beschreibt Architektur und Tools menschenlesbar.
- Tool-Namen/-Beschreibungen sind selbsterklärend (de/en), das JSON-Schema ist
  in der MCP-Antwort (`tools/list`) einsehbar.
- `CLASS-DIAGRAM.md` führt das MCP-Modul (`src/mcp/`) und seine Schnittstelle zu
  `MainWindow` mit (Pflicht bei jeder Strukturänderung, Querschnitt roadmap.md).
- Die KI sieht im GUI-Fenster dasselbe Bild wie der Mensch — keine versteckten
  Zustände.
- **Bedienungsanleitung:** Die MCP-Funktion ist in `manual.md` dokumentiert
  (Funktion + Bedienbeispiel, z. B. skyview aus der VS-Code-AI-Console bedienen).

### 5.1 Bedienbeispiel: skyview aus der VS-Code-AI-Console (Copilot Chat)

Voraussetzung: In skyview ist **Einstellungen → MCP → Sektion „MCP Server"**
auf **An** gestellt. VS Code konfiguriert skyview als MCP-Server, z. B. in
`.vscode/mcp.json`:

```json
{
  "servers": {
    "skyview": {
      "command": "skyview",
      "args": []
    }
  }
}
```

Im Copilot-Chat (VS Code AI Console) kann der User dann z. B. schreiben:

> „Schalte in skyview den Autostretch an, zeige den Rot-Kanal und lies mir
> das Originalbild inklusive Historie und Metadaten."

Die KI ruft daraufhin die MCP-Tools auf:

```
skyview_toggle_autostretch { "on": true }
skyview_set_channel        { "channel": "r" }
skyview_get_image          { "state": "original",
                             "include": ["metadata", "history", "pixels"] }
```

und erhält die strukturierten Antworten (neuer Toggle-State, Kanal, Metadaten,
History-Einträge, Bild als base64-PNG/Rohdaten) und kann sie im Chat
zusammenfassen. Das Arbeitsverzeichnis wählt weiterhin nur der User in der
GUI — die KI arbeitet ausschließlich innerhalb desselben.

Die KI kann außerdem **Bilder einlesen und „speichern unter“**, z. B.:

```
skyview_open_image      { "path": "sub/m42.fit" }
skyview_save_image_as   { "path": "sub/m42-bearbeitet.fit" }
```

— immer nur mit relativem Pfad innerhalb/unterhalb des Arbeitsverzeichnisses;
die Quelldatei wird nie überschrieben, das Arbeitsverzeichnis nie gewechselt.

## 6. Plattformen

stdio ist plattformneutral; Neumann-Labs/mcp-cpp baut auf Linux, Windows und
macOS. Build, Unit-Tests und CI (GitHub Actions) laufen auf allen drei
Plattformen wie bisher (tech-stack.md „Test und Validierung"). Der MCP-Sourcecode
liegt vollständig in `src/mcp/`.

## 7. Mitpflege in jeder Entwicklungsphase

- MCP-Server und Schnittstelle sind **Bestandteil jeder Phase**: Jede neue
  Funktion, die für die KI relevant ist, wird per **User-Entscheid** (Rückfrage-Regel,
  Datum im betroffenen Spec) in die Schnittstelle aufgenommen und **automatisch
  im MCP-Server eingepflegt** — die Phase ist erst abgeschlossen, wenn Doku
  (`konzepte/MCP-Server.md`), `CLASS-DIAGRAM.md`, Unit-Tests und MCP-Tools
  konsistent sind.
- Änderungen an bestehenden Tools sind versioniert und abwärtskompatibel oder
  werden mit User-Entscheid umgestellt.

## 8. Offene Punkte (zur Freigabe in der Implementierungsphase)

- Exakte JSON-Schema-Versionierung der Tools (MCP-Protokollrevision festhalten).
- Umgang mit modalen Rückfragen (z. B. Debayer-Neuladen bei Dirty-Flag): die KI
  bekommt den Rückfrage-Text als Tool-Ergebnis und kann nicht selbst bestätigen —
  Vorschlag: Tool antwortet „Rückfrage offen, User muss bestätigen" (GUI bleibt
  maßgeblich, Kernprinzip 3).
- Umfang von `pixels: "raw"` (Größe großer Bilder, ggf. chunked).
