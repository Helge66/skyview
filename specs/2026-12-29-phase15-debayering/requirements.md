# Requirements — Phase 15: Debayering (Entmosaikieren von Bayer-Rohbildern)

Referenzen: mission.md **Kernprinzip 12** (Debayering), roadmap.md **Phase 15**,
tech-stack.md (Architektur, Loader/Writer, Test). User-Entscheid 2026-12-29.
Reiner Spec-Eintrag — **keine Implementierung ohne Freigabe**.

## Scope

- **Erkennung beim Einlesen:** Anhand Dateityp und Metadaten wird erkannt, ob
  ein Bild bereits debayered ist (RGB) oder debayert werden kann
  (Mono-Rohdaten mit Bayer-/CFA-Muster).
- **Autodebayering (Einstellung):** Menü **Einstellungen → Allgemein →
  Sektion „Debayer"** — Checkbox **An/Aus** (Default **aus**, User-Entscheid
  2026-12-29) plus zwei persistierte Dropdowns (via QSettings):
  - **Pattern:** [Auto, RGGB, BGGR, GBRG, GRBG] — Auto liest das Pattern aus den
    Metadaten/Header; manuelle Auswahl überschreibt Auto
    (User-Entscheid 2026-12-29 (2.)).
  - **Algorithmus:** [RCD (Default), VNG4, AMAZE, AHD, DCB, HPHD, IGV, LMMSE,
    Fast Debayer] (User-Entscheid 2026-12-29 (2.)).
- **Toggle-Button Werkzeugleiste** mit Shortcut **Strg+B**: nicht-persistentes
  Umschalten Debayer / Nicht-Debayer; **ausgegraut, wenn kein Debayering
  möglich** (bereits RGB oder keine Mosaik-Information).
- **Keine Manipulation:** Debayering setzt **kein Dirty-Flag** (analog
  Autostretch, Kernprinzip 2/12); bei nur Debayering und Bildwechsel **keine
  Rückfrage auf Speicherung**.
- **Anwendung auf `m_current`:** Debayer wird auf dem aktuellen Bild
  `m_current` ausgeführt. Wird Debayer deaktiviert, wird `m_current` aus der
  Änderungshistorie (`m_original`) bis vor den Stand des zuletzt ausgeführten
  Debayering wieder aufgebaut.
- **Anwendung auf `m_process`** (während einer Manipulation): Debayer
  aktiviert → `m_process` wird debayert (nur wenn die Voraussetzungen gegeben
  sind); deaktiviert → `m_process` wird aus `m_original` bis vor den Stand des
  zuletzt ausgeführten Debayering wieder aufgebaut.

## Entscheidungen / Kontext

- **User-Entscheid 2026-12-29:** Debayering als neue Phase 15 in die Roadmap
  aufgenommen (alle Folgephasen rücken um 1 nach hinten); Constitution siehe
  mission.md Kernprinzip 12.
- **Vorschlag Debayering-Erkennung (zur Diskussion):** FITS/XISF —
  Metadaten-Keywords (z. B. `BAYERPAT`, `COLORTYP`, `CFAPATTERN`,
  `XBAYROFF`/`YBAYROFF`) und Kanalzahl 1 → debayer-fähig, Pattern aus Keyword,
  sonst Auto; ARW über libraw — Rohdaten mit Bayer-Filter (`filters` ungleich 0,
  3 Farben) → debayer-fähig; JPG/PNG/BMP/HEIF und TIFF — per Default bereits
  debayered (RGB), Ausnahme TIFF mit PhotometricInterpretation = CFA.
- **Debayer-Algorithmus:** Auswahl persistiert unter Einstellungen → Allgemein
  → Sektion „Debayer": **RCD (Default)**, VNG4, AMAZE, AHD, DCB, HPHD, IGV,
  LMMSE, Fast Debayer (User-Entscheid 2026-12-29 (2.)); Pattern „Auto" aus
  den Metadaten, manuell gewähltes Pattern überschreibt Auto.
- Shortcut **Strg+B** gemäß globaler Shortcut-Regel (roadmap.md Querschnitt)
  mit User-Zustimmung; Belegung in der Shortcut-Tabelle `manual.md`.
- Bedienung (neue Einstellung + neuer Toolbar-Button + Shortcut) wird gemäß
  Kernprinzip 6/11 sofort in `manual.md` dokumentiert.

## Testbilder

- **Reale Testbilder (Konsoleneingabe User, 2026-12-29):**
  `./testdata/test-linear-rgb.fits` (RGB, Debayer nicht möglich) und
  `./testdata/linear-ndb-16i.fits` (non-debayered), plus **synthetisierte
  Bilder** für Debayer-Tests (siehe Validation).
