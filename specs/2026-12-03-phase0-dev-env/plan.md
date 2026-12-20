# Plan — Phase 0: Entwicklungsumgebung

Datum: 2026-12-03
Branch: `feature/2026-12-03-phase0-dev-env`

Aufgabengruppen in Umsetzungsreihenfolge. Referenzen: `../mission.md`,
`../roadmap.md` (Phase 0), `../tech-stack.md`, sowie `requirements.md` und
`validation.md` in diesem Verzeichnis.

## AG1 — CMake-Projektstruktur

- `CMakeLists.txt` anlegen, C++17, plattformübergreifend
  (Linux/Windows/macOS) gemäß `../tech-stack.md`.
- GitHub-geeignete Projektstruktur: `src/`, `specs/`, `testdata/`,
  `.github/workflows/`.
- Leeres Hauptprogramm (Hallo-Fenster oder Konsole) als Build-Nachweis.

## AG2 — Abhängigkeiten (Qt6, cfitsio, Phase-2-Bibliotheken)

- Qt6 pro Plattform über System-/Paketverwaltung installieren und per
  `find_package(Qt6 REQUIRED COMPONENTS Widgets Test)` einbinden (Test für
  Unit-Tests, siehe `../tech-stack.md` „Test und Validierung").
- cfitsio als Systempaket installieren und per `find_library`/`find_path`
  einbinden.
- Phase-2-Bildformat-Bibliotheken als Systempakete installieren und je per
  `find_library`/`find_path` einbinden: **libtiff** (TIFF), **libheif**
  (HEIF), **libraw** (ARW). JPG/PNG/BMP laufen über Qt `QImage`, XISF über
  eigenen Parser (keine Bibliothek nötig).
- Einrichtungsschritte pro Plattform im README dokumentieren.

## AG3 — VS-Code-Konfiguration

- CMake Tools einrichten; `.vscode/tasks.json` (configure + build) und
  `.vscode/launch.json` (Debug direkt aus VS Code) anlegen.
- Start/Debug lokal verifizieren.

## AG4 — CI (GitHub Actions)

- Workflow `.github/workflows/build.yml`: Build-Matrix für Linux, Windows,
  macOS; Qt6, cfitsio sowie libtiff/libheif/libraw installieren; CMake
  configure + build + CTest ausführen.
- Lauf auf `main` und Feature-Branches (Push/PR).

## AG5 — Prüfung und Abschluss

- Alle Muss-Kriterien aus `validation.md` in diesem Verzeichnis prüfen.
- Ergebnis dokumentieren; Phase 0 ist abgeschlossen, wenn CI grün ist und
  der lokale Start/Debug aus VS Code funktioniert.
