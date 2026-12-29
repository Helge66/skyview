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

## AG3 — Einstellung Debayer
- Menü **Einstellungen → Allgemein → Sektion „Debayer"**: Checkbox
  **„debayer"** (Default **aus**) + Dropdowns **Pattern** [Auto, RGGB, BGGR,
  GBRG, GRBG] und **Algorithmus** [RCD (Default), VNG4, AMAZE, AHD, DCB, HPHD,
  IGV, LMMSE, Fast Debayer] + **persistierte Checkbox für die User-Rückfrage
  bei aktivem Debayer, ob das Bild debayert werden soll**; persistiert via
  QSettings (Querschnitt roadmap.md, Einstellungen global; User-Entscheid
  2026-12-29 (2.) + Grundsatzentscheidung 2026-12-29).

## AG4 — Toolbar-Toggle-Button mit Strg+B
- Toggle-Button in der Werkzeugleiste, Shortcut **Strg+B** (globale
  Shortcut-Regel; Belegung in Shortcut-Tabelle `manual.md`),
  **nicht-persistentes Umschalten** Debayer/Nicht-Debayer; **ausgegraut, wenn
  kein Debayering möglich**.
- **Reihenfolge der Toggle-Buttons** (und Checkboxen in Einstellungen →
  Allgemein → Werkzeugleiste): **Autostretch, Debayer, Histogramm, Clipping,
  Star Detection, DateinamenMenü** — alle Toggle-Buttons **gleiche Größe**.
- Startwert aus persistierter Menü-Einstellung (Persistierungsregel
  User-Entscheid 2026-12-19, analog andere Toolbar-Toggles).
- **Neuladen bei Toggle:** Betätigen des Toggle-Buttons lädt die **Bilddatei
  neu ein** (neue Debayer-Vorgabe, Umsetzung auf `m_original`); bei
  durchgeführten Manipulationen zuvor **Rückfrage auf Verwerfen aller
  Änderungen**. Während einer laufenden Manipulation (MTF-Dialog offen) ist
  der Toggle **gesperrt**.
- Checkbox-Label „debayer" (QSettings-Keys bleiben bestehen); persistierte
  Rückfrage-Checkbox: Antwort „Nein" gilt **nur für dieses eine Bild**.

## AG5 — Umsetzung auf m_original beim Einlesen (keine History)
- Debayer wird **beim Einlesen auf `m_original`** umgesetzt: Debayer aktiv →
  debayertes Bild in `m_original` speichern; inaktiv → Rohbild in
  `m_original`. **Kein History-Eintrag** — die bisherige AG5-Logik
  (`Manipulation::Type::Debayer`, Replay-Rückbau in `setDebayerActive`) **entfällt**
  bei der Neu-Umsetzung; deterministisches Replay der Manipulationen arbeitet
  auf dem jeweiligen Ursprungsbild in `m_original`.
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
