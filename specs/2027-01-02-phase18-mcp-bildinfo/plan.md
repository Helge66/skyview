# Phase 18 — MCP + Bildinfo: Plan (Aufgabengruppen)

**Branch:** `feature/2027-01-02-phase18-mcp-bildinfo`
Jede AG ist einzeln committbar und testbar (Querschnitt roadmap.md: Unit-Tests
via Qt Test/CTest auf allen drei Plattformen, CI grün = Build ok).
Referenzen: `specs/roadmap.md` Phase 18, `specs/mission.md` Kernprinzipien 5–8,
10–13, `specs/tech-stack.md`, `konzepte/MCP-Server.md`, Phase-16/17-Specs.

## AG1 — Histogramm: Tooltip-Pooling-Fix + Kammfilter wählbar (kein / Median 3 / Median 7)

**Teil A — Tooltip-Fix (`hoverTextAt`):** Beim Hovern über das Histogramm
werden bei 256 Bins und breiten Widgets oft R=G=B=0 angezeigt, weil
`hoverTextAt` immer über Pixelspalten poolt (`colBinRange`), `paintEvent`
bei `m_bins <= cols` aber 1:1 zeichnet — dann ist `hi < lo` und die Summe 0.
Fix: in `hoverTextAt` unterscheiden: `m_bins > cols` → wie bisher
`colBinRange` + Spaltensumme; `m_bins <= cols` → direkt
`bin = int((pos.x-left)/width * m_bins)`, Summe = `d[bin]`, Bereich bin–bin
(konsistent zu `paintEvent`).

**Teil B — Kammfilter-Auswahl:** Die bisherige Checkbox „Kammfilter" unter
**Einstellungen → Overlay → Sektion „Histogramm"** wird durch ein **Dropdown**
ersetzt (persistiert via QSettings, z. B. `overlay/histogramCombFilter`):
**kein** (Default) / **Median 3** / **Median 7**.
- `Histogram::medianFilter()` um Fenstergröße als Parameter erweitern
  (bisher fix `kCombFilterWindow = 3`); `std::array<quint32, N>` → Laufzeit-Vektor.
- `HistogramWidget::setCombFilter(bool)` → Fenstergröße mitgeben
  (z. B. `setCombFilter(int window)` mit 0 = aus, 3 / 7 = Median).
- `MainWindow` + `StretchDialog`: Dropdown-Wert auslesen, persistieren,
  an Widgets übergeben.
- Nur Anzeige — Rohdaten (Tooltip-Roh-Bins, MCP-Tool) bleiben ungefiltert
  (Kernprinzip 8).
- **Prüfung:** Unit-Test — Tooltip bei 256 Bins/breitem Widget zeigt korrekte
  Bin-Werte (nicht 0); Median 7 glättet Kamm mit Periode ≤ 6 stärker als
  Median 3; Dropdown persistiert; Rohdaten unverändert.

## AG2 — MCP-Tool `skyview_histogram_get`
- Neues Tool in `src/mcp/` registrieren; Parameter `bits` (16 Default / 8)
  und `document` („current" Default / „process" — liest `m_current` bzw.
  `m_Process`).
- 16 Bit: 65536 Bins aus dem gewählten Dokument (16-Bit-Pipeline /65535 bzw.
  FPx4 [0,1] auf 0–65535 skaliert); 8 Bit: 256 Bins (>>8 aggregiert).
- Antwort: pro Kanal (R/G/B bzw. Mono) Name, Farbe, Bins-Array.
- Nur Lesezugriff; QSettings unverändert; asynchron auf GUI-Thread.
- **Prüfung:** Unit-Test — Histogramm gegen manuell berechnetes Histogramm
  eines Testbildes (z. B. `testdata/linear-rgb-32f.fit`); 16/8 Bit-Umschaltung;
  document=current/process; QSettings-Snapshot unverändert.

## AG3 — Metadaten-Dialog (Information → Metadaten, Strg+M)
- Neuer Menüpunkt unter Information; Shortcut Strg+M (QAction::setShortcut).
- Nicht-modaler Dialog (QDialog, nicht exec()); Nur-Lese.
- Sektion „Info" (oben): Zeitstempel (QFileInfo::lastModified), Dateigröße
  (QFileInfo::size, human-readable), Dateiname, relativer Pfad.
