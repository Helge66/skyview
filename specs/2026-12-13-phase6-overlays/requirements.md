# Requirements — Phase 6 (Release 0.6.0): Analyse-Overlays

Datum: 2026-12-13
Branch: `feature/2026-12-13-phase6-overlays`

## Scope

Umsetzung der **Phase 6** aus `../roadmap.md`: Shortcut-Migration auf
regelkonforme Tasten (AG1, globale Shortcut-Regel), Histogramm-Leiste im
Hauptfenster sowie Pan, Zoom-Prozentanzeige und Clipping-Overlay.
**Platesolve und Tilt sind in eigene Phasen ausgelagert** (Phase 17 /
Phase 11). Baut auf Phase 5 auf (`../2026-12-13-phase5-histogram/`):
die `HistogramWidget`-Komponente mit Overlay-Modus ist wiederverwendbar.

## Kontext

- Übergeordnete Ziele und Kernprinzipien siehe `../mission.md` (Overlays sind
  reine Anzeige — keine Manipulation, kein Dirty-Flag).
- Querschnitt (`../roadmap.md`): Debounce + Busy-Cursor bei Neuberechnungen;
  Sprachunterstützung de/en für alle neuen Texte; Fehler als
  bestätigungspflichtiger Klartext-Dialog mit Funktionsangabe.
- 16-Bit-Pipeline (`../tech-stack.md`): Bilddaten als `Format_RGBX64`/
  `Format_Grayscale16` in `ImageDocument`.
- Histogramm-Komponente aus Phase 5: 256 Bins (Default, 16-Bit per >>8) oder
  65536 Bins (16-Bit-Histogramm, Checkbox „16Bit“ in dieser Sektion,
  2026-12-18), optionaler **Kammfilter** (D-Medianfilter, Fenster fix
  `kCombFilterWindow = 3`, Checkbox „Kammfilter“ in dieser Sektion,
  Default aus, 2026-12-18 — nur Anzeige),
  **Summen-Pooling auf die Pixelbreite** beim Zeichnen (2026-12-18: bei mehr
  Bins als Pixelspalten werden die Bins pro Spalte summiert, damit die Linie
  nicht zur Fläche degeneriert; Tooltip zeigt die gepoolte Spaltensumme mit
  Helligkeitsbereich — konsistent zur Anzeige, 2026-12-18).
  **Kammfilter-Reihenfolge (2026-12-18):** Pooling zuerst, dann Medianfilter
  auf den gepoolten Pixelspalten — nicht auf die 65536 Roh-Bins (dort ist jeder
  Peak 1 Bin breit, der Medianfilter würde das Histogramm auslöschen), Liniengraph,
  Farb-Checkboxen R/G/B (ausgewählt volle Farbe, abgewählt dunkler), Hover-
  Tooltip, log10-Skala, halbtransparenter Overlay-Modus.

## Entscheidungen (festgelegt 2026-12-13, Product Owner)

- **Shortcut-Migration (2026-12-15, Phase 6 AG1):** Die provisorischen Tasten
  `1`–`4`/`P` aus Phase 3 werden auf Strg+1–4/Strg+L migriert (User-Entscheid
  2026-12-18: Strg+L statt Strg+P, da Strg+P die Pixelanzeige Phase 7 belegt); zusätzlich
  **Strg+A für Autostretch an/aus** (in Phase 6 AG1, nicht erst Phase 8) —
  globale Shortcut-Regel, `../roadmap.md` Querschnitt; Belegung gemäß
  Shortcut-Tabelle in `README.md` (Abschnitt Kurzanleitung).
- **Histogramm-Leiste (2026-12-15, 2026-12-16 präzisiert):** eigene Leiste
  zwischen Bildanzeige und Werkzeugleiste — **kein Overlay im Bild**
  (User-Entscheid 2026-12-16); an/aus schaltbar; **Hintergrundfarbe =
  Hintergrundfarbe des sichtbaren Viewports (Letterbox-/Pillarbox-Balken), nicht
  die des Hauptfensters** (User-Entscheid 2026-12-16, präzisiert). **Keine
  Kanalauswahl** — je nach angezeigtem Bild (RGB oder Mono) wird das jeweilige
  Histogramm gezeigt, auch bei Umschaltung der Anzeige per Strg+1–4. **Keine
  Umschaltung im Widget** — stattdessen Menü **Einstellungen → Overlay →
  Sektion „Histogramm"** mit **Histogramm an/aus** (Default **aus**),
  **linear / log10** (Default **linear**), **16Bit** (Default **aus** =
  256 Bins), **Kammfilter** (Default **aus**, 2026-12-18) und **Höhe 40–480 px**
  (Default **120 px**), persistiert (QSettings).
- Platesolve (Phase 17) und Tilt (Phase 11) sind ausgelagert: Platesolve online
  via astrometry.net + manueller RA/Dec-Fallback, Kataloge als eingebettete
  Datei im Repo; Tilt per lokaler Peak-Detection.
- **Pan (2026-12-13, geändert 2026-12-16):** Bildausschnitt per **linker
  Maustaste allein** an den Mauszeiger heften und verschieben; Loslassen →
  aktuell sichtbarer Ausschnitt bleibt. **Strg + linke Maustaste** =
  Zoom-Auswahl (Phase 3, geändert 2026-12-16).
- **Zoom-Prozentanzeige (2026-12-13, ergänzt 2026-12-16):** Nach Zoom
  (Debounce) wird die Zoomstufe in **% zentral im Anzeigefenster für 1 s** als
  Overlay-Label angezeigt. **Der Prozentwert bezieht sich auf die
  Pixeldarstellung auf dem Monitor: 100 % = 1 Bildpixel auf 1 Monitorpixel**
  (m_scale = 1,0).
- **Clipping-Overlay (2026-12-13):** an/aus schaltbar; Menü
  **Einstellungen → Overlay → Sektion „Clipping"** mit persistierten
  Parametern (QSettings).
  Schwellen absolut bezogen auf 16-Bit-Max (65535); Defaults Schwarzpunkt
  < 0,05 %, Weißpunkt > 99 %. **Auswertung am angezeigten (ggf. gestreckten)
  Bild** (User-Entscheid 2026-12-18, revidiert die Original-Auswertung vom
  2026-12-17): Markierung blau = Schwarzpunkt, rot = Weißpunkt.
