# Requirements — Phase 6: Analyse-Overlays

Datum: 2026-12-13
Branch: `feature/2026-12-13-phase6-overlays`

## Scope

Umsetzung der **Phase 6** aus `../roadmap.md`: Histogramm-Overlay im
Hauptfenster, Platesolve (Kreis-Overlays mit Katalogbeschriftung) und Tilt
(Rechteck-Overlay). Baut auf Phase 5 auf (`../2026-12-13-phase5-histogram/`):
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

- **Platesolve:** Online über astrometry.net (lokale Sternerkennung +
  Upload); manuelle Koordinateneingabe (RA/Dec + Bildfeld) als Fallback.
- **Tilt:** lokale Peak-Detection (helle Pixel-Cluster), Verkippung aus deren
  Geometrie.
- **Histogramm-Overlay:** feste Position zwischen Werkzeugleiste und unterem
  Rand des Hauptfensters; an/aus schaltbar.
- **Kataloge (Messier, NGC, IC, LDN, SH2):** als eingebettete Katalogdatei im
  Repo (Ressource) — offline, versioniert, testbar.
