# Plan — Phase 12: Bilddateifenster: Markieren, Löschen, Verschieben (Aufgabengruppen)

Referenzen: mission.md Kernprinzip 9 und 10, roadmap.md Phase 12, tech-stack.md
(Architektur/`FilePanelWidget`, Test). AGs vor Umsetzung mit User abstimmen.

## AG1 — Datenmodell: Markierungszustand in FilePanelWidget
- Erweiterung von `FilePanelWidget` um eine Menge markierter Dateipfade
  (z. B. `QSet<QString> m_selectedFiles`).
- Markierung bleibt über Bildwechsel hinaus erhalten (Persistenz nur pro
  Sitzung, nicht QSettings-persistiert — User-Entscheid 2026-12-28).
- Sichtbare Hervorhebung markierter Einträge in der Liste (z. B. fett oder
  farbiger Hintergrund).
- `CLASS-DIAGRAM.md` aktualisieren (Querschnitt roadmap.md).

## AG2 — Menüleiste des Bilddateifensters
- Eigene Menüleiste (QToolBar oder QMenuBar) im `FilePanelWidget` mit zwei
  Icon-Buttons: **Löschen** (Lösch-Icon, z. B. `SP_TrashIcon`) und
  **Verschieben** (Verschiebe-Icon, z. B. `SP_ArrowForward` oder eigenes Icon).
- Buttons rufen die entsprechenden Aktionen auf (AG4 / AG5).

## AG3 — Markieren per Maus und Tastatur (Toggle)
- **Strg + linke Maustaste** auf einen Dateinamen in der Liste toggelt die
  Markierung (Eintrag in `m_selectedFiles` hinzufügen/entfernen).
- **Strg+M** toggelt die Markierung des aktuell angezeigten Bildes
  (das in der Liste mitgeführt wird).
- Markierung ist in der Liste sichtbar hervorgehoben.
- Shortcut **Strg+M** in der Shortcut-Tabelle `README.md` pflegen
  (globale Shortcut-Regel, Querschnitt roadmap.md).

## AG4 — Löschen markierter Bilddateien
- Auslöser: **Löschtaste (Entf)** im Bilddateifenster oder Lösch-Button
  in dessen Menüleiste.
- **Rückfrage** (QMessageBox) mit Anzahl und Namen der markierten Dateien;
  positive Bestätigung erforderlich.
- Bei Bestätigung: Dateien via `QFile::remove` löschen, Liste aktualisieren
  (`FilePanelWidget::refresh()`).
- Sind keine Dateien markiert: kurzer Hinweis „Keine Datei markiert",
  nichts weiter tun (User-Entscheid 2026-12-28).
- Busy-Cursor während des Löschvorgangs (Querschnitt roadmap.md).

## AG5 — Verschieben markierter Bilddateien
- Auslöser: **Strg+V** (Verschiebetaste) oder Verschiebe-Button in der
  Menüleiste des Bilddateifensters.
- **Dialogfenster zur Wahl des Zielordners** (QFileDialog im
  Directory-Modus); im Dialog kann per **rechter Maustaste** (Kontextmenü)
  ein **neues Verzeichnis angelegt** werden.
- Nach Auswahl des Zielverzeichnisses: markierte Dateien via
  `QFile::rename` dorthin verschieben (nicht kopieren), Liste aktualisieren.
- Sind keine Dateien markiert: kurzer Hinweis, nichts weiter tun
  (User-Entscheid 2026-12-28).
- Busy-Cursor während des Verschiebevorgangs.
- Shortcut **Strg+V** in der Shortcut-Tabelle `README.md` pflegen.

## AG6 — Tests & Doku
- Unit-Tests (Qt Test, tech-stack.md „Test und Validierung"):
  Markierung toggeln (Strg+Klick / Strg+M), Löschen mit/ohne Markierung,
  Verschieben in Zielordner, Liste nach Operation aktualisiert.
- README-Kurzanleitung + Shortcut-Tabelle aktualisieren (Kernprinzip 6 /
  roadmap Querschnitt).
- `CLASS-DIAGRAM.md` aktualisieren.
- Übersetzungen (de/en) für neue UI-Texte (Rückfrage, Hinweise).
