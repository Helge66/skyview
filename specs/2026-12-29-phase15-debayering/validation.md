# Validation — Phase 15: Debayering

Referenzen: mission.md Kernprinzip 12, roadmap.md Phase 15 + Querschnitt
(Test-Regel: Unit-Tests in `tests/` über CMake/CTest, lokal und CI),
tech-stack.md „Test und Validierung".

**Grundsatzentscheidung 2026-12-29:** Debayering ist ein fundamentaler Eingriff
auf die Bilddaten — Umsetzung beim Einlesen auf `m_original` (debayered oder
Rohbild), **kein History-Eintrag**, Toggle lädt die Datei neu (bei
Manipulationen Rückfrage auf Verwerfen). Siehe mission.md Kernprinzip 12.

## Automatisierte Prüfungen

- **Build:** CMake konfigurieren + Build fehlerfrei auf allen drei Plattformen
  (Linux, Windows, macOS), siehe tech-stack.md.
- **CTest:** alle Unit-Tests grün, insbesondere:
  - Erkennung: FITS/XISF mit Bayer-Keyword → debayer-fähig + Pattern korrekt;
    RGB-Dateien (JPG/PNG/TIFF) → nicht debayer-fähig; ARW-Roh via libraw →
    debayer-fähig.
  - Debayer-Algorithmus: synthetisches Bayer-Bild mit bekannten Farbflächen →
    rekonstruierte RGB-Werte korrekt; 2×2-Minimalbild; Pattern-Varianten
    (RGGB/GRBG/GBRG/BGGR) liefern konsistente Ergebnisse.
  - Einlesen auf `m_original`: Debayer aktiv → `m_original` hält debayered RGB;
    inaktiv → Roh-Mono; **kein History-Eintrag**, kein Dirty-Flag.
  - Toggle Strg+B: lädt Datei neu; bei Manipulationen Rückfrage auf Verwerfen
    aller Änderungen; ohne Manipulationen keine Rückfrage.
  - Toolbar-Reihenfolge: Autostretch, Debayer, Histogramm, Clipping, Star
    Detection, DateinamenMenü — alle Toggle-Buttons gleiche Größe.

## Manuelle Endprüfung

- Reale Testbilder (Konsoleneingabe User 2026-12-29) laden:
  `./testdata/test-linear-rgb.fits` — als RGB erkannt, Debayer-Button
  **ausgegraut**; `./testdata/linear-ndb-16i.fits` — non-debayered, Debayer
  möglich.
- Debayer aktiv → Datei wird debayert eingelesen (`m_original` = RGB);
  inaktiv → Rohbild in `m_original`. Einstellung „debayer" + Pattern +
  Algorithmus + Rückfrage-Checkbox unter Einstellungen → Allgemein → Sektion
  „Debayer" persistiert (Neustart prüft Persistenz).
- Toggle **Strg+B** lädt die Datei neu (debayered ↔ roh); wurden Manipulationen
  durchgeführt, erfolgt Rückfrage auf Verwerfen aller Änderungen.
- Bildwechsel bei nur Debayering: **keine Rückfrage auf Speicherung**.
- Doku: `manual.md` enthält Sektion Debayer + Shortcut Strg+B;
  `CLASS-DIAGRAM.md` aktuell.
