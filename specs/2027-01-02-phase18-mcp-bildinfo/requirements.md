# Phase 18 — MCP + Bildinfo: Requirements (Scope, Entscheidungen, Kontext)

**Branch:** `feature/2027-01-02-phase18-mcp-bildinfo`
**Version:** Release 0.18.0 (SemVer-Regel tech-stack.md: Minor = Phasennummer
beim Abschluss der Phase; aktueller Stand 0.17.8 → 0.18.0)
**Referenzen:** Phase 18 in `specs/roadmap.md`; Kernprinzipien 5, 6, 10, 11,
13 in `specs/mission.md`; Build/Test/Versionierung in `specs/tech-stack.md`;
MCP-Konzept in `konzepte/MCP-Server.md`; Phase-16/17-Specs
`specs/2026-12-30-phase16-mcp-server/` und
`specs/2026-12-30-phase17-mcp-server-erweitert/`.

## Scope

Phase 18 erweitert skyview in vier Richtungen:

0. **Histogramm: Tooltip-Pooling-Fix + Kammfilter wählbar** — `hoverTextAt`
   poolt immer über Pixelspalten; bei 256 Bins und breiten Widgets ist
   `hi < lo` → Tooltip zeigt R=G=B=0. Fix: bei `m_bins <= cols` direkt den
   Bin aus der X-Position (konsistent zu `paintEvent`). Kammfilter-Checkbox
   unter Einstellungen → Overlay → Histogramm wird zum **persistierten Dropdown**
   mit **kein (Default) / Median 3 / Median 7**; `medianFilter()` um
   Fenster-Parameter erweitern. Nur Anzeige, Rohdaten ungefiltert (Kernprinzip 8).
1. **MCP-Schnittstelle: Histogramm auslesen** — neues MCP-Tool
   `skyview_histogram_get` in `src/mcp/`, liefert das Histogramm des aktuell
   angezeigten Bildes mit wählbarer Bittiefe (16 Bit Default / 8 Bit) und
   Kanalinfo (R/G/B bzw. Mono). **Ziel-Dokument wählbar:** `m_current` oder
   `m_Process` (Parameter `document`: „current" (Default) / „process").
2. **Metadaten-Anzeige** — neuer Menüpunkt **Information → Metadaten**
   (Shortcut **Strg+M**), nicht-modaler Dialog mit zwei Sektionen:
   „Info" (Zeitstempel, Dateigröße, Dateiname, Pfad) oben und „Header"
   (alle Header-Daten der Bilddatei, scrollbar) darunter. Nur-Lese.
   **Metadatenquelle:** `ImageDocument::metadata()` (QMap<QString,QString>),
   wird bereits beim Einlesen von allen 8 Formaten befüllt (FIT, XISF,
   HEIF, TIFF, JPG, PNG, BMP, ARW) und liegt in `m_original`, `m_current`
   und `m_Process` vor. Der Dialog liest aus `m_current`.
3. **Werkzeugleiste: Farbmodell** — die Anzeige-Kurzinfo in der unteren
   Werkzeugleiste wird um das Farbmodell (MONO, RGB, RGBA, CMYK, LAB, YCbCr)
   des aktuell angezeigten Bildes (`m_current`) ergänzt. **Layout:** unter
   der Sektion „Tabelle" als 2 Spalten × 2 Reihen (QGridLayout, keine
   sichtbaren Linien, keine Beschriftung); HQ Mode über dieser Tabelle
   wie gehabt; rechte Spalte = Pixelinformation + Bildformat; linke Spalte,
   untere Zeile = Farbmodell.

Zusätzlich (aus Backlog überführt, User-Anweisung 2027-01-02):

4. **MCP: stdio-Smoke-Test** — als automatisierter MCP-Schnittstellentest
   (stdio und HTTP): `initialize` senden, `serverInfo.name == "skyview"`
   in Antwort prüfen; idealerweise in sauberem Container (Ubuntu/Debian +
   Qt-Abhängigkeiten), headless ohne DISPLAY (`skyview --mcp`).
