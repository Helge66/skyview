# Plan — Phase 15: Debayering (Aufgabengruppen)

Referenzen: mission.md Kernprinzip 12 (Debayering) und Kernprinzip 7
(Manipulationshistorie), roadmap.md Phase 15 und Querschnitt (globale Shortcut-
Regel, Rückfrage-Regel, Doku-Regel), tech-stack.md (Architektur, Loader/Writer,
Test). AGs vor Umsetzung mit User abstimmen.

## AG1 — Erkennung: Debayer-fähigkeit und Pattern beim Einlesen
- Loader-Schnittstelle erweitern: Beim Einlesen werden Dateityp + Metadaten
  ausgewertet (FITS/XISF-Keywords, ARW via libraw, TIFF PhotometricInterpretation
  = CFA); Ergebnis im `ImageDocument`/`m_original` hinterlegen
  (z. B. `debayerPossible`, erkanntes Pattern).
- Vorschlag gemäß requirements.md (FITS `BAYERPAT`/`COLORTYP`/`CFAPATTERN`/
  `XBAYROFF`/`YBAYROFF`, libraw `filters`; Default JPG/PNG/BMP/HEIF/TIFF = RGB).
- `CLASS-DIAGRAM.md` aktualisieren (Querschnitt roadmap.md).

## AG2 — Debayer-Algorithmen
- Implementierung der Algorithmen **RCD (Default), VNG4, AMAZE, AHD, DCB, HPHD,
  IGV, LMMSE, Fast Debayer** auf der 16-Bit-Pipeline (bzw. HQ-Float-Pfad
  analog Phase 10) — Auswahl gemäß User-Entscheid 2026-12-29 (2.);
  Pattern Auto aus Metadaten, manuelles Pattern überschreibt Auto.

## AG3 — Einstellung Autodebayering
- Menü **Einstellungen → Allgemein → Sektion „Debayer"**: Checkbox An/Aus
  (Default **aus**) + Dropdowns **Pattern** [Auto, RGGB, BGGR, GBRG, GRBG] und
  **Algorithmus** [RCD (Default), VNG4, AMAZE, AHD, DCB, HPHD, IGV, LMMSE,
  Fast Debayer]; persistiert via QSettings (Querschnitt roadmap.md,
  Einstellungen global; User-Entscheid 2026-12-29 (2.)).

## AG4 — Toolbar-Toggle-Button mit Strg+B
- Toggle-Button in der Werkzeugleiste (Grid-Layout Querschnitt roadmap.md),
  Shortcut **Strg+B** (globale Shortcut-Regel; Belegung in Shortcut-Tabelle
  `manual.md`), nicht-persistentes Umschalten Debayer/Nicht-Debayer;
  **ausgegraut, wenn kein Debayering möglich**.
- Startwert aus persistierter Menü-Einstellung (Persistierungsregel
  User-Entscheid 2026-12-19, analog andere Toolbar-Toggles).

## AG5 — Integration in die Manipulationshistorie (m_current / m_process)
- Debayer auf `m_current` anwenden; bei Deaktivierung `m_current` aus
  `m_original` bis vor den Stand des zuletzt ausgeführten Debayering
  wieder aufbauen (deterministisches Replay, Kernprinzip 7).
- Während Manipulation: Debayer auf `m_process` anwenden bzw. `m_process`
  bis vor letzten Debayer-Stand aufbauen.
- **Kein Dirty-Flag, keine Speicher-Rückfrage** bei nur Debayering
  (Kernprinzip 12 / 2).

## AG6 — Tests, Doku, Diagramm
- Unit-Tests (Qt Test, CTest) für Erkennung und Debayer-Algorithmus (bekannte
  Bayer-Muster, Kantenfälle 2×2, R/G/B-Konsistenz).
- Reale Testbilder `./testdata/test-linear-rgb.fits` (RGB) und
  `./testdata/linear-ndb-16i.fits` (non-debayered) plus synthetisierte Bilder
  (Konsoleneingabe User 2026-12-29).
- `manual.md` aktualisieren (neue Bedienung, Kernprinzip 6/11),
  `CLASS-DIAGRAM.md` aktualisieren.
