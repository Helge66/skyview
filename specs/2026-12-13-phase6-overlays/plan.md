# Plan — Phase 6: Analyse-Overlays

Datum: 2026-12-13
Branch: `feature/2026-12-13-phase6-overlays`

Aufgabengruppen in Umsetzungsreihenfolge. Referenzen: `../mission.md`,
`../roadmap.md` (Phase 6 + Querschnitt), `../tech-stack.md` (inkl. §
Architektur), sowie `requirements.md` und `validation.md` in diesem
Verzeichnis. Baut auf Phase 5 auf (`../2026-12-13-phase5-histogram/`).

## Voraussetzung

Phase 5 ist abgeschlossen (Release 0.5.0, Branch
`feature/2026-12-13-phase5-histogram`): `HistogramWidget` (Liniengraph,
Farb-Checkboxen, Hover-Tooltip, halbtransparenter Overlay-Modus) ist als
wiederverwendbare Komponente vorhanden und im MTF-Funktionsfenster eingebunden.

## AG1 — Histogramm-Overlay im Hauptfenster

- `HistogramWidget` als halbtransparentes Overlay mit geringer Höhe zwischen
  Werkzeugleiste und unterem Rand des Hauptfensters einbinden (Overlay-Modus
  aus Phase 5); Histogramm des aktuell angezeigten Bildes (gesamtes Bild,
  unabhängig vom Zoom); Kanalwahl über die Farb-Checkboxen (RGB oder einzeln
  R/G/B; bei Monobildern keine Kanalwahl); linear/log10 umschaltbar.
- An/aus-Schalter (Menü Information → Histogramm bzw. Werkzeugleiste).
- Aktualisierung bei Bildwechsel, Stretch-Vorschau und Kanalwechsel (Debounce
  + Busy-Cursor gemäß Querschnitt).

## AG2 — Platesolve

- Himmelskoordinaten des Bildes ermitteln, Objekte über die Kataloge
  (Messier, NGC, IC, LDN, SH2) identifizieren und per Kreis-Overlay markieren
  und beschriften (Overlay auf dem Anzeigebereich).

## AG3 — Tilt

- Verkippung aus der Geometrie der Sterne berechnen und als Rechteck-Overlay
  anzeigen.

## AG4 — Tests und Doku

- Unit-Tests (Overlay-Rendering, Katalog-Matching, Tilt-Geometrie).
- `CLASS-DIAGRAM.md` (neue Klassen), `README.md`, `CHANGELOG.md`.
- Version auf 0.6.0 (CMakeLists.txt).
