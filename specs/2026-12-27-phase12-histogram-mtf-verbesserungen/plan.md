# Plan — Phase 12: Histogramm-/MTF-Verbesserungen (Aufgabengruppen)

Referenzen: mission.md Kernprinzipien 8/9, roadmap.md Phase 12, tech-stack.md.
**User-Entscheid 2026-12-27: komplette Phase 12 (AG1–AG7); Kammfilter = Analyse +
freie bessere Variante.**

## AG1 — Kammfilter-Fehler beheben (Histogramm-Anzeige) ✅ umgesetzt 2026-12-27
- **Analyse (2026-12-27, Testbild `testdata/test-histogramm-auto-linear-rgb-16i.tiff`,
  3828×2948 16-Bit):** Der Kamm sitzt in den **Roh-Bins** (3296 Vorzeichenwechsel
  im belegten Bin-Bereich), nicht erst nach dem Pooling. Gemessen (Kamm =
  Vorzeichenwechsel, R-Kanal, 400/800/1200 Spalten): roh 217/344/425;
  **Median 3 auf Roh-Bins VOR dem Pooling: 6/20/35**; Median nach Pooling
  (Status quo): 85/123/131; gleitender Mittelwert nach Pooling: schlechter als roh.
- **Entschieden (User-Entscheid 2026-12-27):** Kammfilter **vor dem Pooling auf die
  Roh-Bins anwenden**, Median Fenster 3 (`Histogram::medianFilter` unverändert).
  Umsetzung in `HistogramWidget.cpp` (~Zeile 185-190):
  `draw = combFilter ? pool(medianFilter(rawBins)) : pool(rawBins)`.
  **Nur Anzeige** — Tooltip liest weiterhin die ungefilterten Roh-Bins
  (Kernprinzip 8).
- Unit-Tests: Kamm-Eingabe (abwechselnd hohe/niedrige Roh-Bins) wird in der
  Anzeige geglättet, Rohdaten via Tooltip unverändert.

## AG2 — MTF: Rückfrage bei OK ohne „Anwenden" ✅ umgesetzt 2026-12-27
- StretchDialog/MainWindow: wurde „Anwenden" genutzt, aber OK ohne weitere
  Änderung → QMessageBox „Änderung anwenden?" (Ja/Nein), User-Entscheid 2026-12-19.
- **Umsetzung 2026-12-27:** `m_paramsDirty`/`m_iterativeApplied` in MainWindow;
  accepted-Handler liest Parameter + Kanalmaske **vor** der QMessageBox aus (die
  eingebettete Eventloop der Box kann das Dialogfenster mit WA_DeleteOnClose
  löschen — dangling pointer, SIGSEGV im ersten Testlauf), dann Rückfrage, bei
  Ja `applyIterativeStretch(p, mask)`. Unit-Test `okWithoutApplyAsksAndApplies`
  (Ja → History 1→2, Dirty gesetzt).

## AG3 — MTF: Kanalwahl-Toggle-Button ❌ nicht gewollt (User-Entscheid 2026-12-27)
- Wurde umgesetzt (Toggle „RGB" ↔ „einzeln" im MTF-Fenster, Test
  `channelToggleButtonRgbEinzeln`) und auf User-Wunsch **wieder entfernt**
  (StretchDialog, Test, Specs). Kanalwahl nur über die Farb-Checkboxen R/G/B.

## AG4 — MTF: gesetzte Checkbox hervorheben ✅ umgesetzt 2026-12-27
- Aktivierte Checkbox (Farb-Checkboxen) mit kräftigerer schwarzer Umrandung
  (QSS/Style), User-Entscheid 2026-12-19.

## AG5 — Sprachauswahl als Dropdown ✅ umgesetzt 2026-12-27
- Einstellungen → Allgemein → „Sprache": statt zweier Radio-Actions ein
  QComboBox (Deutsch/English); Persistierung wie bisher.

## AG6 — Bilddatei-Fenster (optional, rechts) — Kernprinzip 9 ✅ umgesetzt 2026-12-27
- **Umsetzung 2026-12-27:** neues Widget `FilePanelWidget` (QTreeWidget, Spalten
  „Name"/„Typ", `setSortingEnabled` = sortierbar nach Name und Dateityp, Rollbalken
  rechts) rechts im Zentral-Widget (`MainWindow`: zentrale Spalte [Bild | Histogramm]
  links, Panel rechts; Breite 140–320 px). Liste aus `imageFilesInWorkingDir()`
  (Filter auf lesbare Formate), Markierung des aktuellen Bilds synchron zu
  `<`/`>` über `refreshFilePanel()` in `openFile`; Klick auf Eintrag → `openFile`.
 - **Sichtbarkeit & Breite (beide persistiert, User-Entscheid 2026-12-27):**
  Sektion **„Bilddateien" liegt über „Werkzeugleiste"** und enthält die
  Checkbox **„Bilddatei-Fenster anzeigen"** (persistiert `filepanel/visible`,
  Default **aus**) sowie die **Breite** (Spinbox 120–480 px, Default 200,
  persistiert `filepanel/width` = Vorgabe beim Öffnen). Das Panel ist **in X
  über einen QSplitter änderbar** — Ziehen mit der Maus gilt **nur für die
  Programmlaufzeit** und wird nicht persistiert (User-Entscheid 2026-12-27).