- Sektion „Header": alle Header-Daten aus `m_current->metadata()`
  (QMap<QString,QString>, beim Einlesen von allen 8 Formaten befüllt:
  FIT, XISF, HEIF, TIFF, JPG, PNG, BMP, ARW); vertikaler Scrollbalken
  bei vielen Einträgen (QScrollArea).
- **Prüfung:** Unit-Test — Dialog zeigt korrekte Daten für Testbild (FITS
  mit Keywords, TIFF mit Tags); bei 1000+ Header-Einträgen Scrollbalken
  sichtbar; Shortcut Strg+M öffnet Dialog.

## AG4 — Werkzeugleiste: Farbmodell in Anzeige-Kurzinfo
- Farbmodell aus `m_current` ermitteln (MONO, RGB, RGBA, CMYK, LAB, YCbCr)
  und in der Kurzinfo anzeigen.
- **Layout:** unter der Sektion „Tabelle" als 2 Spalten × 2 Reihen
  (QGridLayout, keine sichtbaren Linien, keine Beschriftung); HQ Mode
  über dieser Tabelle wie gehabt; rechte Spalte = Pixelinformation +
  Bildformat; linke Spalte, untere Zeile = Farbmodell.
- Aktualisierung bei Bildwechsel (`setDocument`/`replaceDocument`).
- **Prüfung:** Unit-Test — Farbmodell für RGB-, Mono- und RGBA-Testbilder
  korrekt; wechselt bei Bildwechsel; Grid-Layout ohne sichtbare Linien.

## AG5 — Shortcut-Migration Strg+M → Strg+Leertaste (Markieren)
- Bestehenden Strg+M-Shortcut (Markieren des Dateinamens unter dem Marker
  im Bilddateifenster, Kernprinzip 10) auf **Strg+Leertaste** umstellen.
- manual.md Shortcut-Tabelle und roadmap.md Phase 12 entsprechend
  aktualisieren (bereits in Constitution vorbereitet).
- **Prüfung:** Unit-Test — Strg+Leertaste toggelt Markierung; Strg+M öffnet
  Metadaten-Dialog (nach AG3); keine Doppelbelegung.

## AG6 — MCP: stdio/HTTP-Smoke-Test (Schnittstellentest)
- Automatisierter MCP-Schnittstellentest für beide Transporte (stdio und
  HTTP-Loopback): `initialize` senden, `serverInfo.name == "skyview"`
  in Antwort prüfen; idealerweise in sauberem Container (Ubuntu/Debian +
  Qt-Abhängigkeiten), headless ohne DISPLAY (`skyview --mcp`).
- **Prüfung:** Test läuft in CI und lokal; Antwort enthält korrekten Namen;
  beide Transporte (stdio + HTTP) getestet.

## AG7 — MCP: Rückfragen als MCP-Client-Rückfrage abbilden
- Für **alle bestehenden und neuen** MCP-Tools: GUI-Rückfragen
  (QMessageBox) bei MCP-Tool-Ausführung werden als Rückfrage an den
  MCP-Client zurückgegeben (z. B. isError mit entsprechendem Hinweis oder
  strukturierte Antwort mit „requiresConfirmation"), nicht automatisch
  abgelehnt/verworfen und nicht unterdrückt.
- Ausnahme: Rootverzeichnis-Wahl bleibt GUI-only.
- Betrifft: Dirty-Rückfragen (`skyview_open_image`, Debayer-Neuladen),
  Root-Aufforderung im Headless-Betrieb.
- **Prüfung:** Unit-Test — MCP-Tool mit Dirty-Flag liefert Rückfrage-Antwort
  an MCP-Client (kein blockierender GUI-Dialog); im Headless-Modus
  (`--mcp`) kein GUI-Dialog.

## AG8 — Dokumentation aktualisieren
- `manual.md`: Metadaten-Dialog, Farbmodell in Werkzeugleiste, Shortcut-Tabelle
  (Strg+M Metadaten, Strg+Leertaste Markieren), Kammfilter-Dropdown
  (kein/Median 3/Median 7) — siehe Kernprinzip 6/11.
- `konzepte/MCP-Server.md`: neues Tool `skyview_histogram_get` dokumentieren.
- `CLASS-DIAGRAM.md`: neue Klassen/Methoden (MCP-Tool, Metadaten-Dialog)
  ergänzen.
- **Prüfung:** Doku review — alle Phasen-18-Features dokumentiert.
