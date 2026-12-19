# Requirements — Phase 2 (Release 0.2.0): Einlesen und Speichern

Datum: 2026-12-11
Branch: `feature/2026-12-11-phase2-load-save`

## Kontext

Dieses Feature setzt **Phase 2** aus `../roadmap.md` um und baut auf
**Phase 1** (`../2026-12-03-phase1-fits-gui/`) auf: GUI-Grundgerüst,
FITS-Loader (cfitsio) und lineare Anzeige sind vorhanden; die
Schnittstellen `IImageLoader` / `ImageDocument` inkl. Dirty-Flag-Schnittstelle
(siehe `../tech-stack.md` § Architektur) sind vorbereitet.

Übergeordnete Ziele und Kernprinzipien siehe `../mission.md` (insb.
Kernprinzip 1 „temporär und destruktiv" und Kernprinzip 4
„Dateiauswahl-Filter"); technische Rahmenbedingungen (C/C++, native GUI,
plattformübergreifend, modulare Architektur, schlanker Stack) siehe
`../tech-stack.md`; Unit-Tests (Qt Test über CTest, lokal + CI) siehe
`../tech-stack.md` „Test und Validierung".

## Scope (Umfang)

**In Scope:**

1. Alle Formate einlesen **und** speichern: FIT, XISF, HEIF, TIFF, JPG, PNG,
   BMP, ARW — inklusive Metadaten (`../roadmap.md` Phase 2, `../tech-stack.md`
   „Datenformate und Persistenz").
2. Arbeitsverzeichnis-Logik: Das Verzeichnis der geöffneten Datei ist das
   Arbeitsverzeichnis; beim Laden aus einem anderen Verzeichnis wechselt es.
3. Rückfrage bei ungespeicherten Manipulationen vor dem Laden eines neuen
   Bildes (nicht bei Autostretch). Die Dirty-Flag-Schnittstelle ist ab
   Phase 1 vorhanden; das Manipulations-Tracking wird erst ab Phase 4
   aktiv — die Rückfrage aktiviert sich, sobald Manipulationen vorliegen.
4. Rückfrage beim Überschreiben einer Datei durch Speichern
   (mission.md Kernprinzip 3 — nichts ohne Zustimmung überschreiben).
5. Menüs „Speichern“ (unter Name und Ort der eingelesenen Datei) und
   „Speichern unter“ (wahlfreier Name, Verzeichnis, Format).
6. Alle Manipulationen werden vor dem Speichern destruktiv angewendet,
   außer Autostretch (mission.md Kernprinzip 2).
7. Dateiauswahl-Filter um alle unterstützten Formate erweitern
   (mission.md Kernprinzip 4, tech-stack.md).
8. Menü **„Hilfe → Über skyview"** zeigt Programminformation und die aktuelle
   Versionsnummer (SemVer) an (tech-stack.md „Versionierung").

**Out of Scope (erst ab Phase 3+):**

- Anzeige-Optimierungen (Zoom, Kanalansicht, Letterbox/Pillarbox-Umschaltung).
- Stretch-Funktionen (Phase 4) — das Dirty-Flag wird erst dort gesetzt.
- Histogramm (Phase 5), Platesolve/Tilt (Phase 17/11), Synchronbetrieb (Phase 13).

## Entscheidungen

| Thema | Entscheidung | Begründung |
|---|---|---|
| Architektur | Weitere Formate als eigene Loader/Writer hinter `IImageLoader` bzw. neuer `IImageWriter`-Schnittstelle; GUI bleibt schnittstellengekoppelt | Modulares Layout (`../tech-stack.md` § Architektur) |
| JPG/PNG/BMP | Qt-eigene Bild-IO (`QImage`) | Standardbibliothek, plattformübergreifend (tech-stack.md Leitregel) |
| TIFF | libtiff (Systempaket) | Standardbibliothek, plattformübergreifend |
| HEIF | libheif (Systempaket) | De-facto-Standard, plattformübergreifend |
| XISF | eigener Parser/Writer (offenes Format) | keine etablierte Standardbibliothek |
| ARW | libraw (Systempaket) | De-facto-Standard für Kamera-Rohformate |
| Speichern | immer inkl. Metadaten; Manipulationen destruktiv anwenden (außer Autostretch) | roadmap.md Phase 2, mission.md Kernprinzipien 1–2 |
| Rückfragen | Klartext-Dialoge über ErrorDialog-Mechanismus bzw. QMessageBox, bestätigungspflichtig | Querschnitt Fehlerbehandlung (`../roadmap.md`) |

## Referenzen

- `../mission.md` — Zweck und Kernprinzipien (temporär/destruktiv, Autostretch, User-Kontrolle, Dateiauswahl-Filter).
- `../roadmap.md` — Phase 2 und Abschnitt „Querschnitt“.
- `../tech-stack.md` — C/C++, native GUI, Datenformate, modulare Architektur, Test und Validierung.
- `../2026-12-03-phase1-fits-gui/` — Feature-Doku Phase 1 (Basis dieser Phase).
