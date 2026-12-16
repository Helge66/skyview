# Requirements — Phase 6 (Release 0.6.0): Analyse-Overlays

Datum: 2026-12-13
Branch: `feature/2026-12-13-phase6-overlays`

## Scope

Umsetzung der **Phase 6** aus `../roadmap.md`: Shortcut-Migration auf
regelkonforme Tasten (AG1, globale Shortcut-Regel), Histogramm-Overlay im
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
- **Histogramm-Overlay (2026-12-15 präzisiert):** feste Position zwischen
  Werkzeugleiste und unterem Rand des Hauptfensters; an/aus schaltbar.
  **Keine Kanalauswahl im Overlay** — je nach angezeigtem Bild (RGB oder
  Mono) wird das jeweilige Histogramm gezeigt, auch bei Umschaltung der
  Anzeige per Strg+1–4. **Keine Umschaltung im Overlay-Widget** — stattdessen
  Menü **Einstellungen → Overlay → Sektion „Histogramm"** mit **Histogramm
  an/aus** (Default **aus**) und **linear / log10** (Default **linear**),
  persistiert (QSettings).
- Platesolve (Phase 14) und Tilt (Phase 13) sind ausgelagert: Platesolve online
  via astrometry.net + manueller RA/Dec-Fallback, Kataloge als eingebettete
  Datei im Repo; Tilt per lokaler Peak-Detection.
- **Pan (2026-12-13):** Bildausschnitt per **linker Maustaste + Strg** an den
  Mauszeiger heften und verschieben; Strg loslassen → aktuell sichtbarer
  Ausschnitt bleibt. Ohne Strg: linke Maustaste = Zoom-Auswahl (Phase 3).
- **Zoom-Prozentanzeige (2026-12-13):** Nach Zoom (Debounce) wird die
  Zoomstufe in **% zentral im Anzeigefenster für 1 s** als Overlay-Label
  angezeigt.
- **Clipping-Overlay (2026-12-13):** an/aus schaltbar; Menü
  **Einstellungen → Overlay → Sektion „Clipping"** mit persistierten
  Parametern (QSettings).
  Schwellen absolut bezogen auf 16-Bit-Max (65535); Defaults Schwarzpunkt
  < 0,05 %, Weißpunkt > 99 %.
