# Validation — Phase 12: Histogramm-/MTF-Verbesserungen ✅ abgeschlossen 2026-12-27

Referenzen: tech-stack.md „Test und Validierung" (Qt Test + CTest, CI auf
Linux/Windows/macOS), roadmap.md Phase 12, mission.md Kernprinzipien 8/9.

## Unit-Tests (tests/, CTest 9/9 grün)

- **AG1 Kammfilter (pre-pool):** `combFilterBeforePooling`, `widgetCombFilterDisplayOnly`,
  `medianFilter3SmoothsComb` — Kamm-Eingabe wird in der Anzeige geglättet,
  Rohdaten (Tooltip) unverändert.
- **AG2 OK-Rückfrage:** `okWithoutApplyAsksAndApplies` — „Anwenden" + OK ohne
  weitere Änderung → Rückfrage, bei Ja History-Eintrag (1→2) + Dirty.
- **AG3 Kanalwahl-Toggle:** ❌ nicht gewollt (User-Entscheid 2026-12-27), entfernt;
  Test `channelToggleButtonRgbEinzeln` entfernt.
- **AG4 Checkbox-Hervorhebung:** Stylesheet `border: 2px solid black` auf
  gesetzten Farb-Checkbox-Indicators in `StretchDialog` (visuell, Doku in plan.md).
- **AG5 Sprach-Dropdown:** `languageSelectionAg3` — QComboBox de/en, live-Wechsel,
  persistiert (QSettings `language`).
- **AG6 Bilddatei-Fenster:** `filePanelAg6` — Liste nur anzeigbare Formate,
  Markierung synchron zu `<`/`>`, Klick lädt, 📁-Toggle nicht persistiert,
  Breite (`filepanel/width`) persistiert, Splitter-Resize nur Sitzung.
- **AG8 (Helligkeitsstufen-Beschriftung; log2 entfernt):** `xLabelsShownOnDemand`
  (Default aus, letzter Wert rechtsbündig, nichts über rechten Rand hinaus),
  `xScaleFollowsBinCount` (8-Bit-Skala 0–255 bei 256 Bins, 16-Bit 0–65535 bei
  65536 Bins; auch Hover-Tooltip), `histogramXLabelsOption` (Checkbox, Default
  aus, persistiert `overlay/histogramXLabels`).
- **Bildwechsel-Shortcuts ←/→:** `toolBarImageNavigation` (Actions feuern
  `loadAdjacentImage(±1)`), `viewShortcutsRuleCompliantAndWork` (Anzahl 16,
  Pfeiltasten als genehmigte Ausnahme).
- **„Anwenden" direkt links neben OK:** `applyButtonDirectlyLeftOfOk`.

## Manuelle Endprüfung

- Histogramm mit Kammfilter an/aus: Anzeige glatt, Tooltip zeigt Rohwerte;
  Helligkeitsstufen-Beschriftung an/aus, letzter Wert rechtsbündig.
- MTF: Anwenden → OK → Rückfrage; Abbrechen ohne Anwenden → keine Rückfrage;
  Button-Reihenfolge Reset | … | Anwenden | OK/Abbrechen.
- Bilddatei-Fenster: ein-/ausblenden (Checkbox „Bilddateien“, 📁-Button, Strg+F),
  Breite per Splitter (nur Sitzung) und Spinbox (persistiert), Sortierung,
  Sync der Markierung, Laden per Klick.
- Pfeiltasten ←/→ wechseln das Bild im Arbeitsverzeichnis.

## CI

- Build + `ctest` grün auf ubuntu-latest, windows-latest, macos-latest
  (`.github/workflows/build.yml`).
- README-Kurzanleitung + Shortcut-Tabelle aktuell (Kernprinzip 6),
  CLASS-DIAGRAM.md gepflegt, CHANGELOG.md geführt.
