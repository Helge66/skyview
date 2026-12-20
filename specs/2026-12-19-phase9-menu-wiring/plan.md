# Plan — Phase 9: Menü-Verdrahtung

Datum: 2026-12-19
Branch: `feature/2026-12-19-phase9-menu-wiring`

Aufgabengruppen in Umsetzungsreihenfolge. Referenzen: `../mission.md`,
`../roadmap.md` (Phase 9 + Querschnitt), `../tech-stack.md` (Architektur,
GUI, Shortcuts, Versionierung), sowie `requirements.md` und
`validation.md` in diesem Verzeichnis. Baut auf Phase 8 auf
(`../2026-12-19-phase8-toolbar/`).

## Voraussetzung

Phase 8 ist abgeschlossen (Release 0.8.0): Werkzeugleiste mit
Toggle-Buttons, Bildwechsel, Werkzeugmenü und Pixelanzeige ist vorhanden.

## AG1 — Shortcut-Hinweise in Menü und Toolbar

- Bestehende Menü-Actions um `QAction::setShortcut` ergänzen (grauer
  Hinweis rechts im Menü, Qt-Standard); Belegung gemäß Shortcut-Tabelle
  in `README.md`.
- Toolbar-Buttons (Phase 8) erhalten Shortcut zusätzlich im Tooltip.
- Datei-Menü: Öffnen **Strg+O**, Speichern **Strg+S**, Speichern unter
  **Strg+Alt+S** (User-Entscheid 2026-12-18).

## AG2 — Sichtbare Menü-Einträge für fensterweite Actions (Phase 6/7)

- **Alle** fensterweiten Shortcut-Actions erhalten sichtbare Menüeinträge
  (User-Entscheid 2026-12-19), **ohne Redundanz** (User-Entscheid 2026-12-19):
  - Menü **„Anzeige“**: Farbkanäle Strg+1–4 (checkable, exklusiv), Einpassen
    Strg+L.
  - An/Aus-Toggles direkt an den Einstellungs-Zeilen: Strg+A an der Zeile
    Einstellungen → Stretch; Strg+H/Strg+C/Strg+P an den Sektions-Zeilen in
    Einstellungen → Overlay (Histogramm/Clipping/Messen); neue Sektion
    **„Sternanalyse“** in Einstellungen → Overlay mit an/aus + Strg+Shift+S.
    Menü „Funktionen“ bleibt ohne Toggle-Einträge (nur Transformation).
- **Shortcut-Hinweis grau** (User-Entscheid 2026-12-19): `QProxyStyle` auf den
  Menü-Widgets zeichnet nur den Shortcut-Text grau; Rest bleibt Plattform-Stil.
  Sektions-Zeilen (QWidgetActions) bekommen zusätzlich ein graues Shortcut-Label
  **inline rechts direkt hinter der Funktions-Checkbox** im Row-Widget, weil Qt
  für Widget-Actions keinen Hinweis malt.
- „Beenden" bleibt **ohne Shortcut** (User-Entscheid 2026-12-19).

## AG3 — Einstellungen → Allgemein → Sektion „Sprache“

- Neues Untermenü **„Allgemein“** als ERSTES Untermenü von Einstellungen
  (Menüreihenfolge: **Allgemein, Stretch, Overlay** — User-Entscheid
  2026-12-19); darin Sektion „Sprache" mit der Sprachwahl de/en.
- **Default = Systemspracheinstellung** (QLocale::system(), Fallback Deutsch,
  User-Entscheid 2026-12-19); eine explizite Wahl wird via QSettings
  persistiert und gewinnt gegenüber dem System.
- Wechsel **sofort nach Auswahl (live)** (User-Entscheid 2026-12-19):
  QTranslator + qtbase_de.qm/qtbase_en.qm gemäß `../tech-stack.md`, alle offenen
  Dialoge schalten direkt um.
- Sektion **Werkzeugleiste** (AG4) landet ebenfalls unter „Allgemein".
- **AG5 (Tastaturkurzbefehle) ist gestrichen** (User-Entscheid 2026-12-19):
  Shortcutkeys sind fest im Programm vorgegeben; kein Menüpunkt zur Belegung.

## AG4 — Einstellungen → Werkzeugleiste

- **Sichtbarkeit einzelner Buttons** (User-Entscheid 2026-12-19): pro
  Toolbar-Button (A/H/Clipping/Sternanalyse/Bildwechsel/Werkzeugmenü) eine
  persistierte Checkbox zum Ein-/Ausblenden (QSettings), Default alle sichtbar.
  **Keine Pixelanzeige-Checkbox** (User-Entscheid 2026-12-19): redundant zu
  Einstellungen → Overlay → Sektion „Messen“ (Checkbox „Pixel“).

## AG5 — Tests und Doku

- Unit-Tests: Menü-Actions tragen korrekte Shortcuts, Sprachwahl
  persistiert, neue Menüeinträge verdrahtet.
- `CLASS-DIAGRAM.md`, `README.md` (Kurzanleitung + Shortcut-Tabelle),
  `CHANGELOG.md`, Release 0.9.0 gemäß `../tech-stack.md` Versionierung.
