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
  **Strg+1 … Strg+4** und **Strg+L** (User-Entscheid 2026-12-18: Strg+L statt
  Strg+P, da Strg+P an die Pixelanzeige Phase 7 geht); zusätzlich **Strg+A** für
  **Autostretch an/aus** (User-Entscheid 2026-12-15: in Phase 6 AG1, nicht
  erst Phase 8) und **Strg+H** für **Histogramm an/aus** (User-Entscheid
  2026-12-18: F2 → Strg+H) — globale Shortcut-Regel, roadmap.md Querschnitt:
  nur Strg/Alt/Shift + Buchstabe/Zahl oder F1–F12 zulässig.
- Belegung gemäß Shortcut-Tabelle in `README.md` (Abschnitt Kurzanleitung),
  mit User-Zustimmung vom 2026-12-15.
- README-Kurzanleitung auf die neuen Tasten aktualisieren (Querschnitt:
  Shortcuts immer aktuell halten).
- Unit-Test: Shortcuts lösen die jeweilige Funktion aus und sind
  regelkonform (Modifier + Taste).
- Menü-Hinweise: Sobald die Menüs in Phase 9 verdrahtet sind, erscheinen die
  migrierten Shortcuts automatisch als graue Hinweise rechts im Menü
  (Qt-Standard via `QAction::setShortcut`); bis dahin dokumentiert die
  README-Kurzanleitung die Tasten.

## AG2 — Histogramm-Leiste im Hauptfenster

- `HistogramWidget` als eigene Leiste **zwischen Bildanzeige und
  Werkzeugleiste** einbinden — **kein Overlay im Bild** (User-Entscheid
  2026-12-16); Histogramm des aktuell angezeigten Bildes (gesamtes Bild,
  unabhängig vom Zoom). **Hintergrundfarbe = Hintergrundfarbe des sichtbaren
  Viewports (Letterbox-/Pillarbox-Balken), nicht die des Hauptfensters**
  (User-Entscheid 2026-12-16, präzisiert: Balken-Farbe). **Flach, nahtlos:**
  Viewport ohne 3D-Rahmen (`QFrame::NoFrame`) — die Leiste geht mit gleicher
  Hintergrundfarbe ohne Übergang in die Letterbox-/Pillarbox-Balken über.
  **Keine Kanalauswahl** (User-Entscheid 2026-12-15): Je nach angezeigtem
  Bild (RGB oder Mono) wird das jeweilige Histogramm gezeigt — auch bei
  Umschaltung der Anzeige per Strg+1–4. **Keine linear/log10-Umschaltung im
  Widget** — die Einstellung (Default **linear**) erfolgt nur via Menü
  Einstellungen → Overlay → Sektion „Histogramm".
- Menü **Einstellungen → Overlay → Sektion „Histogramm"**: Parameter
  **Histogramm an/aus** (Default **aus**), **linear / log10** (Default
  **linear**) und **Höhe 40–480 px** (Default **120 px**), persistiert
  (QSettings). Einträge **untereinander** (vertikales Layout); die linear/log10-
  Checkbox heißt **„Log10“** (Korrektur 2026-12-17, zuvor „Skalierung“). Kein Toggle im
  Widget selbst (Entscheid 2026-12-15 bleibt: keine Umschaltung direkt im Widget).
- Aktualisierung bei Bildwechsel, Stretch-Vorschau und Kanalwechsel (Debounce
  + Busy-Cursor gemäß Querschnitt).

## AG3 — Pan (Verschieben des Bildausschnitts)

- **Linke Maustaste allein**: Bild heftet am Mauszeiger, Ausschnitt folgt der
  Maus; Loslassen → aktuell sichtbarer Ausschnitt bleibt. **Strg + linke
  Maustaste** = Zoom-Auswahl (Phase 3, Änderung 2026-12-16). Nur bei
  gezoomtem Bild (Ausschnitt sichtbar); Scrollbalken-Achsen beachten.

## AG4 — Zoom-Prozentanzeige

- Nach Zoom (Mausrad/Auswahl, nach Debounce) Zoomstufe in **% zentral im
  Anzeigefenster für 1 Sekunde** als Overlay-Label (plattformübliche
  Textfarbe, z. B. „125 %“). **Prozent bezogen auf die Monitor-PixelDarstellung: 100 % = 1 Bildpixel auf 1 Monitorpixel**
  (m_scale = 1,0; „125 %“ = m_scale 1,25). Ergänzung 2026-12-16.

## AG5 — Clipping-Overlay

- An/aus schaltbares Overlay, markiert Pixel am unteren/oberen Helligkeitsrand
  (Schwarzpunkt-Clipping < 0,05 %, Weißpunkt-Clipping > 99 % von 65535 als
  Default). Menü **Einstellungen → Overlay → Sektion „Clipping"** mit
  persistierten Parametern (QSettings). Reine Anzeige — kein Dirty-Flag.
  **Revidierung 2026-12-18 (User-Entscheid):** Auswertung am **angezeigten**
  (ggf. gestreckten) Bild — das Clipping soll das manuelle MTF-Stretching
  unterstützen, und die Anzeige beim Autostretch ist ebenfalls sinnvoll.
  (Die zwischenzeitliche Auswertung am Original `m_pristine` vom 2026-12-17
  wurde damit abgelöst; `setPristineImage` bleibt als optionale Schnittstelle
  ohne Clipping-Nutzung stehen.)

## AG6 — Tests und Doku

- Unit-Tests (Overlay-Rendering, Pan-Logik, Zoom-Label-Timer, Clipping-
  Schwellen + Persistenz).
- `CLASS-DIAGRAM.md` (neue Klassen), `README.md`, `CHANGELOG.md`.
- Version auf 0.6.0 (CMakeLists.txt).

Platesolve und Tilt sind in eigene Phasen ausgelagert (Phase 17 / Phase 11,
siehe `../roadmap.md`).
