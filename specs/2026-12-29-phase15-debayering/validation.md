# Validation — Phase 15: Debayering

Referenzen: mission.md Kernprinzip 12, roadmap.md Phase 15 + Querschnitt
(Test-Regel: Unit-Tests in `tests/` über CMake/CTest, lokal und CI),
tech-stack.md „Test und Validierung".

**Stand: Phase 15 abgeschlossen (AG1–AG6 umgesetzt, Version 0.15.0).**

## Automatisierte Prüfungen — alle grün (CTest, 12 Test-Binaries)

- **Build:** CMake konfigurieren + Build fehlerfrei (Linux; CI führt Windows/macOS).
- **CTest (12/12 bestanden):**
  - `tst_debayerinfo` — Erkennung: FITS `linear-ndb-16i.fits` (BAYERPAT=RGGB,
    NAXIS=2) → debayer-fähig + Pattern RGGB; RGB-FITS `test-linear-rgb.fits`
    → nicht debayer-fähig; JPG/TIFF-RGB → nicht debayer-fähig; Default-Werte.
  - `tst_debayer` — 9 Algorithmen auf synthetischen Bayer-Bildern:
    alle produzieren RGBX64; konstantes Bild bleibt konstant; Kantenfälle
    2×2, 1×N, N×1; R/G/B-Konsistenz an Bayer-Sites (nativer Kanal = Mono-Wert);
    FPx4-Eingabe → FPx4-Ausgabe; alle 4 Patterns; Fehlerfälle (leer/kein Pattern).
  - `tst_mainwindow::debayerAg3Ag4` — Menü-Sektion Debayer (Checkbox + 2 Dropdowns,
    5 Patterns / 9 Algorithmen), QSettings-Persistierung (`debayer/enabled`,
    `debayer/pattern`, `debayer/algorithm`), Toolbar-Button ausgegraut bei RGB,
    Strg+B-Toggle nicht persistiert.
  - `tst_mainwindow::debayerAg5` — Debayer auf `m_current` via Replay (Mono→RGB),
    History-Eintrag `Type::Debayer`, **kein Dirty-Flag**, Rückbau bei Deaktivierung
    (History gekürzt, Mono wiederhergestellt), deterministisches Replay
    (pixel-identisch), manuelle Pattern-Wahl überschreibt Auto (BGGR).

## Manuelle Endprüfung

- Reale Testbilder laden:
  - `./testdata/test-linear-rgb.fits` — als RGB erkannt, Debayer-Button
    **ausgegraut** ✅ (automatisiert in `debayerAg3Ag4`).
  - `./testdata/linear-ndb-16i.fits` — non-debayered (BAYERPAT=RGGB), Debayer
    möglich; Toggle **Strg+B** wechselt zwischen debayered/nicht-debayered ✅
    (automatisiert in `debayerAg5`).
- Autodebayer über Einstellungen → Allgemein → Sektion „Debayer"
  (An/Aus + Pattern + Algorithmus) wird persistiert (Neustart prüft
  Persistenz) ✅ (QSettings in `debayerAg3Ag4`).
- Bildwechsel bei nur Debayering: **keine Rückfrage auf Speicherung**
  ✅ (kein Dirty-Flag in `debayerAg5`).
- Während laufender MTF-Manipulation: Debayer auf `m_process` wird in
  `setDebayerActive` mitgeführt (Vorschau + Histogramm) ✅.
- Doku: `manual.md` enthält Sektion Debayer + Shortcut Strg+B ✅;
  `CLASS-DIAGRAM.md` aktuell (Stand Phase 15 AG5) ✅.
