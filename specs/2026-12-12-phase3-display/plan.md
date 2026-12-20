# Plan — Phase 3 (Release 0.3.0): Anzeige

Datum: 2026-12-12
Branch: `feature/2026-12-12-phase3-display`

Aufgabengruppen in Umsetzungsreihenfolge. Referenzen: `../mission.md`,
`../roadmap.md` (Phase 3 + Querschnitt), `../tech-stack.md` (inkl. §
Architektur mit Schnittstellen und Modulzuordnung), sowie
`requirements.md` und `validation.md` in diesem Verzeichnis. Baut auf
Phase 2 auf (`../2026-12-11-phase2-load-save/`).

## Voraussetzung

Phase 2 ist abgeschlossen (alle Formate les-/schreibbar, Arbeitsverzeichnis,
Rückfragen, Menüs Speichern). Phase 1 lieferte GUI-Grundgerüst und lineare
Anzeige in `src/ImageView.*`. Phase 3 ersetzt die lineare Anzeige durch die
skalierende Anzeige.

## AG1 — Gleichachsige Skalierung an die Fenstergröße

- `ImageView` skaliert das Bild gleichachsig auf die aktuelle Fenstergröße
  (`Qt::KeepAspectRatio`, kein Seitenverhältnis 1:1 erzwingen, keine
  Verzerrung).
- Größenänderung des Fensters skaliert das Bild neu (paintEvent /
  resizeEvent).

## AG2 — Zentrierung und Scrollbalken bei nicht passendem Bild

- Der Bildanzeigebereich (`ImageView`) wird in einem `QScrollArea`-Container
  mit zentrierter Ausrichtung (`Qt::AlignCenter`) geführt.
- Passt das Bild nicht in das Anzeigefenster, wird es in der Achse, in der
  es nicht hineinpasst, zentriert dargestellt und in dieser Achse ein
  Scrollbalken angezeigt (beim Einlesen und nach jedem Zoom-/Resize-Schritt
  erneut auswerten).
- Scrollbalken erscheinen nur an den Achsen mit Überstand (horizontal
  und/oder vertikal), nie an einer passenden Achse.

## AG3 — Fenstergröße beim Öffnen

- Öffnen aus dem Programm heraus: Skalierung auf die aktuelle Fenstergröße.
- Öffnen über Dateizuordnung (Programm nicht geöffnet): Fenstergröße gemäß
  Querschnitt vorbelegen (Start-Default 80 % Bildschirm, gemerkte Größe
  nach Neustart — Querschnitt aus Phase 1/2 wiederverwenden) und Bild darauf
  skalieren. Unterscheidung über CLI-Parameter in `src/main.cpp`.

## AG4 — Letterbox / Pillarbox

- Einpassen wahlweise als Letterbox (Default) oder Pillarbox; in Phase 3
  provisorisch per Tastaturkurzbefehl umschaltbar (Menü-Einstellung folgt
  in Phase 9). Letterbox: freie Flächen oben/unten; Pillarbox: freie
  Flächen links/rechts.

## AG5 — Zoom

- Stufenloses Zoomen über das Mausrad (wheelEvent).
- Hineinzoomen durch Ziehen eines Auswahlfensters mit der **linken Maustaste
  + Strg** (Zug von links nach rechts; Änderung 2026-12-16): das
  Auswahlfenster wird auf die Anzeigefenstergröße gezoomt (Anforderung
  präzisiert 2026-12-12).
- Reset per **linker Maustaste + Strg** (Zug von rechts nach links; Änderung
  2026-12-16): zurück auf die an die Fenstergröße skalierte Gesamtansicht.
- Nach jedem Zoom-Schritt prüfen, ob das Bild noch in das Anzeigefenster
  passt; falls nicht, Scrollbalken an den betreffenden Achsen anzeigen
  und das Bild dort zentriert halten (AG2).

## AG6 — Kanalwahl RGB / R / G / B

- Anzeige-Modus RGB (Default) plus wahlweise Anzeige der Einzelkanäle Rot,
  Grün, Blau; in Phase 3 provisorisch per Tastaturkurzbefehl umschaltbar
  (Menü/Werkzeugleiste folgen in Phase 9).
- Umsetzung als reine Anzeigeoperation in `ImageView` (Kanalextraktion aus
  dem `ImageDocument`); verändert das Dokument nicht, setzt kein
  Dirty-Flag (mission.md Kernprinzipien 1–2: nur explizites Speichern macht
  Änderungen wirksam; Anzeige allein ist keine Manipulation).

## AG7 — Doku (Kurzanleitung, Klassendiagramm) und Tests

- Kurzanleitung in `README.md` pflegen: Bedienung Phase 3 (Mausrad-Zoom,
  Auswahlfenster-Zoom/Reset mit linker Maustaste, Shortcuts `1`–`4` und `P`)
  — verständlich kurz, immer aktuell halten (Querschnitt, `../roadmap.md`).
- `CLASS-DIAGRAM.md` im Projekt-Root aktualisieren (Phase-3-Klassen:
  `ImageView` mit Zoom/Kanalwahl, `QScrollArea`-Container in `MainWindow`).


- Unit-Tests (Qt Test, `tests/`, CTest) für Skalierungsgeometrie
  (Seitenverhältnis bleibt erhalten), Letterbox-/Pillarbox-Berechnung,
  Zoom-Faktor, Zoom per Auswahlfenster und Reset, Zentrierung bei
  nicht passendem Bild (Achsen-Erkennung, Scrollbalken-Sichtbarkeit) sowie
  Kanalextraktion.
- Manuelle Endprüfung gemäß `validation.md`.
