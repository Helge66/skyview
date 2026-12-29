# Requirements — Phase 14: Readme und Manual

**Kontext:** roadmap.md „Phase 14 — Readme und Manual" (User-Entscheid
2026-12-29, Reihenfolge-Korrektur: Histogramm-/MTF bleibt Phase 13).
Constitution: mission.md **Kernprinzip 11** (Dokumentation: Handbuch
`manual.md` und Hilfe-Menü) und **Kernprinzip 6** (Bedienungsanleitung — ab
Phase 14 in `manual.md`, bis dahin README `## Kurzanleitung`; jede Änderung an
Funktionen/Bedienung wird dort sofort dokumentiert). Technische
Rahmenbedingungen: tech-stack.md (Architektur, i18n/Übersetzungen de/en,
Installation/Packaging, Test und Validierung Qt Test + CTest/CI).

## Scope

1. **Dokument `manual.md`** (Repo-Root): Die README-Abschnitte
   **„Kurzbeschreibung"** (Einleitung unter dem Titel) und **„Shortcut-Tabelle"**
   werden nach `manual.md` überführt; daraus wird eine Anleitung zum Programm
   skyview mit der Gliederung **Allgemein** (Randbedingungen, Auflösung,
   Dateiformate etc.) / **Oberfläche** (Aufbau) / **Funktionen** (was macht was)
   / **Einstellungen** (welche Einstellung bewirkt was).
2. **Versionsbezug:** Änderungen an Funktionen und Bedienung werden mit
   **Programmversionsnummer** geführt; `manual.md` beschreibt die **aktuelle
   Version** — **keine Änderungshistorie** im Dokument.
3. **Keine User-Entscheidungen** in `manual.md` (reine Bedienungsanleitung).
4. **Menü Hilfe:** neuer Menüpunkt **„Handbuch"** als **erster Eintrag** zeigt
   die mit ausgelieferte Datei `manual.md` an (Markdown interpretieren/gerendert
   anzeigen).
5. **Menü Hilfe → „Über skyview":** zusätzlicher **Hinweis auf die Lizenz** und
   ein **Link auf die Lizenzdatei** (Lieferartefakt der Installationsskripte).
6. **Auslieferung:** `manual.md` und `LICENSE` werden über die
   Installationsskripte/Packaging mit ausgeliefert (z. B.
   `/usr/share/doc/skyview/manual.md` bzw. `.../LICENSE`).

## Out of Scope

- Keine Änderungshistorie in `manual.md`; keine User-Entscheidungen im Dokument.
- Keine neue Bedienungsfunktion — reine Dokumentations-/UI-Erweiterung.
- README behält Build/CI/Entwicklungs-Abschnitte; nur Kurzbeschreibung und
  Shortcut-Tabelle wandern nach `manual.md`.

## Entscheidungen (User-Entscheid 2026-12-29)

- Phase 14 „Readme und Manual" neu eingefügt (nach Phase 13); alle Phasen ab
  Phase 14 um 1 nach hinten.
- `manual.md` ist Anleitung für die aktuelle Version, Änderungen zu Funktionen
  und Bedienung werden mit Programmversionsnummer geführt (nicht im Dokument).
- Hilfe-Menü: „Handbuch" als erster Eintrag; „Über skyview" mit Lizenz-Hinweis
  und Link auf die Lizenzdatei (Lieferartefakt).
- **Umfang `manual.md`:** nur „Kurzbeschreibung" + „Shortcut-Tabelle" werden
  aus der README überführt; die README-Kurzanleitung bleibt sonst bestehen. Die
  Gliederung Allgemein/Oberfläche/Funktionen/Einstellungen wird aus diesen
  Inhalten aufgebaut.
- **Handbuch-Anzeige:** eingebauter Dialog (`QTextBrowser` mit `setMarkdown`),
  rendert die Markdown-Datei im Programm.
- **Quelle der `manual.md`:** installiertes Lieferartefakt
  (`/usr/share/doc/skyview/manual.md`); Fallback im Dev-Lauf: Repo-Datei.
- **Lizenz-Hinweis:** klickbarer Link (RichText, `file://`-Pfad) auf die lokal
  installierte Lizenzdatei `/usr/share/doc/skyview/LICENSE`.
