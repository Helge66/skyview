# Plan — Phase 6 (Release 0.6.0): Analyse-Overlays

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

## AG1 — Shortcut-Migration auf regelkonforme Tasten (globale Shortcut-Regel)

- User-Entscheid 2026-12-15: erste AG dieser Phase. Die provisorischen
  Phase-3-Tasten `1`–`4` (Kanalwahl RGB/R/G/B) und `P` (Letterbox/Pillarbox)
  in `MainWindow::setupViewShortcuts()` auf regelkonforme Combos migrieren:
  **Strg+1 … Strg+4** und **Strg+P**; zusätzlich **Strg+A** für
  **Autostretch an/aus** (User-Entscheid 2026-12-15: in Phase 6 AG1, nicht
  erst Phase 8) — globale Shortcut-Regel, roadmap.md Querschnitt: nur
  Strg/Alt/Shift + Buchstabe/Zahl oder F1–F12 zulässig.
- Belegung gemäß Shortcut-Tabelle in `README.md` (Abschnitt Kurzanleitung),
  mit User-Zustimmung vom 2026-12-15.
- README-Kurzanleitung auf die neuen Tasten aktualisieren (Querschnitt:
  Shortcuts immer aktuell halten).
- Unit-Test: Shortcuts lösen die jeweilige Funktion aus und sind
  regelkonform (Modifier + Taste).
- Menü-Hinweise: Sobald die Menüs in Phase 8 verdrahtet sind, erscheinen die
  migrierten Shortcuts automatisch als graue Hinweise rechts im Menü
  (Qt-Standard via `QAction::setShortcut`); bis dahin dokumentiert die
  README-Kurzanleitung die Tasten.

## AG2 — Histogramm-Overlay im Hauptfenster

- `HistogramWidget` als halbtransparentes Overlay mit geringer Höhe zwischen
  Werkzeugleiste und unterem Rand des Hauptfensters einbinden (Overlay-Modus
  aus Phase 5); Histogramm des aktuell angezeigten Bildes (gesamtes Bild,
  unabhängig vom Zoom). **Keine Kanalauswahl im Overlay** (User-Entscheid
  2026-12-15): Je nach angezeigtem Bild (RGB oder Mono) wird das jeweilige
  Histogramm gezeigt — auch bei Umschaltung der Anzeige per Strg+1–4.
  **Keine linear/log10-Umschaltung im Overlay-Widget** — die Einstellung
  (Default **linear**) erfolgt nur via Menü Einstellungen → Overlay →
  Sektion „Histogramm".
  **Overlay-Hintergrund transparent:** Die Bilddaten des aktuellen Bildes
  bleiben durch das Histogramm durchgehend sichtbar (halbtransparente
  Abdunklung, kein deckender Hintergrund).
- An/aus-Schalter (Menü Information → Histogramm — Toggle für das
  Overlay-Histogramm, kein Funktionsfenster, User-Entscheid 2026-12-16 —
  bzw. Werkzeugleiste).
- Menü **Einstellungen → Overlay → Sektion „Histogramm"**: Parameter
  **Histogramm an/aus** (Default **aus**) und **linear / log10** (Default
  **linear**), persistiert (QSettings). Kein Toggle im Overlay-Widget selbst
  (Entscheid 2026-12-15 bleibt: keine Umschaltung direkt im Overlay).
- Aktualisierung bei Bildwechsel, Stretch-Vorschau und Kanalwechsel (Debounce
  + Busy-Cursor gemäß Querschnitt).

## AG3 — Pan (Verschieben des Bildausschnitts)

- Linke Maustaste + **Strg**: Bild heftet am Mauszeiger, Ausschnitt folgt der
  Maus; Strg loslassen → aktuell sichtbarer Ausschnitt bleibt. Ohne Strg:
  linke Maustaste bleibt Zoom-Auswahl (Phase 3). Nur bei gezoomtem Bild
  (Ausschnitt sichtbar); Scrollbalken-Achsen beachten.

## AG4 — Zoom-Prozentanzeige

- Nach Zoom (Mausrad/Auswahl, nach Debounce) Zoomstufe in **% zentral im
  Anzeigefenster für 1 Sekunde** als Overlay-Label (plattformübliche
  Textfarbe, z. B. „125 %“).

## AG5 — Clipping-Overlay

- An/aus schaltbares Overlay, markiert Pixel am unteren/oberen Helligkeitsrand
  (Schwarzpunkt-Clipping < 0,05 %, Weißpunkt-Clipping > 99 % von 65535 als
  Default). Menü **Einstellungen → Overlay → Sektion „Clipping"** mit
  persistierten Parametern (QSettings). Reine Anzeige — kein Dirty-Flag.

## AG6 — Tests und Doku

- Unit-Tests (Overlay-Rendering, Pan-Logik, Zoom-Label-Timer, Clipping-
  Schwellen + Persistenz).
- `CLASS-DIAGRAM.md` (neue Klassen), `README.md`, `CHANGELOG.md`.
- Version auf 0.6.0 (CMakeLists.txt).

Platesolve und Tilt sind in eigene Phasen ausgelagert (Phase 14 / Phase 13,
siehe `../roadmap.md`).
