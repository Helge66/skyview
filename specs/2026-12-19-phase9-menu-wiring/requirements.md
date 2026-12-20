# Requirements — Phase 9: Menü-Verdrahtung

Datum: 2026-12-19
Branch: `feature/2026-12-19-phase9-menu-wiring`

## Scope

Umsetzung der **Phase 9** aus `../roadmap.md`: Menü-Verdrahtung —
Shortcuts als graue Hinweise in den Menüpunkten, Datei-Menü mit
Shortcuts, Einstellungen-Menü um Sprachwahl / Werkzeugleiste ergänzen.
(AG5 „Tastaturkurzbefehle“ ist gestrichen — User-Entscheid 2026-12-19:
Shortcutkeys sind fest im Programm vorgegeben.)

Referenzen: `../mission.md` (Kernprinzipien), `../roadmap.md` (Phase 9 +
Querschnitt), `../tech-stack.md` (Architektur, GUI, Shortcuts,
Versionierung).

## Kontext

- Phasen 1–8 sind abgeschlossen (Releases 0.1.0–0.8.0). Die Menüleiste
  besteht aus dem Grundgerüst (Phase 1) mit bereits verdrahteten Einträgen
  (Datei, Funktionen → Transformation, Einstellungen → Stretch/Overlay,
  Hilfe → Über skyview).
- Shortcut-Actions existieren fensterweit seit Phase 6/7
  (`MainWindow::setupShortcuts`, `addAction` ohne Menü-Eintrag), sind aber
  in keinem Menü sichtbar.
