# Validation — Phase 9: Menü-Verdrahtung

Datum: 2026-12-19
Branch: `feature/2026-12-19-phase9-menu-wiring`

Legt fest, wie die Implementierung dieser Phase erfolgreich geprüft wird.
Referenzen: `../mission.md`, `../roadmap.md` (Phase 9 + Querschnitt),
`../tech-stack.md`, sowie `requirements.md` und `plan.md` in diesem
Verzeichnis.

## Muss-Kriterien (alle müssen erfüllt sein)

1. **Build und Tests:** Projekt kompiliert per CMake fehlerfrei; alle
   Unit-Tests (CTest) bestanden, lokal und in der CI grün auf allen drei
   Plattformen.
2. **Menü-Hinweise:** Jeder Menüpunkt mit Shortcut zeigt die
   Tastenkombination als grauen Hinweis rechts im Menü; Toolbar-Buttons
   zeigen den Shortcut zusätzlich im Tooltip.
3. **Datei-Menü:** Öffnen **Strg+O**, Speichern **Strg+S**, Speichern
   unter **Strg+Alt+S** — wirksam und als Hinweis im Menü sichtbar.
4. **Einstellungen-Menü:** Sprachwahl und Werkzeugleiste (Sichtbarkeit
   einzelner Buttons) sind vorhanden und funktionieren (User-Entscheid
   2026-12-19, `requirements.md`). AG5 „Tastaturkurzbefehle“ ist gestrichen —
   Shortcutkeys fest vorgegeben (User-Entscheid 2026-12-19).
5. **Sprachwahl (Einstellungen → Allgemein → Sektion „Sprache“):** Default =
   Systemsprache (Fallback Deutsch); Wechsel sofort nach Auswahl (live) —
   alle offenen Dialoge (Text, Buttons inkl. Qt-Standard-Buttons,
   Fehlermeldungen) zeigen direkt die neue Sprache; explizite Wahl persistiert
   (QSettings) und gewinnt nach Neustart gegenüber dem System. Menüreihenfolge
   Einstellungen: Allgemein, Stretch, Overlay.
5a. **Werkzeugleiste:** Jeder Toolbar-Button ist einzeln ein-/ausblendbar
   (Einstellungen → Werkzeugleiste, persistiert; Default alle sichtbar).
5b. **Phase-6/7-Menüeinträge:** Alle fensterweiten Actions (Strg+1–4,
   Strg+L, Strg+A, Strg+H, Strg+C, Strg+Shift+S, Strg+P) haben sichtbare
   Menü-Einträge mit grauem Shortcut-Hinweis; „Beenden" ohne Shortcut.
5d. **AG4 Werkzeugleiste (Einstellungen → Allgemein):** Sektion „Werkzeugleiste"
   mit 6 Checkboxen (A/H/Clipping/Sternanalyse/Bildwechsel/Werkzeugmenü — ohne
   Pixelanzeige, redundant zu Overlay → Messen, User-Entscheid 2026-12-19),
   Default alle sichtbar; Änderung persistiert (QSettings `toolbar/<key>`) und
   wird nach Neustart übernommen; Sichtbarkeit läuft über die Toolbar-Actions.
6. **Persistierung:** Alle neuen Einstellungen werden via QSettings
   persistiert (Querschnitt „Einstellungen (global)").
7. **Sprache:** Alle neuen Texte/Tooltips/Menüpunkte de/en via QTranslator.
8. **Shortcut-Regel:** Keine neuen Shortcutkeys ohne User-Zustimmung;
   Belegung in der Shortcut-Tabelle `README.md` gepflegt.
9. **Manuelle Endprüfung** mit `testdata/linear-rgb-32f.fit`: Menü-Hinweise
   sichtbar, Datei-Menü-Shortcuts wirken, Sprachwechsel in Dialogen
   wirksam, Werkzeugleiste ein-/ausblendbar (falls entschieden).
