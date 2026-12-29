# Validation — Phase 14: Readme und Manual

Referenzen: tech-stack.md „Test und Validierung" (Qt Test + CTest, CI auf
Linux/Windows/macOS), mission.md Kernprinzipien 6 und 11, roadmap.md Phase 14.

## Unit-Tests (tests/, CTest)

- **Menü Hilfe, erster Eintrag „Handbuch":** `menuBar()->findChildren<QMenu*>()`
  → Menü „Hilfe" → erster Action-Text ist „Handbuch" (de) bzw. „Manual" (en).
- **„Über skyview" mit Lizenz-Hinweis:** Dialog-/About-Text enthält Lizenz-Hinweis
  und Link/Pfad auf die Lizenzdatei.
- **Handbuch-Dialog rendert `manual.md`:** Handbuch öffnen → Dialog sichtbar,
  enthält gerenderten Markdown-Inhalt (z. B. eine Überschrift aus `manual.md`).
- **Install-Regel:** CMake installiert `manual.md` und `LICENSE` nach
  `share/doc/skyview/` (Packaging-/Install-Test bzw. CMake-Prüfung).
- **README verweist auf `manual.md`:** Kurzbeschreibung und Shortcut-Tabelle
  sind aus der README entfernt und in `manual.md` überführt.
- **Sprache:** de/en-Umschaltung übersetzt Menüpunkt und Dialog (Translations
  gepflegt).

## Manuelle Endprüfung

- Programm starten → Menü **Hilfe** → erster Eintrag **„Handbuch"** → Dialog
  zeigt `manual.md` gerendert an (Überschriften, Shortcut-Tabelle lesbar).
- **Hilfe → Über skyview** zeigt Version + Lizenz-Hinweis; Link auf Lizenzdatei
  ist klickbar/aufrufbar.
- Installation (deb/Paket) enthält `/usr/share/doc/skyview/manual.md` und
  `.../LICENSE`; der Windows-Installer (Inno Setup, `packaging-win/build-installer.ps1`)
  enthält `manual.md` und `LICENSE` im Anwendungsverzeichnis neben `skyview.exe`
  (dort sucht die App gemäß `MainWindow::manualFilePath()`; das Skript bricht
  bei fehlenden Dateien mit Fehler ab).
- `manual.md` enthält keine User-Entscheidungen und keine Änderungshistorie.

## CI

- GitHub Actions (Linux/Windows/macOS): Build + CTest grün; neue Unit-Tests
  laufen in allen Plattform-Jobs.
