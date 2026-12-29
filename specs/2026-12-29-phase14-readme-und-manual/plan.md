# Plan — Phase 14: Readme und Manual

Referenzen: mission.md **Kernprinzip 11** (Dokumentation: Handbuch `manual.md`
und Hilfe-Menü, User-Entscheid 2026-12-29), roadmap.md **Phase 14 — Readme und
Manual**, tech-stack.md (Architektur, i18n/Übersetzungen, Installation/Packaging,
Test und Validierung). AGs vor Umsetzung mit User abstimmen.

## AG1 — Dokument `manual.md` aufbauen
- Die Abschnitte **„Kurzbeschreibung"** (Einleitung unter dem README-Titel) und
  **„Shortcut-Tabelle"** (bisher Unterabschnitt der Kurzanleitung in `README.md`)
  werden in das neue Dokument **`manual.md`** (Repo-Root) überführt; `README.md`
  verweist auf `manual.md`. **Umfang (User-Entscheid 2026-12-29):** nur diese
  beiden Abschnitte werden überführt; die README-Kurzanleitung bleibt sonst
  bestehen.
- Daraus wird eine **Anleitung zum Programm skyview** mit der Gliederung:
  - **Allgemein:** was macht das Programm (Randbedingungen, Auflösung, Dateiformate etc.)
  - **Oberfläche:** wie ist die Oberfläche aufgebaut
  - **Funktionen:** welche Funktionen machen was
  - **Einstellungen:** welche Einstellungen bewirken was
- **Keine User-Entscheidungen** und **keine Änderungshistorie** in `manual.md`
  (reine Bedienungsanleitung für die aktuelle Version; Änderungen an Funktionen
  und Bedienung werden außerhalb des Dokuments mit Programmversionsnummer
  geführt — siehe CHANGELOG).

## AG2 — Auslieferung von `manual.md` (Installationsskripte)
- `manual.md` wird als Lieferartefakt installiert (z. B.
  `/usr/share/doc/skyview/manual.md`) — CMake-Install-Regel ergänzen
  (analog `README.md`/`CHANGELOG.md` unter `share/doc/skyview/`), Packaging
  (deb/Windows/macOS) mit aufnehmen.

## AG3 — Menü Hilfe → „Handbuch" (erster Eintrag)
- Neuer Menüpunkt **„Handbuch"** als **erster Eintrag** im Menü **Hilfe**.
- Zeigt die **mit ausgelieferte Datei `manual.md`** in einem **eingebauten
  Dialog** an (User-Entscheid 2026-12-29: `QTextBrowser` mit
  `setMarkdown` — Markdown interpretieren/gerendert anzeigen).
- Quelle (User-Entscheid 2026-12-29): **installiertes Lieferartefakt**
  (`/usr/share/doc/skyview/manual.md`); Fallback im Dev-Lauf: Repo-Datei.
- Übersetzung (de/en) für Menüpunkt und Dialog-Titel.

## AG4 — Menü Hilfe → „Über skyview": Lizenz-Hinweis
- Zusätzlich zur Versionsanzeige: **Hinweis auf die Lizenz** und ein
  **klickbarer Link auf die lokale Lizenzdatei** (User-Entscheid 2026-12-29:
  RichText-Link `file:///usr/share/doc/skyview/LICENSE` in einem QLabel).
- `LICENSE` wird als Lieferartefakt per CMake install ausgeliefert
  (`/usr/share/doc/skyview/LICENSE`).
- Übersetzung (de/en) für den Lizenz-Hinweis.

## AG5 — Tests & Doku
- Unit-Tests (Qt Test, tech-stack.md „Test und Validierung"): Menü Hilfe hat
  „Handbuch" als ersten Eintrag; „Über skyview" enthält Lizenz-Hinweis und Link;
  Handbuch-Dialog rendert `manual.md`; Install-Regel vorhanden.
- README (Abschnitt Doku), CLASS-DIAGRAM.md, CHANGELOG.md aktualisieren.
- Übersetzungen (de/en) für alle neuen UI-Texte.
