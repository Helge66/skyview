# Validation — Phase 12: Bilddateifenster: Markieren, Löschen, Verschieben

Referenzen: tech-stack.md „Test und Validierung" (Qt Test + CTest, CI auf
Linux/Windows/macOS), mission.md Kernprinzipien 9/10, roadmap.md Phase 12.

## Unit-Tests (tests/, CTest)

- **Markierung toggeln:** Strg + linke Maustaste auf Listeneintrag fügt
  Markierung hinzu, erneuter Klick entfernt sie; Strg+M toggelt Markierung
  des aktuell angezeigten Bildes.
- **Markierung bleibt über Bildwechsel erhalten:** nach `<`/`>`-Bildwechsel
  ist Markierung unverändert.
- **Löschen ohne Markierung:** Entf bei leerer Markierung zeigt Hinweis
  „Keine Datei markiert" und löscht nichts.
- **Löschen mit Markierung:** Entf → Rückfrage → Bestätigung löscht Dateien
  (QFile::exists == false) und aktualisiert Liste; Abbruch löscht nichts.
- **Verschieben ohne Markierung:** Strg+V bei leerer Markierung zeigt
  Hinweis und verschiebt nichts.
- **Verschieben mit Markierung:** Strg+V → Zielordner-Dialog → Auswahl
  verschiebt Dateien (alte Pfade existieren nicht mehr, neue existieren),
  Liste aktualisiert.
- **Neues Verzeichnis anlegen:** rechte Maustaste im Zielordner-Dialog
  erzeugt neues Verzeichnis.

## Manuelle Endprüfung

- Bilddatei-Fenster öffnen (Strg+F) → mehrere Dateien per Strg+Klick
  markieren → Entf → Rückfrage erscheint mit korrekter Anzahl → Bestätigen →
  Dateien sind gelöscht, Liste aktualisiert.
- Strg+M markiert aktuelles Bild → Strg+V → Zielordner wählen → Dateien
  verschoben.
- Rechte Maustaste im Zielordner-Dialog → neues Verzeichnis anlegen →
  verschieben in das neue Verzeichnis.
- Bildwechsel mit `<`/`>` → Markierung bleibt erhalten.

## CI

- Build + `ctest` grün auf ubuntu-latest, windows-latest, macos-latest
  (`.github/workflows/build.yml`).
- README-Kurzanleitung, Shortcut-Tabelle und `CLASS-DIAGRAM.md` aktuell
  (Kernprinzip 6 / Querschnitt).
