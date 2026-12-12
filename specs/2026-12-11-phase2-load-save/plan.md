# Plan — Phase 2 (Release 0.2.0): Einlesen und Speichern

Datum: 2026-12-11
Branch: `feature/2026-12-11-phase2-load-save`

Aufgabengruppen in Umsetzungsreihenfolge. Referenzen: `../mission.md`,
`../roadmap.md` (Phase 2 + Querschnitt), `../tech-stack.md` (inkl. § Architektur
mit Schnittstellen und Modulzuordnung), sowie `requirements.md` und
`validation.md` in diesem Verzeichnis. Baut auf Phase 1 auf
(`../2026-12-03-phase1-fits-gui/`).

## Voraussetzung

Phase 1 ist abgeschlossen (GUI-Grundgerüst, FITS-Loader, lineare Anzeige,
Schnittstellen `IImageLoader`/`ImageDocument` inkl. Dirty-Flag-Schnittstelle,
Unit-Test-Infrastruktur). Phase 2 erweitert diese Basis.

## AG1 — Schnittstellen für Dateizugriff und Speichern erweitern

- `IImageLoader` bleibt die leseseitige Schnittstelle; ergänzend
  `IImageWriter`-Schnittstelle (Speichern inkl. Metadaten) gemäß
  `../tech-stack.md` § Architektur (modulares Layout).
- `ImageDocument` um Quellformat und Metadaten-Schreibpfad ergänzen.

## AG2 — Lesen aller Formate

- Loader für XISF, HEIF, TIFF, JPG, PNG, BMP, ARW hinter `IImageLoader`
  implementieren (Bibliothekswahl siehe requirements.md „Entscheidungen").
- Metadaten (Header/EXIF/XMP je nach Format) einlesen und in `ImageDocument`
  ablegen.
- Fehlerfälle über den Klartext-Fehlerdialog (Phase 1, AG1) melden.

## AG3 — Speichern aller Formate

- Writer hinter `IImageWriter` für alle Formate inkl. Metadaten.
- Manipulationen vor dem Speichern destruktiv anwenden, außer Autostretch
  (mission.md Kernprinzipien 1–2).
- Rückfrage beim Überschreiben vorhandener Dateien (bestätigungspflichtig).

## AG4 — Arbeitsverzeichnis-Logik

- Verzeichnis der geöffneten Datei = Arbeitsverzeichnis; wechselt beim
  Laden aus anderem Verzeichnis (roadmap.md Phase 2).

## AG5 — Rückfrage bei ungespeicherten Manipulationen

- Vor dem Laden eines neuen Bildes Rückfrage, wenn Dirty-Flag gesetzt
  (Schnittstelle ab Phase 1 vorhanden; Manipulations-Tracking erst ab
  Phase 4 aktiv, Rückfrage aktiviert sich automatisch, sobald welche
  vorliegen).
- Nicht bei Autostretch (mission.md Kernprinzip 2).

## AG6 — Menüs und Dateidialog verdrahten

- Menü Datei: „Speichern“ (Name/Ort der eingelesenen Datei) und
  „Speichern unter“ (wahlfreier Name, Verzeichnis, Format als
  Browser-Auswahlfenster).
- Dateiauswahl-Filter auf alle unterstützten Formate erweitern
  (mission.md Kernprinzip 4: während der Auswahl auf (*) umstellbar).
- Menü „Hilfe → Über skyview" verdrahten: Programminformation und aktuelle
  Versionsnummer (SemVer aus `tech-stack.md` „Versionierung") anzeigen.

## AG7 — Unit-Tests

- Tests für neue Loader/Writer, Arbeitsverzeichnis-Logik, Rückfragen und
  Dirty-Flag-Verhalten in `tests/` (Qt Test, CTest; siehe tech-stack.md
  „Test und Validierung").

## AG8 — Validierung

- Umsetzung gegen `validation.md` in diesem Verzeichnis prüfen.
- Manuelle Tests mit Testdateien aller Formate auf mindestens einem
  Zielsystem (Linux/Windows/macOS).
- Ergebnis dokumentieren und Branch-Stand festhalten.
