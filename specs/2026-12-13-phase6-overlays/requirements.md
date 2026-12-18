# Requirements — Phase 6 (Release 0.6.0): Analyse-Overlays

Datum: 2026-12-13
Branch: `feature/2026-12-13-phase6-overlays`

## Scope

Umsetzung der **Phase 6** aus `../roadmap.md`: Shortcut-Migration auf
regelkonforme Tasten (AG1, globale Shortcut-Regel), Histogramm-Leiste im
Hauptfenster sowie Pan, Zoom-Prozentanzeige und Clipping-Overlay.
**Platesolve und Tilt sind in eigene Phasen ausgelagert** (Phase 14 /
Phase 13). Baut auf Phase 5 auf (`../2026-12-13-phase5-histogram/`):
die `HistogramWidget`-Komponente mit Overlay-Modus ist wiederverwendbar.

## Kontext

- Übergeordnete Ziele und Kernprinzipien siehe `../mission.md` (Overlays sind
  reine Anzeige — keine Manipulation, kein Dirty-Flag).
- Querschnitt (`../roadmap.md`): Debounce + Busy-Cursor bei Neuberechnungen;
  Sprachunterstützung de/en für alle neuen Texte; Fehler als
  bestätigungspflichtiger Klartext-Dialog mit Funktionsangabe.
- 16-Bit-Pipeline (`../tech-stack.md`): Bilddaten als `Format_RGBX64`/
  `Format_Grayscale16` in `ImageDocument`.
- Histogramm-Komponente aus Phase 5: 256 Bins (16-Bit per >>8), Liniengraph,
  Farb-Checkboxen R/G/B (ausgewählt volle Farbe, abgewählt dunkler), Hover-
  Tooltip, log10-Skala, halbtransparenter Overlay-Modus.

## Entscheidungen (festgelegt 2026-12-13, Product Owner)

- **Shortcut-Migration (2026-12-15, Phase 6 AG1):** Die provisorischen Tasten
  `1`–`4`/`P` aus Phase 3 werden auf Strg+1–4/Strg+P migriert; zusätzlich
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
  **linear / log10** (Default **linear**) und **Höhe 40–480 px** (Default
  **120 px**), persistiert (QSettings).
- Platesolve (Phase 14) und Tilt (Phase 13) sind ausgelagert: Platesolve online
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
