# Validation — Phase 6 (Release 0.6.0): Analyse-Overlays

Datum: 2026-12-13
Branch: `feature/2026-12-13-phase6-overlays`

Legt fest, wie die Implementierung dieser Phase erfolgreich geprüft wird.
Referenzen: `../mission.md`, `../roadmap.md` (Phase 6 + Querschnitt),
`../tech-stack.md`, sowie `requirements.md` und `plan.md` in diesem
Verzeichnis.

## Muss-Kriterien (alle müssen erfüllt sein)

1. **Build und Tests:** Projekt kompiliert per CMake fehlerfrei; alle
   Unit-Tests (CTest) bestanden, lokal und in der CI grün auf allen drei
   Plattformen.
2. **Histogramm-Leiste:** `HistogramWidget` ist als eigene Leiste zwischen
   Bildanzeige und Werkzeugleiste im Hauptfenster eingebunden — **kein Overlay
   im Bild** (User-Entscheid 2026-12-16); **Hintergrundfarbe = Hintergrundfarbe
   des sichtbaren Viewports (Letterbox-/Pillarbox-Balken, nicht die des
   Hauptfensters)** (per Render-Test prüfbar, nicht transparent); zeigt das
   Histogramm des aktuell angezeigten Bildes (gesamtes Bild); **keine
   Kanalauswahl** — Histogramm folgt dem angezeigten Bild (RGB oder Mono), auch
   bei Anzeige-Umschaltung per Strg+1–4; **keine linear/log10-Umschaltung im
   Widget; an/aus schaltbar; Aktualisierung bei Bildwechsel und Stretch
   (Debounce + Busy-Cursor gemäß Querschnitt). Menü **Einstellungen → Overlay →
   Sektion „Histogramm“**: Histogramm an/aus (Default aus), linear/log10 (Default
   linear), Höhe 40–480 px (Default 120 px), QSettings-persistiert. Per Unit-Test
   + manuelle Prüfung mit `testdata/linear-rgb-32f.fit`.
3. **Overlays sind reine Anzeige:** kein Dirty-Flag, keine Manipulation
   (mission.md Kernprinzip 1) — per Unit-Test.
4. **Pan/Zoom-Anzeige/Clipping (2026-12-13, Pan geändert 2026-12-16):** Pan per
   linker Maustaste allein (Ausschnitt folgt Maus, bleibt nach Loslassen);
   Zoom-Auswahl/Reset per Strg + linke Maustaste; Zoom-%-Label zentral 1 s nach
   Debounce (Prozent auf Monitor-Pixel bezogen: 100 % = 1 Bildpixel =
   1 Monitorpixel, m_scale = 1,0); Clipping-Overlay an/aus, Parameter in Einstellungen → Overlay →
   Sektion „Clipping“ persistiert (QSettings), Defaults < 0,05 % / > 99 % (16-Bit-Max) — per
   Unit-Test (Pan-Logik, Zoom-Label-Timer, Clipping-Schwellen, Persistenz).
5. **Querschnitt:** de/en für alle neuen UI-Texte; Fehler als Klartext-Dialog
   mit Funktionsangabe; Busy-Cursor bei Berechnungen.
6. **Shortcut-Migration (AG1):** Alle registrierten Shortcuts sind
   regelkonform (Strg/Alt/Shift + Buchstabe/Zahl oder F1–F12) und lösen per
   Tastendruck die jeweilige Funktion aus (Kanalwahl Strg+1–4, Einpassen
   Strg+P, Autostretch an/aus Strg+A); README-Shortcut-Tabelle aktuell —
   per Unit-Test.
7. **Doku aktuell:** `README.md`, `CLASS-DIAGRAM.md`, `CHANGELOG.md`;
   Version 0.6.0.
