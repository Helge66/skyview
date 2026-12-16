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

## AG2 — Pan (Verschieben des Bildausschnitts)

- Linke Maustaste + **Strg**: Bild heftet am Mauszeiger, Ausschnitt folgt der
  Maus; Strg loslassen → aktuell sichtbarer Ausschnitt bleibt. Ohne Strg:
  linke Maustaste bleibt Zoom-Auswahl (Phase 3). Nur bei gezoomtem Bild
  (Ausschnitt sichtbar); Scrollbalken-Achsen beachten.

## AG3 — Zoom-Prozentanzeige

- Nach Zoom (Mausrad/Auswahl, nach Debounce) Zoomstufe in **% zentral im
  Anzeigefenster für 1 Sekunde** als Overlay-Label (plattformübliche
  Textfarbe, z. B. „125 %“).

## AG4 — Clipping-Overlay

- An/aus schaltbares Overlay, markiert Pixel am unteren/oberen Helligkeitsrand
  (Schwarzpunkt-Clipping < 0,05 %, Weißpunkt-Clipping > 99 % von 65535 als
  Default). Menü **Einstellungen → Clipping** mit persistierten Parametern
  (QSettings). Reine Anzeige — kein Dirty-Flag.

## AG5 — Tests und Doku

- Unit-Tests (Overlay-Rendering, Pan-Logik, Zoom-Label-Timer, Clipping-
  Schwellen + Persistenz).
- `CLASS-DIAGRAM.md` (neue Klassen), `README.md`, `CHANGELOG.md`.
- Version auf 0.6.0 (CMakeLists.txt).

Platesolve und Tilt sind in eigene Phasen ausgelagert (Phase 14 / Phase 13,
siehe `../roadmap.md`).
