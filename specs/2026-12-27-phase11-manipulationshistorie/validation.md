# Validation — Phase 11: Manipulationshistorie

Referenzen: tech-stack.md „Test und Validierung" (Qt Test + CTest, CI auf
Linux/Windows/macOS), mission.md Kernprinzipien 1/2/5/7, roadmap.md Phase 11.

## Unit-Tests (tests/, CTest)

- **History anlegen:** MTF „OK"/„Anwenden" hängt genau einen Eintrag mit
  korrektem Typ + Parametern (s/m/h, Kanalmaske) an.
- **History löschen:** `openFile()` mit neuem Bild leert die History.
- **Autostretch:** Autostretch an/aus erzeugt **keinen** History-Eintrag und
  setzt kein Dirty-Flag (Kernprinzip 2).
- **Deterministisches Replay:** nach MTF-Sitzung (mehrere „Anwenden"-Runden)
  liefert Replay(Original, History) pixelgleiches Ergebnis wie der Live-Pfad
  (16-Bit-Vergleich RGBX64; FPx4: Float-Vergleich mit Toleranz 1e-6).
- **Truncation:** „Anwenden" am Stand k löscht Einträge > k und Replay bis k
  ist pixelgleich zum damaligen `m_current`.
- **Dirty-Flag:** bestätigte Manipulation setzt Dirty; reine Anzeige
  (Clipping/Histogramm/Pixelanzeige) nicht.

## Manuelle Endprüfung

- Bild laden → MTF öffnen → 2× „Anwenden" → OK → Funktionen → Historie
  zeigt 2 Einträge chronologisch → „Anwenden" am 1. Stand stellt 1. Stand
  wieder her, 2. Eintrag verschwindet.
- Autostretch an → Historie bleibt leer; gespeicherte Datei enthält keinen
  Autostretch (Kernprinzip 2).
- Neues Bild laden → Historie leer.

## CI

- Build + `ctest` grün auf ubuntu-latest, windows-latest, macos-latest
  (`.github/workflows/build.yml`).
- README-Kurzanleitung und `CLASS-DIAGRAM.md` aktuell (Kernprinzip 6 /
  Querschnitt).
