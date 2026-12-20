# Requirements — Phase 1 (Release 0.1.0): GUI-Grundgerüst + FITS-Anzeige

Datum: 2026-12-03
Branch: `feature/2026-12-03-phase1-fits-gui`

## Kontext

Dieses Feature setzt **Phase 1 (Release 0.1.0)** aus `../roadmap.md` um:

- GUI-Grundgerüst ohne Funktion.
- FITS-Datei einlesen.
- FITS-Datei linear anzeigen.

Es ist das Fundament für alle späteren Phasen (2–7) und baut auf den
querschnittlichen Grundlagen auf, die `../roadmap.md` im Abschnitt
„Querschnitt“ definiert: Fenstergröße (80 %-Default, gemerkt), Fehlerbehandlung
(Klartext, bestätigungspflichtig), Sprachunterstützung (Deutsch default,
Englisch) und das Menüleisten-Grundgerüst mit Platzhaltern.

Übergeordnete Ziele und Kernprinzipien siehe `../mission.md`; technische
Rahmenbedingungen (C/C++, native GUI, plattformübergreifend, modulare
Architektur, SemVer, GitHub) siehe `../tech-stack.md`.

## Scope (Umfang)

**In Scope:**

1. Querschnittliche Grundlagen: Fenstergröße 80 %/Persistenz,
   Klartext-Fehlerdialog, i18n-Scaffolding (DE/EN), Menüleisten-Grundgerüst.
2. GUI-Grundgerüst: Hauptfenster mit Menüleiste (Platzhalter-Einträge),
   Werkzeugleiste (Platzhalter) und Bildanzeigebereich.
3. FITS-Loader auf Basis von **cfitsio**: Bilddaten und Metadaten (Header)
   einlesen.
4. Lineare Anzeige: FITS-Bilddaten als Graustufen-/RGB-Bild im Anzeigebereich,
   gleichachsige Skalierung an die Fenstergröße, Letterbox (Default).
5. Dateiauswahl mit Filter der unterstützten Bildformate (Extension), während
   der Auswahl auf alle Formate (*) umstellbar (`../mission.md` Kernprinzip 4).

**Out of Scope (erst ab Phase 2+):**

- Weitere Formate (XISF, HEIF, TIFF, JPG, PNG, BMP, ARW).
- Speichern, Arbeitsverzeichnis-Logik, Speicher-Rückfragen.
- Zoom, Kanalansicht, Stretch-Funktionen, Histogramm, Platesolve, Tilt, Sync.
- Vollständig verdrahtete Menüs und Werkzeugleiste (nur Platzhalter).

## Entscheidungen

| Thema | Entscheidung | Begründung |
|---|---|---|
| GUI-Toolkit | **Qt** | De-facto-Standard für native C/C++-GUIs; plattformübergreifend (Linux/Windows/macOS); erfüllt „native GUI, kein Web-Service“ aus `../tech-stack.md`. |
| FITS-Bibliothek | **cfitsio** (NASA) | Standardbibliothek für FITS; liest Bilddaten und Metadaten (Header). |
| Build-System | **CMake** | Plattformübergreifend kompilierbar; VS Code startet/debuggt via CMake Tools; Projektstruktur für GitHub vorbereitet. |
| Umfang GUI-Grundgerüst | Fenster + Menü-Platzhalter + Werkzeugleiste + Bildbereich | Entspricht dem Querschnitt in `../roadmap.md`; Menüs werden in Phasen 2–17 verdrahtet. |
| Anzeige | Linear, gleichachsig skaliert, Letterbox-Default | Vorgabe aus `../roadmap.md` Phase 3 / Release 0.3.0. |

## Referenzen

- `../mission.md` — Zweck und Kernprinzipien von skyview.
- `../roadmap.md` — Phase 1 (Release 0.1.0) und Abschnitt „Querschnitt“.
- `../tech-stack.md` — C/C++, native GUI, Plattformen, SemVer, GitHub,
  modulare Architektur mit definierten Schnittstellen.