- de/en-Sprachdateien (`translations/*.ts`) sind vorhanden
  (`../tech-stack.md` „Grafische Oberfläche"), die Sprachwahl im Menü fehlt.
- Querschnitt (`../roadmap.md`): globale Shortcut-Regel (neue Shortcutkeys
  nur mit User-Zustimmung, Belegung in Shortcut-Tabelle `README.md`),
  Rückfrage-Regel, QSettings-Persistenz aller Einstellungen.
- Release-Regel (`../tech-stack.md` Versionierung, User-Entscheid
  2026-12-16): die Phasen 10–17 bündeln erst mit Phase 9 in einem
  gemeinsamen Release; Phase 9 selbst ist Release **0.9.0**.

## Anforderungen (aus roadmap.md Phase 9)

1. **Menü-Hinweise für Shortcuts:** Jeder Menüpunkt mit Shortcut zeigt die
   Tastenkombination als grauen Hinweis rechts im Menü (Qt-Standard,
   `QAction::setShortcut`); Toolbar-Buttons zeigen den Shortcut zusätzlich
   im Tooltip. Belegung aus der Shortcut-Tabelle in `README.md`
   (Abschnitt Kurzanleitung).
2. **Datei-Menü mit Shortcuts (User-Entscheid 2026-12-18):** Öffnen
   **Strg+O**, Speichern **Strg+S**, Speichern unter **Strg+Alt+S**.
3. **Einstellungen-Menü ergänzen:**
   - **Sprachwahl** — nach Neuauswahl und Bestätigung werden alle Dialoge
     in der neuen Sprache ausgegeben (de/en-Sprachdateien vorhanden).
   - **Werkzeugleiste** — Einstellungen zur Werkzeugleiste (Phase 8).
   - ~~**Tastaturkurzbefehle**~~ — gestrichen (User-Entscheid 2026-12-19):
     Shortcutkeys fest im Programm vorgegeben, Doku in Shortcut-Tabelle `README.md`.

## Entscheidungen (User-Entscheid 2026-12-19)

- Menü-Hinweis und Tooltip sind Qt-Standardverhalten (`QAction::setShortcut`
  bzw. `QToolButton::setToolTip`) — kein eigenes Painting.
- Alle Einstellungen der neuen Menüeinträge werden via QSettings
  persistiert (Querschnitt „Einstellungen (global)").
- **Sprachwahl (User-Entscheid 2026-12-19):** Menü **Einstellungen → Allgemein →
  Sektion „Sprache"**; Menüreihenfolge Einstellungen = **Allgemein, Stretch,
  Overlay**. Default = **Systemspracheinstellung** (Fallback Deutsch); explizite
  Wahl persistiert via QSettings und gewinnt gegenüber dem System. Wechsel
  **sofort nach Auswahl (live)** — QTranslator wird direkt umgeschaltet, alle
  offenen Dialoge zeigen sofort die neue Sprache.
- Sektion „Werkzeugleiste" (AG4) liegt ebenfalls unter „Allgemein"
  (User-Entscheid 2026-12-19). AG5 (Tastaturkurzbefehle) ist gestrichen.
- **Einstellungen → Werkzeugleiste:** **Sichtbarkeit einzelner Buttons** —
  pro Toolbar-Button (A/H/Clipping/Sterne/Bildwechsel/Werkzeugmenü/
  Pixelanzeige) einzeln ein-/ausblenden, persistiert via QSettings.
- **Menü-Einträge für Phase-6/7-Shortcuts:** **alle** fensterweiten Actions
  (Strg+1–4, Strg+L, Strg+A, Strg+H, Strg+C, Strg+Shift+S, Strg+P) erhalten
  sichtbare Menü-Einträge in passenden Menüs.
- **Beenden:** **kein Shortcut** — keine neuen Shortcutkeys in Phase 9
  (globale Shortcut-Regel).
- **Shortcut-Hinweis grau (User-Entscheid 2026-12-19):** Abweichung vom
  Qt-Standard-Painting (zeichnet den Shortcut in Textfarbe/schwarz): nur der
  Shortcut-Text wird grau gezeichnet, über einen `QProxyStyle`, der nur auf die
  Menü-Widgets gesetzt wird (App-Stil bleibt plattform-nativ, kein
  `QApplication::setStyle`). **Sektions-Zeilen (QWidgetActions)** rendern bei Qt
  generell keinen Shortcut-Hinweis — dort wird der graue Hinweis als eigenes
  `QLabel` (graue Textfarbe, rechts in der Zeile) in das Row-Widget gesetzt
  (`shortcutHintLabel`/`addShortcutHint[Rrow]` in `MainWindow.cpp`).
- **Keine Redundanz unter „Funktionen" (User-Entscheid 2026-12-19):** die
  An/Aus-Toggles hängen nicht als eigene Einträge im Menü „Funktionen“, sondern
  direkt an den Einstellungs-Zeilen — Strg+A an der Zeile in
  Einstellungen → Stretch; Strg+H/Strg+C/Strg+P an den Sektions-Zeilen in
  Einstellungen → Overlay (Histogramm/Clipping/Messen); Menü „Funktionen“
  enthält nur Transformation. Menü „Anzeige“ (Farbkanäle Strg+1–4, Einpassen
  Strg+L) bleibt unverändert.
- **Sterne-Detection (User-Entscheid 2026-12-19):** neue Sektion „Sternanalyse“ in
  Einstellungen → Overlay mit an/aus-Zeile + Shortcut Strg+Shift+S; bis Phase 10
  nicht persistiert, immer aus beim Start.
- **Shortcutkeys unter Einstellungen (User-Entscheid 2026-12-19):** nur die
  Sektions-Zeilen tragen Shortcuts — Strg+A (Stretch), Strg+H (Histogramm),
  Strg+C (Clipping), Strg+P (Messen), Strg+Shift+S (Sterne). Die Untermenüs
  (Stretch, Overlay) und die Einträge Sprachwahl / Werkzeugleiste (AG3/AG4)
  erhalten **keine** eigenen Shortcutkeys;
  „Link“ in Einstellungen → Stretch ebenfalls ohne Shortcut.
- **Shortcutkeys fest vorgegeben** (User-Entscheid 2026-12-19): keine
  individuelle Belegung; AG5 (Tastaturkurzbefehle) entfällt ersatzlos.
