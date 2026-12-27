# Plan — Phase 11: Manipulationshistorie (Aufgabengruppen)

Referenzen: mission.md Kernprinzip 7, roadmap.md Phase 11, tech-stack.md
(Architektur/Schnittstellen, Test). AGs vor Umsetzung mit User abstimmen.

## AG1 — Datenmodell: abgeleitete Klasse + History-Eintrag
- Neue Klasse (z. B. `OriginalDocument : public ImageDocument`) in
  `src/ImageDocument.h` / eigener Header: Originalbild + `QList<Manipulation>`.
- `Manipulation` = Klassifikation (erweiterbares Enum/Registry: **alle**
  bildmanipulierenden Funktionen — bereits umgesetzte (MTF) und zukünftige
  (Sättigung, Crop, Rotation, Spiegeln, Pixelmathematik, Curves, GHS,
  Arc-Sinus), User-Entscheid 2026-12-27) + serialisierbare Parameter +
  evtl. Kanalmaske.
- `MainWindow::m_original` wechselt von `std::unique_ptr<ImageDocument>` auf
  `std::unique_ptr<OriginalDocument>`.
- `CLASS-DIAGRAM.md` aktualisieren (Querschnitt roadmap.md).

## AG2 — History aufzeichnen
- Jeder bestätigte Manipulationsabschluss („OK"/„Anwenden" in Funktionsfenstern,
  heute: MTF `applyIterativeStretch`/OK-Pfad in `MainWindow.cpp`) hängt
  einen Eintrag an `m_original->history()` an und setzt Dirty-Flag wie bisher.
- `openFile()`: History löschen (neues Bild).
- Autostretch: kein History-Eintrag (Kernprinzip 2).

## AG3 — Deterministisches Replay
- Replay-Funktion: Originalbild + History sequentiell anwenden (inkl.
  derselben 16-Bit-Quantisierung pro Schritt wie der Live-Pfad) → `m_current`.
- Unit-Tests (Qt Test, tech-stack.md „Test und Validierung"): Replay nach
  MTF-OK == Live-Ergebnis (Pixelvergleich); History-Truncation nach „Anwenden".

## AG4 — Anzeige während Manipulation: m_Process
- Während eines Funktionsfensters (MTF) zeigt das Bild-Fenster `m_Process`
  (Vorschau), nicht `m_current` — Umstellung von `ImageView::setDocument`
  bzw. `refreshView()` (heute: Preview landet in `m_current`, siehe
  `MainWindow.cpp` `applyManualStretch`/`refreshView`).
- Nach „OK"/„Anwenden": `m_current` = Replay-Ergebnis (AG3), History-Eintrag
  (AG2). Nach „Abbrechen": `m_current` unverändert.

## AG5 — UI: Funktionen → „Historie"
- Menü „Funktionen", erster Eintrag „Historie" (neuer Dialog, nicht-modal
  wie MTF-Fenster wo sinnvoll).
- Chronologische Liste (Typ + Parameter); Auswahl + **„Anwenden"** →
  Replay bis gewähltem Stand, jüngere Historie löschen; **„Schließen"** → zu.
- README-Kurzanleitung aktualisieren (Kernprinzip 6 / roadmap Querschnitt).

## AG6 — Tests & Doku
- Unit-Tests: History anlegen/löschen, Replay-Determinismus, Truncation,
  Autostretch nicht in History.
- `CLASS-DIAGRAM.md`, tech-stack.md Modulzuordnung (neue Klasse), README.
