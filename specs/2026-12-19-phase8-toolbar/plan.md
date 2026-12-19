# Plan — Phase 8: Oberfläche und Werkzeugleiste

Datum: 2026-12-19
Branch: `feature/2026-12-19-phase8-toolbar`

Aufgabengruppen in Umsetzungsreihenfolge. Referenzen: `../mission.md`,
`../roadmap.md` (Phase 8 + Querschnitt), `../tech-stack.md` (Architektur,
GUI, Shortcuts), sowie `requirements.md` und `validation.md` in diesem
Verzeichnis. Baut auf Phase 7 auf (`../2026-12-18-phase7-pixelanzeige/`).

## Voraussetzung

Phase 7 ist abgeschlossen (Release 0.7.0): Pixelanzeige rechts in der
Werkzeugleiste ist vorhanden.

## AG1 — Werkzeugleisten-Grundgerüst

- Bestehende untere Werkzeugleiste (`MainWindow::setupToolBar`) umbauen:
  Toggle-Buttons links, zentrierte Bildwechsel-Buttons, Werkzeugmenü-Button,
  Pixelanzeige rechts (bestehend).
- Layout: links Toggle-Gruppe, zentriert `<` `>` (mit stretch=1 dazwischen),
  rechts Werkzeugmenü + Pixelanzeige.

## AG2 — Toggle-Buttons (A / H / Clipping / Sterne)

- Vier Toggle-Buttons mit Icons/Labels.
- Verknüpfung mit bestehenden Shortcut-Actions (Strg+A, Strg+H, Strg+C,
  Strg+Shift+S) — Button-Status spiegelt Action-Zustand.
- **Persistierung (User-Entscheid 2026-12-19):** Startwert aus persistierten
  Menü-Einstellungen; Änderung über Button nicht persistiert UND ändert nicht
  die Menü-Checkbox (Button/Menü nach Start entkoppelt); Änderung über Menü
  oder Shortcut persistiert und spiegelt sich im Button. Im Setter: QSettings
  und Menü-Checkbox nur bei persist=true (Menü/Shortcut), Button-Sync immer.
- Sterne-Detection: **nur Toggle-UI ohne Funktion** (User-Entscheid
  2026-12-19; eigentliche Funktion folgt in Phase 10); bis dahin immer aus
  beim Start, nicht persistiert. Ab Phase 10 gleiche Persistierungsregel wie
  andere Toggles.
- Default beim Start aus Overlay-Einstellungen (Autostretch aus, Histogramm
  aus, Clipping aus, Sterne aus).

## AG3 — Bildwechsel (< / >)

- Liste der lesbaren Bilder im Arbeitsverzeichnis (sortiert); `<` lädt
  vorheriges, `>` nächstes Bild; **Wrap-Around** (User-Entscheid 2026-12-19:
  am letzten Bild springt `>` zum ersten, am ersten `<` zum letzten).
- Dirty-Flag-Rückfrage vor dem Laden (Phase 2), Busy-Cursor während Laden.

## AG4 — Werkzeugmenü-Button

- Button mit Pinsel-Icon, **reiner Platzhalter ohne Popup**
  (User-Entscheid 2026-12-19; Icon 2026-12-19: Pinsel statt Schraubenschlüssel).

## AG5 — Tests und Doku

- Unit-Tests: Toggle-Zustand spiegelt Shortcut, Bildwechsel lädt korrektes
  Bild, Wrap/Deaktivierung, Default aus QSettings.
- `CLASS-DIAGRAM.md`, `README.md` (Kurzanleitung + Shortcut-Tabelle),
  `CHANGELOG.md`.
