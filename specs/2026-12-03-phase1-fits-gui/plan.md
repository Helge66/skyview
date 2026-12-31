# Plan — Phase 1 (Release 0.1.0): GUI-Grundgerüst + FITS-Anzeige

Datum: 2026-12-03
Branch: `feature/2026-12-03-phase1-fits-gui`

Aufgabengruppen in Umsetzungsreihenfolge. Referenzen: `../mission.md`,
`../roadmap.md` (Phase 1 + Querschnitt), `../tech-stack.md`, sowie
`requirements.md` und `validation.md` in diesem Verzeichnis.

## Voraussetzung

Projektstruktur, Build-System (CMake) und Entwicklungsumgebung (VS Code,
Qt6, cfitsio, CI) werden in **Phase 0** eingerichtet — siehe
`../2026-12-03-phase0-dev-env/`. Phase 1 baut auf dieser Umgebung auf.
Phase-0-Validierung: Qt6-Build, VS-Code-Start/Debug und CI (grün auf allen
drei Plattformen) sind verifiziert — Phase 0 ist abgeschlossen.

## AG1 — Querschnittliche Grundlagen (aus `../roadmap.md` „Querschnitt")

- Fenstergröße: Start-Default 80 % der Bildschirmbreite und -höhe; beim
  Schließen merken, nach Neustart wieder annehmen.
- Fehlerbehandlung: Klartext-Fehlerdialog mit Angabe der fehlerliefernden
  Funktion, bestätigungspflichtig, schließt nach Bestätigung.
- Sprachunterstützung: i18n-Scaffolding für Deutsch (Default) und Englisch;
  alle Dialoge ab dem ersten Fenster sprachfähig.
- Menüleisten-Grundgerüst mit Platzhalter-Einträgen (Menüpunkte werden in
  Phasen 2–17 verdrahtet).

## AG2 — GUI-Grundgerüst

- Hauptfenster: Bildanzeigebereich als zentraler Bereich, Menüleiste oben,
  Werkzeugleiste unten (Platzhalter, noch ohne Funktion).
- Dateiauswahl (Datei → Öffnen): Filter der unterstützten Bildformate
  (Extension: `*.fit`, `*.fits`); während der Auswahl auf alle Formate (*)
  umstellbar (siehe `../mission.md` Kernprinzip 4).
- Modulares Layout gemäß `../tech-stack.md`: definierte Schnittstelle
  zwischen GUI und Dateizugriff/Bildmanipulation vorbereiten.

## AG3 — FITS-Loader (cfitsio)

- cfitsio einbinden; FITS-Datei öffnen; Bilddaten (Pixel) und Metadaten
  (Header) einlesen.
- Datenmodell für temporäres Bild anlegen (Basis für spätere Manipulationen
  in Phase 4, inkl. Dirty-Flag-Schnittstelle — Schnittstelle ab Phase 1
  vorhanden, Manipulations-Tracking erst ab Phase 4 aktiv).
- Fehlerfälle über den Klartext-Fehlerdialog (AG1) melden.

## AG4 — Lineare FITS-Anzeige

- Bilddaten linear (roh, ohne Stretch) als Anzeigebild aufbereiten.
- Gleichachsige Skalierung an die Fenstergröße, keine Verzerrung;
  Letterbox (Default) gemäß `../roadmap.md` Phase 3.
- Anzeige im Bildbereich des Hauptfensters.

## AG5 — Validierung

- Umsetzung gegen `validation.md` in diesem Verzeichnis prüfen.
- Manueller Test mit dem Testbild `./testdata/streched-rgb-32f.fit` auf
  mindestens einem Zielsystem (Linux/Windows/macOS).
- Ergebnis dokumentieren und Branch-Stand festhalten.
