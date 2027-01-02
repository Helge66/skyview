# Handbuch — skyview

Dieses Handbuch beschreibt die **aktuelle Version von skyview: @SKYVIEW_DISPLAY_VERSION@**
(Version siehe `specs/tech-stack.md` „Versionierung").
Änderungen an Funktionen und Bedienung werden mit der Programmversionsnummer
im `CHANGELOG.md` dokumentiert (nicht in diesem Dokument).

## Allgemein

**skyview** ist ein Bilddatei-Viewer zur vorwiegend Darstellung von
Astronomiebilddateien. Umsetzung in C/C++ mit nativer Qt6-GUI,
plattformübergreifend für **Linux, Windows und macOS**.

- **Dateiformate:** FIT, XISF, HEIF, TIFF, JPG, PNG, BMP, ARW (Einlesen und
  Speichern; FITS über cfitsio, TIFF über libtiff, HEIF über libheif, ARW über
  libraw, JPG/PNG/BMP über Qt, XISF mit eigenem Parser).
- **Randbedingungen:** Standardmonitore 12–50 Zoll; Auflösungen Full HD,
  WQHD, 4K UHD, 8K UHD.
- **Interne Verarbeitung:** 16-Bit-Pipeline; im **HQ Mode** werden
  >16-Bit-Quellen (FITS BITPIX 32/64/−32/−64, XISF UInt32/Float, TIFF
  32 Bit Float) verlustfrei als Float geladen, bearbeitet und gespeichert.
- **Lizenz:** GNU General Public License v3 — siehe `LICENSE`.

## Oberfläche

- **Menüleiste oben:** Datei (Öffnen, Speichern, Speichern unter, Beenden),
  Funktionen (Transformation, Historie), Einstellungen (Allgemein, Stretch,
  Overlay, MCP),
  Hilfe (**Handbuch**, Über skyview).
- **Bildanzeige zentral:** schwarzer Bildbereich; Letterbox/Pillarbox-Ränder
  in Systemfarbe.
- **Werkzeugleiste unten:** Toggle-Buttons Autostretch (A), Histogramm (H),
  Clipping (●), Sterne-Detection (★), Bilddatei-Fenster (📁); zentriert
  Bildwechsel **<** **>**; Werkzeugmenü; Anzeige-Kurzinfo (HQ-Status,
  Auflösung, Pixelformat); Pixelanzeige rechts.
- **Histogramm-Leiste** (optional) zwischen Bildanzeige und Werkzeugleiste.
- **Bilddatei-Fenster** (optional, rechts): Liste der Bilddateien des
  Arbeitsverzeichnisses mit eigener Menüleiste (**Root-Verzeichnis wählen** /
  Verschieben / Löschen), Markieren per Strg+Klick / Strg+Ziehen / Strg+Leertaste,
  Kontextmenü per rechter Maustaste. **Ab 0.17.0 (AG9):** Doppelklick/Enter auf
  einen Verzeichniseintrag wechselt in dieses Unterverzeichnis; ein Eintrag
  **„.."** (nur sichtbar, wenn das Arbeitsverzeichnis nicht das Root ist)
  wechselt per Doppelklick/Enter eine Ebene hoch; im Root-Arbeitsverzeichnis
  wird „.." nicht angezeigt. Das Root-Arbeitsverzeichnis selbst wird nur
  per Button „Root-Verzeichnis wählen" oder über Datei → Öffnen gesetzt
  (Verzeichnis der geöffneten Datei wird Root **und** Arbeitsverzeichnis).
  Der Root-Auswahldialog zeigt die Bilddateien des jeweiligen Verzeichnisses
  an, aber ausgegraut (nicht auswählbar) — nur Verzeichnisse sind wählbar
  (über ein Proxy-Modell deaktivierte Datei-Einträge).

## Funktionen

- **Bild öffnen/speichern:** Datei → Öffnen… (Strg+O), Speichern (Strg+S),
  Speichern unter… (Strg+Alt+S); nichts wird ohne Rückfrage überschrieben.
- **Bildwechsel im Arbeitsverzeichnis:** Buttons **<** **>** oder **←**/**→**
  mit Wrap-Around; Klick in der Bilddateiliste lädt die Datei.
- **Zoom/Pan:** Mausrad zoomt stufenlos (Zoom-Prozentanzeige 1 s zentral);
  **Strg + linke Maustaste** zieht ein Auswahlfenster (Hineinzoomen),
  von rechts nach links setzt zurück; bei gezoomtem Bild verschiebt die linke
  Maustaste den Ausschnitt.
- **Einpassen:** Letterbox (Default) / Pillarbox per **Strg+L**.
- **Farbkanäle:** RGB/Rot/Grün/Blau per **Strg+1–4**.
- **Stretch:** Funktionen → Transformation → Histogrammtransformation
  (MTF-Fenster mit Schwarzpunkt/Mitteltöne/Weißpunkt, Live-Vorschau,
  „Anwenden"/OK/Abbrechen); Autostretch (Strg+A) schaltet die automatische
  Histogramm-Transformation an/aus. Beim Beenden mit **OK** werden nicht
  angewendete Schieberegler-Änderungen (seit letztem „Anwenden"/OK) per
  Rückfrage angeboten („Änderung anwenden?") — auch wenn vorher nie „Anwenden"
  gedrückt wurde.
- **Overlays:** Histogramm-Leiste (Strg+H, inkl. 16Bit/Kammfilter/
  Helligkeitsstufen), Clipping (Strg+C), Pixelanzeige/Messen (Strg+P),
  Sterne-Detection (Strg+Shift+S).
- **Bilddatei-Fenster** (Strg+F): Dateien markieren (Strg + linke Maustaste,
  Strg+Ziehen, Strg+Leertaste am Marker, Pfeiltasten ↑/↓), markierte Dateien löschen
  (Entf, mit Rückfrage) oder verschieben (Strg+V, Zielordner-Dialog);
  Kontextmenü per rechter Maustaste (Alle markieren / Alle entmarkieren /
  Löschen… / Verschieben…).
- **Historie:** Funktionen → Historie zeigt die Manipulationshistorie des
  Bildes.
- **MCP-Server (ab 0.16.0):** skyview kann als MCP-Server von einer
  KI (MCP-Client) angesteuert werden — über **stdio** und **HTTP auf
  127.0.0.1** (siehe Einstellungen → MCP und das Bedienbeispiel am Ende dieses
  Handbuchs). **Tools:** `skyview_toggle_autostretch` / `_debayer` /
  `_clipping` (ohne „on“ toggeln, mit „on“ gezielt setzen),
  `skyview_set_channel` (rgb/r/g/b), `skyview_get_image` (m_current/m_Process/
  m_original inkl. Metadaten, Historie und Bilddaten als PNG-Preview oder raw),
  `skyview_open_image` und `skyview_save_image_as` (nur relative Pfade innerhalb
  des Arbeitsverzeichnisses; nie überschreiben).
  **Ab 0.17.0 erweitert:** `skyview_mtf_get` / `skyview_mtf_set` (MTF-
  Histogrammtransformation lesen/setzen; bei ungespeicherten Änderungen
  Fehler, keine GUI-Rückfrage) sowie `skyview_mtf_apply` / `skyview_mtf_ok` /
  `skyview_mtf_cancel` (MTF-Session wie im MTF-Fenster: „Anwenden" kumulativ
  auf m_Process, „OK" überträgt nach m_current, „Abbrechen" verwirft),
  `skyview_fs_list` / `skyview_fs_tree` /
  `skyview_fs_mark` (Bilddateiliste und Verzeichnisbaum auslesen, Markierung
  setzen/lesen), `skyview_fs_mkdir` / `skyview_fs_rmdir` (Verzeichnis anlegen,
  nur leer löschen), `skyview_fs_move` / `_copy` / `_delete` / `_symlink`
  (Dateiliste) sowie `skyview_file_move` / `_delete` / `_symlink`
  (Einzeldatei) — alle Dateioperationen nur innerhalb des
  Arbeitsverzeichnisses, nie überschreiben, Löschen ohne GUI-Rückfrage.
  **Ab 0.17.0 (AG9, Root-Arbeitsverzeichnis):** Dateioperationen per MCP sind
  auf den **Root-Verzeichnisbaum** beschränkt (Pfade relativ zum
  Arbeitsverzeichnis, Ergebnis innerhalb Root); das Root-Verzeichnis darf nur
  der User per GUI setzen, nie per MCP. Neue Tools: `skyview_set_working_dir`
  (Arbeitsverzeichnis wechseln, nur innerhalb des Root),
  `skyview_get_working_dir` / `skyview_get_root_dir` (lesen).
  **Ab 0.17.4:** Das Root setzen nur der **Root-Verzeichnis-Button**, **Menü
  Datei → Öffnen** und das **CLI-Dateiargument** (`skyview <datei>`, z. B.
  „Öffnen mit" aus dem Dateibrowser) — Klick im Bilddateifenster, `<`/`>` und
  `skyview_open_image` ändern das Root nicht. SV `.` = zuletzt so gewähltes Root.
  Softlinks (Symlinks) müssen innerhalb des Root-Verzeichnisbaums zeigen;
  unter **Windows** werden dafür **Admin-Rechte oder der Entwicklermodus**
  benötigt. **Der MCP-Server ändert nie persistierte Einstellungen.**
  **Ab 0.17.3 (Startverhalten, Standard-Verzeichnis):** Ist das
  Standard-Verzeichnis **leer** und der MCP-Server **aktiv**, fragt skyview
  beim Start den User mit einem Hinweis (MCP-Server aktiv) und öffnet den
  Dialog zum Setzen des Standard-Verzeichnisses; bis ein Root gesetzt ist,
  sind **alle Datei-/Verzeichnisaktionen des MCP unterdrückt** (Fehler
  „kein Root-Arbeitsverzeichnis gesetzt"), reine Lese-Tools bleiben
  verfügbar. Ohne aktiven MCP-Server und leerem Standard-Verzeichnis passiert
  beim Start nichts. Standard-Verzeichnis `.` = Root der letzten Session,
  Pfad = dieser Pfad (jeweils Root **und** Arbeitsverzeichnis).
- **Hilfe:** Handbuch (dieses Dokument, gerendert) und Über skyview (Version,
  Lizenz).

## Einstellungen

- **Allgemein:** Sprache (Deutsch/Englisch, Default Systemsprache),
  Bilddatei-Fenster (anzeigen, Breite), **Bilddateien** (Standard-Verzeichnis:
  Default für Root- und Arbeitsverzeichnis beim Start: ` leer` = keine Auswahl,
  `.` = Verzeichnis der letzten Session, sonst direkter Pfad; persistiert —
  ab 0.17.0 AG9, Startverhalten ab 0.17.3 siehe MCP-Abschnitt),
  **Stretch** (Autostretch „auto"
  an/aus Strg+A, „Link" verkettet an/aus), **Debayer** („debayer" an/aus mit
  Strg+B, Pattern [Auto, RGGB, BGGR, GBRG, GRBG], Algorithmus
  [RCD (Default), VNG4, AMAZE, AHD, DCB, HPHD, IGV, LMMSE, Fast Debayer],
  Rückfrage-Checkbox ob debayert werden soll), Werkzeugleiste (einzelne
  Buttons ein-/ausblenden), HQ Mode (an/aus).
- **Overlay:** Histogramm (sichtbar Strg+H, log, 16Bit, Kammfilter als
  Dropdown **kein / Median 3 / Median 7** (nur Anzeige, Rohdaten bleiben
  ungefiltert), Helligkeitsstufen, Höhe), Clipping (sichtbar Strg+C, Schwarz-/Weißpunkt),
  Messen/Pixelanzeige (Strg+P), Sternanalyse (Strg+Shift+S).
- **MCP (ab 0.16.0):** Sektion **„MCP Server"** — Checkbox
  **An/Aus** (persistiert, Default aus). Bei „An" startet skyview den
  MCP-Server mit und kann von einer KI (MCP-Client) bedient werden:
  **stdio**-Transport (der Client startet skyview als Subprozess, z. B. mit
  `--mcp`) **und** **HTTP auf 127.0.0.1** (nur Loopback; jede Instanz bekommt
  einen freien OS-Port, z. B. `http://127.0.0.1:41235/mcp`) —
  darüber kann ein externer MCP-Client (URL-basiert) eine **laufende**
  skyview-Instanz steuern. Der Instanzname (**skyview-1**, **skyview-2**, …)
  wird im **Fenstertitel** angezeigt („skyview — 1 : <datei>“), solange der
  MCP-Server läuft. Jede laufende Instanz trägt sich mit ihrem Namen
  (fortlaufend nummeriert) in die Registry
  `$XDG_RUNTIME_DIR/skyview-mcp.json` ein, z. B.
  `{"instances":[{"name":"skyview-1","pid":1234,"port":41235,"url":"http://127.0.0.1:41235/mcp"}]}`.
  Kein Netzwerkzugriff von außen.
  CLI-Flag: `skyview --mcp` startet den MCP-Server unabhängig von der Checkbox.

## Shortcut-Tabelle

Zentrale Liste aller Shortcutkeys (globale Shortcut-Regel siehe
`specs/roadmap.md` Querschnitt):

| Funktion | Taste |
|---|---|
| Farbkanal RGB | Strg+1 |
| Farbkanal Rot | Strg+2 |
| Farbkanal Grün | Strg+3 |
| Farbkanal Blau | Strg+4 |
| Letterbox/Pillarbox umschalten | Strg+L |
| Datei → Öffnen | Strg+O |
| Datei → Speichern | Strg+S |
| Datei → Speichern unter | Strg+Alt+S |
| Autostretch an/aus | Strg+A |
| Histogramm an/aus | Strg+H |
| Clipping-Overlay an/aus | Strg+C |
| Sterne-Detection an/aus | Strg+Shift+S |
| Pixelanzeige (Messen) an/aus | Strg+P |
| Bilddatei-Fenster an/aus | Strg+F |
| Vorheriges Bild im Arbeitsverzeichnis | ← (Pfeiltaste links) |
| Nächstes Bild im Arbeitsverzeichnis | → (Pfeiltaste rechts) |
| Bilddatei in Liste markieren/demarkieren | Strg + linke Maustaste |
| Dateiname unter dem Marker markieren/demarkieren | Strg+Leertaste |
| Markierte Bilddateien löschen | Entf (Löschtaste) |
| Markierte Bilddateien verschieben | Strg+V |
| Debayer an/aus (Bayer-Rohbild entmosaikieren) | Strg+B |
| Information → Metadaten | Strg+M |

**Metadaten-Dialog (Information → Metadaten, Strg+M, Phase 18 AG3):**
Nicht-modaler, schreibgeschützter Dialog mit zwei Sektionen — **Info**
(Dateiname, relativer Pfad, Dateigröße, Zeitstempel) und **Header** (alle
Metadaten des geladenen Bildes, scrollbar). Wird bei Bildwechsel automatisch
aktualisiert, solange er offen ist.

**Werkzeugleiste (Phase 18 AG4):** Die Anzeige-Kurzinfo rechts zeigt neben dem
HQ-Badge das **Farbmodell** des geladenen Bildes (MONO / RGB / RGBA / CMYK),
die Auflösung (z. B. 5112x4100) und das Bildpunktformat (z. B. 32 Bit Float)
sowie die Pixelinformation unter dem Mauszeiger.

**Debayer:** Beim Einlesen wird anhand Dateityp und Metadaten
erkannt, ob ein Bild debayer-fähig ist (Mono-Rohdaten mit Bayer-Muster, z. B.
FITS/XISF mit `BAYERPAT`, TIFF mit CFA). Debayering ist ein **fundamentaler
Eingriff auf die Bilddaten** und erfolgt beim **Einlesen auf das Original
(`m_original`)**: Debayer aktiv → debayertes Bild gespeichert, sonst Rohbild;
kein Eintrag in der Änderungshistorie. Der Toolbar-Toggle **B** (Strg+B) lädt
die **Bilddatei mit neuer Debayer-Vorgabe neu ein** — bei Manipulationen zuvor
Rückfrage auf Verwerfen aller Änderungen; während einer laufenden Manipulation
gesperrt; ausgegraut, wenn das Bild bereits RGB ist. Pattern (Auto/ manuell),
Algorithmus und Rückfrage-Checkbox („Nein" gilt nur für dieses Bild) unter
Einstellungen → Allgemein → Debayer. Debayer ist **keine Manipulation**: kein
Dirty-Flag, keine Speicher-Rückfrage beim Bildwechsel. **Toggle-Reihenfolge in
der Werkzeugleiste:** Autostretch, Debayer, Histogramm, Clipping, Star
Detection, DateinamenMenü (alle gleiche Größe).

Unter **Einstellungen** tragen nur die Sektions-Zeilen einen Shortcut — als
grauer Hinweis inline rechts direkt hinter der Funktions-Checkbox sichtbar.
Shortcutkeys sind fest im Programm vorgegeben.

## MCP-Zugang für eine KI: laufende Instanz finden und verbinden (ab 0.16.0)

Eine KI (MCP-Client) erreicht skyview auf zwei Wegen:

1. **stdio (Subprozess):** Die KI startet `skyview --mcp` als eigenen Prozess
   und spricht JSON-RPC (zeilenweise, newline-delimited) über stdin/stdout.
   So ist die KI immer mit „ihrer“ Instanz verbunden. **Ab 0.17.7 headless:**
   Start mit `--mcp` läuft **ohne Display** — skyview setzt die Qt-Platform
   auf `offscreen`, das Fenster bleibt unsichtbar; ein MCP-Client (z. B.
   Mistral Desktop) kann skyview so auch ohne DISPLAY/Wayland-Session als
   Subprozess starten (sonst Abbruch des Qt-xcb-Plugins beim Start). Nur das
   CLI-Flag `--mcp` schaltet in den Headless-Modus; der normale GUI-Start
   (auch mit MCP-Checkbox an) zeigt das Fenster wie gewohnt.
2. **HTTP auf Loopback (laufende Instanz):** Ist in skyview
   **Einstellungen → MCP → „MCP Server“ an**, hostet jede laufende Instanz
   Streamable HTTP **nur auf 127.0.0.1** (kein externer Netzwerkzugriff) am
   Pfad `/mcp`.

**Instanz finden (Discovery):** Beim Start trägt sich jede Instanz in die
Registry-Datei ein (Verzeichnis: `$XDG_RUNTIME_DIR`, Fallback
`QStandardPaths::TempLocation`, z. B. `/run/user/1000`):

```
$XDG_RUNTIME_DIR/skyview-mcp.json
{"instances":[{"name":"skyview-1","pid":1234,"port":41235,"url":"http://127.0.0.1:41235/mcp"}, …]}
```

Die KI liest die Datei, wählt den gewünschten Eintrag (z. B. an `name`
`skyview-1`, `skyview-2`, … — die Nummer steht auch im Fenstertitel der
Instanz als `skyview — 1 : <datei>`) und verbindet sich mit dessen `url`.
Jede Instanz hat ihren eigenen freien Port. Tote Instanzen (PID nicht mehr
lebendig) werden beim nächsten Start automatisch aus der Registry entfernt.

### Endpunkte: stdio und HTTP im Vergleich

| | **stdio** | **HTTP (Loopback)** |
|---|---|---|
| Start | MCP-Client startet `skyview --mcp` als Subprozess (ab 0.17.7 headless/offscreen, s. o.) | MCP-Server an (Checkbox **Einstellungen → MCP** oder `--mcp`) in einer laufenden GUI-Instanz |
| Transport | JSON-RPC 2.0, zeilenweise über stdin/stdout | Streamable HTTP auf `http://127.0.0.1:<port>/mcp` (port = 0, OS-assigned) |
| Authentifizierung | keine (lokaler Subprozess) | keine — nur Loopback 127.0.0.1, kein externer Zugriff |
| Discovery | entfällt — der Client hält den Subprozess | Registry `$XDG_RUNTIME_DIR/skyview-mcp.json` mit PID-Lebendcheck |
| Methoden | `initialize`, `notifications/initialized`, `tools/list`, `tools/call`, `ping` | dieselben Methoden über HTTP-POST |
| Fehlerverhalten | Aufruf vor `notifications/initialized` → Fehler „not initialized"; kein Exit bei stdin-EOF | HTTP-Fehlerstatus bei gestörter Session; tote Instanzen werden aus der Registry entfernt |
| Lebenszyklus | Prozess lebt, solange der Client ihn hält | Registrierung beim MCP-Start, Deregistrierung beim Beenden der Instanz |

**Beispiel-Session (stdio):** `initialize` → `skyview_open_image` →
`skyview_toggle_debayer` / `skyview_toggle_autostretch` → `skyview_get_image`.

**Tools (24):** `skyview_toggle_autostretch`, `skyview_toggle_debayer`,
`skyview_toggle_clipping` (ohne „on“ toggeln, mit „on“ gezielt setzen),
`skyview_set_channel` (rgb/r/g/b), `skyview_get_image` (state
current/process/original; include metadata/history/pixels; pixels als
PNG-Preview oder raw), `skyview_open_image`, `skyview_save_image_as`,
`skyview_mtf_get` / `skyview_mtf_set`, `skyview_mtf_apply` / `skyview_mtf_ok` / `skyview_mtf_cancel` (MTF-Session: „Anwenden" kumulativ auf m_Process, dann OK nach m_current bzw. Abbrechen), `skyview_fs_list` / `skyview_fs_tree` /
`skyview_fs_mark`, `skyview_fs_mkdir` / `skyview_fs_rmdir`,
`skyview_fs_move` / `_copy` / `_delete` / `_symlink`,
`skyview_file_move` / `_delete` / `_symlink`, `skyview_set_working_dir` /
`skyview_get_working_dir` / `skyview_get_root_dir` (ab 0.17.0 AG9:
Root-Arbeitsverzeichnis — alle Dateioperationen nur innerhalb des
**Root-Verzeichnisbaums** (Pfade relativ zum Arbeitsverzeichnis); nie
überschreiben; Symlinks nur innerhalb; das Root-Verzeichnis wird nie vom
MCP-Server gewählt, nur der User setzt es per GUI; das Arbeitsverzeichnis darf
per MCP nur innerhalb des Root gewechselt werden; Windows: Admin/
Entwicklermodus für Symlinks).

**Harte Regeln (immer):** nur relative Pfade stumpf innerhalb des
Root-Arbeitsverzeichnisses; nie eine bestehende Datei überschreiben; das
Root-Arbeitsverzeichnis wird nie vom MCP-Server gewählt; persistierte
Einstellungen (QSettings) werden nie geändert.

## Beispiel: skyview aus der VS-Code-AI-Console bedienen (MCP, ab 0.16.0)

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

Die KI ruft die MCP-Tools `skyview_toggle_autostretch { "on": true }` (ohne „on“
wird getoggelt), `skyview_set_channel { "channel": "r" }` und
`skyview_get_image { "state": "original", "include": ["metadata", "history", "pixels"] }`
auf und fasst die Antworten im Chat zusammen. Erlaubt sind außerdem die
Toggles Debayer und Clipping sowie das **Einlesen** (`skyview_open_image`) und
**„Speichern unter“** (`skyview_save_image_as`) von Bilddateien, z. B.
`skyview_open_image { "path": "sub/m42.fit" }`. Der MCP-Server arbeitet **nur
innerhalb und unterhalb des Arbeitsverzeichnisses** (nur relative Pfade, nie die
Quelldatei überschreiben) und wählt das Arbeitsverzeichnis nie selbst;
**persistierte Einstellungen kann er nicht ändern**.
