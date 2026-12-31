# Plan — Phase 5 (Release 0.5.0): Histogramm-Komponente

Datum: 2026-12-13
Branch: `feature/2026-12-13-phase5-histogram`

Aufgabengruppen in Umsetzungsreihenfolge. Referenzen: `../mission.md`,
`../roadmap.md` (Phase 5 + Querschnitt), `../tech-stack.md` (inkl. §
Architektur, Histogramm-Eintrag), sowie `requirements.md` und
`validation.md` in diesem Verzeichnis. Baut auf Phase 4 auf
(`../2026-12-13-phase4-stretch-mtf/`).

## Voraussetzung

Phase 4 ist abgeschlossen (Release 0.4.0, Branch
`feature/2026-12-13-phase4-stretch-mtf`): 16-Bit-Pipeline
(`ImageDocument` hält `Format_RGBX64`/`Format_Grayscale16`), MTF-Modul
(`src/MtfStretch.*`) und nicht-modales MTF-Funktionsfenster
(`src/StretchDialog.*`) mit Debounce-Schiebereglern sind vorhanden.

## AG1 — Histogramm-Kernmodul

- Reines Berechnungsmodul (getrennt vom Widget, testbar ohne GUI):
  Histogramm über 256 Bins (16-Bit-Werte per >>8 aggregiert) für Mono
  (Grayscale16, eine Linie, keine Kanalwahl) und RGB (RGBX64), Kanäle
  einzeln (R/G/B) oder als RGB (drei Linien).
- Übergabe des `ImageDocument`-Bildes; Ergebnis: `quint32[256]` pro Kanal.

## AG2 — Histogramm-Widget `HistogramWidget`

- Eigenes `QWidget` (wiederverwendbar, in beliebige Fenster einbindbar):
  - X-Achse = Helligkeit (256 Bins), Y-Achse = Anzahl Bildpunkte pro Stufe.
  - Umschaltbar linear / nichtlinear (Y-Achse log10-skaliert, 0-Werte als
    kleinster darstellbarer Wert).
  - Kanalwahl über Farb-Checkboxen RGB (drei Linien) / R / G / B (bei Farbbildern
    umschaltbar; eine Steuerung für Histogramm-Anzeige und MTF-Anwendung);
    bei Monobildern keine Kanalwahl (Buttons leer/deaktiviert).
  - Optionaler halbtransparenter Zeichenmodus (Overlay-Nutzung in Phase 6).
- `setHistogram(...)` / `setChannel(...)` / `setLogScale(bool)` /
  `setOverlayMode(bool)`; Neuzeichnen bei `resizeEvent`.

## AG3 — Einbindung MTF-Funktionsfenster (erste Einbindung)

- `StretchDialog` zeigt oberhalb der s/m/h-Schieberegler das
  `HistogramWidget` — **Höhe = 1,5 × sizeHint des Widgets (automatische Komponentengröße)**
  (50 % größer als die automatische Komponentengröße):
  - Histogramm des **aktuell dargestellten (Preview-)Bildes**.
  - Darüber die **MTF-Streckkurve** der eingestellten Parameter (s/m/h),
    gezeichnet aus `MtfStretch::apply` über [0,1].
  - Live-Aktualisierung zusammen mit der MTF-Vorschau (Debounce gemäß
    Querschnitt: erst nach ~300 ms Stillstand neu berechnen, Busy-Cursor
    währenddessen).

## AG4 — Tests und Doku

- Unit-Tests `tests/tst_histogram.*`: Binning (256 Bins, >>8-Aggregation),
  Kanalmodi (RGB/R/G/B, Mono nur bei Graustufen), log10-Skalierung,
  Hover-Tooltip, MTF-Kurvenpunkte gegen `MtfStretch::apply`.
  Mit Realdaten: mono `testdata/linear-r-32f.fit` (computeAll: r==g==b==mono);
  Kreuzcheck Kanalmaske gegen `linear-{r,g,b}.fit` (siehe validation.md).
- `CLASS-DIAGRAM.md` aktualisieren (neue Klasse `HistogramWidget` +
  Histogramm-Modul), `README.md` Kurzanleitung, `CHANGELOG.md`.
- Version auf 0.5.0 (CMakeLists.txt).