- **Werkzeugleiste-Sektion:** persistierte Checkbox **„Bilddatei-Fenster (📁)"**
  (`toolbar/filePanel`, Default sichtbar) steuert nur die **Anzeige des
  📁-Toggle-Buttons** in der Werkzeugleiste.
- **Nicht persistiert (nur Instanz/Programmlaufzeit, User-Entscheid 2026-12-27):**
  der Toolbar-Toggle **📁** (Klick wie alle Toggle-Buttons nicht persistiert) und
  der Shortcut **Strg+F** (QWidgetAction in der „Bilddateien"-Zeile, `persist=false`).
- README Kurzanleitung + Shortcut-Tabelle (Strg+F), CLASS-DIAGRAM.md.
 - Unit-Test `filePanelAg6` (Liste, Markierung, Klick lädt, Button nicht persistiert,
  Sync zu `>`); bestehende Tests angepasst (Layout-Spalte, Shortcut-Anzahl,
  graue Hinweise 6 Zeilen). CTest 9/9 grün.
- **Ergänzung 2026-12-27 (User-Entscheid, Constitution mission.md Kernprinzip 9):**
  Bildwechsel-Buttons `<`/`>` bekommen die Shortcuts **←** / **→** (Pfeiltasten;
  genehmigte Ausnahme von der globalen Shortcut-Regel). Umsetzung: Shortcut an den
  Toolbar-Actions der Buttons + `triggered` → `loadAdjacentImage(±1)` (QPushButton im
  QToolBar feuert bei Shortcut nicht `clicked`), Hinweis im Tooltip. README
  Shortcut-Tabelle, mission.md, roadmap Phase 12. Tests: Shortcut-Anzahl 16,
  Pfeiltasten als Ausnahme in der Regelprüfung, Action-Trigger löst Bildwechsel aus.

## AG8 — Histogramm X-Achse log2 ❌ entfernt (User-Entscheid 2026-12-27)
- War umgesetzt (Checkbox „Log2 (X-Achse)“, Default an, `overlay/histogramLog2X`,
  log2-Mapping in `HistogramWidget`) und wurde auf User-Wunsch **vollständig
  entfernt**: Constitution (mission.md Kernprinzip 8), roadmap Phase 12, Source
  (`HistogramWidget`, `MainWindow`), Tests (`log2XAxisMapping`,
  `log2XAxisNoRangesBeforeZero`, `log2XLabelsWithTestImage`,
  `histogramLog2XOption`), README, CHANGELOG. Die X-Achse ist wieder **linear**.
- **Verbleibend (User-Entscheid 2026-12-27):** X-Achsen-Beschriftung in
  Helligkeitsstufen — Checkbox **„Helligkeitsstufen (X-Achse)“** in
  Einstellungen → Overlay → Sektion „Histogramm", Default **aus**, persistiert
  (`overlay/histogramXLabels`). Umsetzung: `HistogramWidget::setShowXLabels()`;
  10 Teilstriche, Wert = Helligkeit an der Achsposition, Graph macht unten Platz.
  **Korrektur 2026-12-27:** Beschriftung UND Hover-Helligkeitsbereich beziehen
  sich auf die Bin-Anzahl (16Bit-Checkbox): 256 Bins → 8-Bit-Skala 0–255,
  65536 Bins → 16-Bit-Skala 0–65535 (Wert = Bin-Index). **Letzter Wert
  (k=10) rechtsbündig an der Graph-Kante** (User-Entscheid 2026-12-27).
  Tests: `xLabelsShownOnDemand` (pixächer: nichts über den rechten Rand hinaus,
  Text endet rechtsbündig), `histogramXLabelsOption`, `xScaleFollowsBinCount`.

## AG7 — Tests & Doku ✅ abgeschlossen 2026-12-27
- Unit-Tests je AG liegen vor (Filter, OK-Rückfrage, Panel-Sync, Labels, Shortcuts);
  CLASS-DIAGRAM.md, README, tech-stack.md, roadmap.md, CHANGELOG.md aktuell.
- **Backlog-Übernahme 2026-12-27:** „Anwenden"-Button im MTF-Fenster direkt links
  neben OK/Abbrechen platziert (Reset bleibt links). Test `applyButtonDirectlyLeftOfOk`.
- Damit sind alle Punkte der Phase 12 umgesetzt bzw. als „nicht gewollt/entfernt"
  dokumentiert (AG3 Toggle, AG8 log2). Phase 12 abgeschlossen; CTest 9/9 grün.
