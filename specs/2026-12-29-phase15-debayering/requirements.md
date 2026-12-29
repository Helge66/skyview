# Requirements — Phase 15: Debayering (Entmosaikieren von Bayer-Rohbildern)

Referenzen: mission.md **Kernprinzip 12** (Debayering), roadmap.md **Phase 15**,
tech-stack.md (Architektur, Loader/Writer, Test). User-Entscheid 2026-12-29.
Reiner Spec-Eintrag — **keine Implementierung ohne Freigabe**.

## Scope

- **Erkennung beim Einlesen:** Anhand Dateityp und Metadaten wird erkannt, ob
  ein Bild bereits debayered ist (RGB) oder debayert werden kann
  (Mono-Rohdaten mit Bayer-/CFA-Muster).
- **Grundsatzentscheidung 2026-12-29 (fundamentaler Eingriff auf die Bilddaten):**
  Debayering ist ein fundamentaler Eingriff auf die Bilddaten/Bilddatei —
  Folgemanipulationen haben nur Gültigkeit auf das jeweilige Ursprungsbild
  (RGB bzw. Mono undebayert). **Umsetzung beim Einlesen auf `m_original`:**
  Debayer aktiv → debayertes Bild in `m_original` speichern; inaktiv →
  Rohbild in `m_original`. **Kein History-Eintrag** — Debayer wird nicht in die
  Änderungshistorie aufgenommen.
- **Einstellung:** Menü **Einstellungen → Allgemein → Sektion „Debayer"** —
  Checkbox **„debayer"** (Default **aus**, User-Entscheid 2026-12-29) plus
  zwei persistierte Dropdowns (via QSettings):
  - **Pattern:** [Auto, RGGB, BGGR, GBRG, GRBG] — Auto liest das Pattern aus den
    Metadaten/Header; manuelle Auswahl überschreibt Auto
    (User-Entscheid 2026-12-29 (2.)).
  - **Algorithmus:** [RCD (Default), VNG4, AMAZE, AHD, DCB, HPHD, IGV, LMMSE,
    Fast Debayer] (User-Entscheid 2026-12-29 (2.)).
  - **Zusätzliche persistierte Checkbox:** User-Rückfrage bei aktivem Debayer,
    ob das Bild debayert werden soll — die Antwort „Nein" gilt **nur für
    dieses eine Bild** (nicht dauerhaft). Checkbox-Label „debayer"
    (QSettings-Keys bleiben bestehen, nur Label umbenannt).
- **Toggle-Button Werkzeugleiste** mit Shortcut **Strg+B**: nicht-persistentes
  Umschalten Debayer / Nicht-Debayer; **ausgegraut, wenn kein Debayering
  möglich** (bereits RGB oder keine Mosaik-Information). **Neuladen bei
  Toggle:** die Bilddatei wird neu eingelesen (neue Debayer-Vorgabe); bei
  durchgeführten Manipulationen zuvor **Rückfrage auf Verwerfen aller
  Änderungen**; während laufender Manipulation (MTF-Dialog offen) ist der
  Toggle **gesperrt**.
- **Toggle-Button-Reihenfolge** (Werkzeugleiste + Checkboxen Einstellungen →
  Allgemein → Werkzeugleiste): **Autostretch, Debayer, Histogramm, Clipping,
  Star Detection, DateinamenMenü** — alle Toggle-Buttons gleiche Größe.
- **Keine Manipulation:** Debayering setzt **kein Dirty-Flag** (analog
  Autostretch, Kernprinzip 2/12); bei nur Debayering und Bildwechsel **keine
  Rückfrage auf Speicherung**.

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
