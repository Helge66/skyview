# Validation — Phase 6: Analyse-Overlays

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
2. **Histogramm-Overlay:** `HistogramWidget` ist als halbtransparentes Overlay
   mit geringer Höhe zwischen Werkzeugleiste und unterem Rand im Hauptfenster
   eingebunden (Overlay-Modus aus Phase 5, Alpha per Render-Test prüfbar);
   zeigt das Histogramm des aktuell angezeigten Bildes (gesamtes Bild);
   Kanalwahl über Farb-Checkboxen (ausgewählt volle Farbe, abgewählt dunkler);
   linear/log10 umschaltbar; an/aus schaltbar; Aktualisierung bei Bildwechsel
   und Stretch (Debounce + Busy-Cursor gemäß Querschnitt). Per Unit-Test +
   manuelle Prüfung mit `testdata/test-stretch-rgb.fit`.
3. **Platesolve:** Himmelskoordinaten ermitteln, Katalogobjekte (Messier,
   NGC, IC, LDN, SH2) als Kreis-Overlay markieren und beschriften; per Unit-Test
   des Katalog-Matchings (synthetische Koordinaten) + manuelle Prüfung.
4. **Tilt:** Verkippung aus der Stern-Geometrie berechnen und als Rechteck-
   Overlay anzeigen; per Unit-Test der Geometrie (synthetische Sternpositionen).
5. **Overlays sind reine Anzeige:** kein Dirty-Flag, keine Manipulation
   (mission.md Kernprinzip 1) — per Unit-Test.
6. **Pan/Zoom-Anzeige/Clipping (2026-12-13):** Pan per linker Maustaste + Strg
   (Ausschnitt folgt Maus, bleibt nach Loslassen); Zoom-%-Label zentral 1 s nach
   Debounce; Clipping-Overlay an/aus, Parameter in Einstellungen → Clipping
   persistiert (QSettings), Defaults < 0,05 % / > 99 % (16-Bit-Max) — per
   Unit-Test (Pan-Logik, Zoom-Label-Timer, Clipping-Schwellen, Persistenz).
6b. **Querschnitt:** de/en für alle neuen UI-Texte; Fehler als Klartext-Dialog
   mit Funktionsangabe; Busy-Cursor bei Berechnungen.
7. **Doku aktuell:** `README.md`, `CLASS-DIAGRAM.md`, `CHANGELOG.md`;
   Version 0.6.0.
