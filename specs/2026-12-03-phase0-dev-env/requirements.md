# Requirements — Phase 0: Entwicklungsumgebung

Datum: 2026-12-03
Branch: `feature/2026-12-03-phase0-dev-env`

## Kontext

Dieses Feature setzt **Phase 0 („Entwicklungsumgebung“)** aus
`../roadmap.md` um. Phase 0 ist die Voraussetzung für alle weiteren Phasen:
Ohne eingerichtete Umgebung (CMake, VS Code, Abhängigkeiten, CI) lässt sich
kein Feature bauen oder prüfen.

Rahmenbedingungen siehe `../tech-stack.md` (C/C++, plattformübergreifend
Linux/Windows/macOS, VS Code Start/Debug, ausführbare Datei, GitHub,
Standardbibliotheken bevorzugt). Die Projektziele und Kernprinzipien siehe
`../mission.md`.

## Scope (Umfang)

**In Scope:**

1. CMake-Projektstruktur (plattformübergreifend, GitHub-geeignet).
2. Abhängigkeiten bereitstellen: **Qt6** und **cfitsio**; ergänzt um die
   Phase-2-Bildformat-Bibliotheken **libtiff**, **libheif**, **libraw**
   (JPG/PNG/BMP über Qt, XISF mit eigenem Parser — siehe
   `../2026-12-11-phase2-load-save/requirements.md`).
3. VS-Code-Konfiguration: CMake konfigurieren, Build, Start/Debug direkt aus
   VS Code (`launch.json`/`tasks.json`).
4. CI: GitHub Actions Workflow für Build auf Linux, Windows und macOS.
5. Dokumentation der Einrichtungsschritte pro Plattform (README).
6. Prüfung: fehlerfreier Build, Start/Debug aus VS Code, ausführbare Datei.

**Out of Scope:**

- Jegliche Programmfunktionalität (GUI, FITS-Loader, Anzeige) — das ist
  Phase 1 (`../2026-12-03-phase1-fits-gui/`).
- Querschnittliche Grundlagen der Anwendung (Fenstergröße, Fehlerdialog,
  i18n) — siehe `../roadmap.md` „Querschnitt“, umgesetzt ab Phase 1.

## Entscheidungen

| Thema | Entscheidung | Begründung |
|---|---|---|
| Build-System | **CMake** | Standard für plattformübergreifende C/C++-Projekte; VS Code via CMake Tools direkt start-/debugbar (`../tech-stack.md`). |
| GUI-Toolkit | **Qt6**, eingebunden per `find_package(Qt6)` | Qt6 über die System-/Paketverwaltung der jeweiligen Plattform installieren; schlank, ohne zusätzlichen Paketmanager. |
| FITS-Bibliothek | **cfitsio als Systempaket** | Passt zu „Standardbibliotheken bevorzugt“ (`../tech-stack.md`); Paketverwaltung der Plattform (apt, brew, …). |
| Bildformat-Bibliotheken (ab Phase 2) | **libtiff, libheif, libraw als Systempakete** | TIFF/HEIF/ARW; JPG/PNG/BMP über Qt `QImage`, XISF mit eigenem Parser — Paketverwaltung der Plattform. |
| C++-Standard | **C++17** | Von Qt6 vorausgesetzt; konservative, broadly supported Basis. |
| Plattform-Prüfung | **Lokal + GitHub Actions** | Lokaler Build/Debug auf dem Entwicklungsrechner plus CI-Build (GitHub Actions) für Linux, Windows, macOS bei jedem Push. |
| IDE | **VS Code** | Start/Debug direkt aus VS Code gefordert (`../tech-stack.md`). |

## Referenzen

- `../mission.md` — Zweck und Kernprinzipien von skyview.
- `../roadmap.md` — Phase 0 (Entwicklungsumgebung).
- `../tech-stack.md` — C/C++, Plattformen, VS Code, GitHub, Standardbibliotheken.
- `../2026-12-03-phase1-fits-gui/` — Phase 1, baut auf Phase 0 auf.