5. **MCP: Rückfragen über den MCP-Server** — gilt für **alle bestehenden
   und neuen** MCP-Tools: GUI-Rückfragen (QMessageBox) bei MCP-Tool-Ausführung
   werden als Rückfrage an den MCP-Client abgebildet (nicht automatisch
   ablehnen/verwerfen, nicht unterdrücken) — Ausnahme: Rootverzeichnis-Wahl
   bleibt GUI-only. Betrifft z. B. Dirty-Rückfragen (`skyview_open_image`,
   Debayer-Neuladen) und Root-Aufforderung im Headless-Betrieb.

## Entscheidungen (User-Entscheide)

- **User-Entscheid 2027-01-02:** Phase 18 „MCP+Bildinfo" neu eingeschoben;
  alle Phasen ab 18 rücken um 1 nach hinten (Sternenerkennung 19, Tilt 20,
  Sättigung 21, Synchronbetrieb 22, Curves 23, GHS 24, Arc-Sinus 25,
  Platesolve 26). Siehe roadmap.md Phase 18.
- **User-Entscheid 2027-01-02:** Strg+M für Metadaten-Anzeige (Information →
  Metadaten); bisherige Strg+M-Funktion (Markieren des Dateinamens unter dem
  Marker, Kernprinzip 10) wechselt auf **Strg+Leertaste**.
- **Histogramm-Bittiefe:** Parameter `bits` — 16 (Default) oder 8.
  16 Bit = 65536 Bins, 8 Bit = 256 Bins (>>8 aggregiert).
- **Kanalinfo:** Histogramm pro Kanal (R/G/B bei Farbe, „L"/„Mono" bei Mono).
- **Kammfilter-Dropdown (User-Entscheid 2027-01-02):** Einstellungen →
  Overlay → Sektion „Histogramm": persistiertes Dropdown **kein (Default) /
  Median 3 / Median 7** (ersetzt die bisherige Checkbox), QSettings-Key z. B.
  `overlay/histogramCombFilter`. `medianFilter()` mit Fenster-Parameter.
- **Tooltip-Pooling-Fix (User-Entscheid 2027-01-02):** `hoverTextAt` muss bei
  `m_bins <= cols` direkt den Bin aus der X-Position lesen (1:1 wie
  `paintEvent`), sonst R=G=B=0 im Tooltip.
- **Metadaten-Dialog:** nicht-modal, Nur-Lese, Sektion „Info" oben,
  Sektion „Header" mit Scrollbalken.
- **Harte MCP-Regeln** (aus Phase 16/17, gelten unverändert): nur relative
  Pfade innerhalb/unterhalb des Arbeitsverzeichnisses, nie überschreiben,
  nie persistierte Einstellungen (QSettings) ändern, nie Root setzen,
  asynchrone Ausführung auf dem GUI-Thread, MCP darf keine GUI-Rückfragen
  auslösen (Phase 18 Punkt 5 präzisiert dies).

## Kontext

- `m_current` (`std::unique_ptr<ImageDocument>`) enthält das aktuelle Bild
  (Kernprinzip 7). Metadaten und Farbmodell werden daraus gelesen.
- MCP-Server-Code liegt in `src/mcp/` (Phase 16/17); Erweiterung um
  `skyview_histogram_get` folgt dem bestehenden Muster (McpTools,
  JSON-RPC 2.0, stdio + HTTP-Loopback).
- Histogramm-Logik existiert bereits in der Histogramm-Komponente
  (Phase 5/6): 256 Bins (Default) oder 65536 Bins (16-Bit-Checkbox).
  Das MCP-Tool kann darauf aufsetzen.
- Farbmodell-Erkennung: aus `QImage::format()` bzw. Loader-Metadaten
  (Quell-Farbmodell der Datei).
- Shortcut-Regel (roadmap.md Querschnitt): Strg+M und Strg+Leertaste sind
  zulässige Tastenkombinationen (Strg + Taste); Strg+Leertaste ist eine
  genehmigte Ausnahme (Leertaste = „Taste").
- Dokumentationspflicht (Kernprinzipien 6/11): manual.md und Shortcut-Tabelle
  bei Umsetzung aktualisieren; `konzepte/MCP-Server.md` und
  `CLASS-DIAGRAM.md` mitpflegen (Kernprinzip 13).
