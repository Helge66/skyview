# Validation — Phase 0: Entwicklungsumgebung

Datum: 2026-12-03
Branch: `feature/2026-12-03-phase0-dev-env`

Legt fest, wie die Einrichtung der Entwicklungsumgebung erfolgreich geprüft
wird. Referenzen: `../mission.md`, `../roadmap.md` (Phase 0),
`../tech-stack.md`, sowie `requirements.md` und `plan.md` in diesem Verzeichnis.

## Muss-Kriterien (alle müssen erfüllt sein)

1. **CMake-Build lokal:** `cmake -S . -B build` und `cmake --build build`
   laufen auf dem Entwicklungsrechner (Linux) fehlerfrei durch.
2. **Abhängigkeiten gefunden:** `find_package(Qt6)` (inkl. `Qt6::Test`) sowie
   cfitsio, libtiff, libheif und libraw werden vom CMake-Build gefunden und
   gelinkt (libtiff/libheif/libraw ab Phase 2).
3. **VS Code Start/Debug:** Projekt lässt sich in VS Code konfigurieren,
   bauen und per Debug (F5) starten; am Ende liegt eine ausführbare Datei vor
   (`../tech-stack.md`).
4. **CI grün:** GitHub Actions baut das Projekt fehlerfrei auf **Linux,
   Windows und macOS** (Build-Matrix) bei jedem Push/PR.
5. **Dokumentation:** README beschreibt die Einrichtung von Qt6, cfitsio,
   CMake und VS Code für jede Zielplattform.
6. **Querschnitt bereinigt:** Phase 0 ist in `../roadmap.md` als eigene Phase
   geführt; Phase 1 verweist nicht mehr auf Phase-0-Aufgaben.

## Prüfschritte

1. Frisches Clone des Repos; CMake configure und build lokal ausführen —
   keine Fehler, Binary existiert.
2. VS Code öffnen, CMake Tools konfigurieren, Build-Task ausführen, Debug
   starten — Programm startet, Debugger hängt.
3. Push auf Branch `feature/2026-12-03-phase0-dev-env` — GitHub Actions
   Workflow läuft grün für alle drei Plattformen.
4. README-Schritte auf einem zweiten System (oder Container/VM) nachvollziehen
   — Einrichtung funktioniert dokumentiert.
5. `../roadmap.md` prüfen: Phase 0 vorhanden, Phase 1 ohne Umgebungsaufgaben.

## Ergebnisdokumentation

- Pro Prüfschritt: bestanden/nicht bestanden mit kurzer Notiz (inkl.
  CI-URL des Workflow-Runs).
- Festhalten auf dem Branch `feature/2026-12-03-phase0-dev-env`; erst bei
  allen Muss-Kriterien „bestanden“ ist Phase 0 abgeschlossen und Phase 1
  (`../2026-12-03-phase1-fits-gui/`) kann starten.

## Ergebnisse (Stand 2026-12-03, Entwicklungssandbox)

- CMake 4.2.3 lokal funktionsfähig (`cmake -S . -B build` läuft bis zur
  Qt6-Prüfung).
- cfitsio als Systempaket: `find_library`/`find_path` erkennen
  `libcfitsio.so` und `fitsio.h`; Probe-Programm baut, linkt gegen
  `libcfitsio.so.10` und meldet Version 4.6.3 — **bestanden**.
- Qt6: `find_package(Qt6)` schlägt in dieser Sandbox erwartungsgemäß fehl
  (`qt6-base-dev` nicht installiert, kein sudo) — klarer Fehlertext.

## Abschluss (Stand 2026-12-08)

- VS Code Start/Debug manuell geprüft: Projekt konfiguriert, Build-Task
  läuft, Debug (F5) startet das Programm — **bestanden**.
- CI grün: GitHub Actions baut fehlerfrei auf **Linux, Windows und macOS**
  (Build-Matrix) — **bestanden**.
- Damit sind alle Muss-Kriterien bestanden — **Phase 0 ist abgeschlossen**;
  Phase 1 (`../2026-12-03-phase1-fits-gui/`) baut auf dieser verifizierten
  Umgebung auf.
- Erweiterung 2026-12-11 (aus Phase 2): zusätzlich libtiff, libheif, libraw
  als Systempakete je Plattform (README + CI); Qt6::Test für Unit-Tests.
