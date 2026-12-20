# Requirements — Phase 5 (Release 0.5.0): Histogramm-Komponente

Datum: 2026-12-13
Branch: `feature/2026-12-13-phase5-histogram`

## Scope

Umsetzung der **Phase 5 (Release 0.5.0)** aus `../roadmap.md`: eine
wiederverwendbare Histogramm-Komponente und deren erste Einbindung in das
MTF-Funktionsfenster (Phase 4). Das halbtransparente Overlay im Hauptfenster
bleibt **Phase 6** (Analyse-Overlays) — Phase 5 liefert nur die Komponente
inkl. Overlay-fähigem Zeichenmodus.

## Entscheidungen (festgelegt 2026-12-13, Product Owner)

- **256 Bins** (Default), 16-Bit-Werte per `>>8` aggregiert (obere 8 Bit) — konsistent.
  **Addendum 2026-12-18 (Phase 5 wiedereröffnet):** zusätzlich wählbar
  **65536 Bins** (16-Bit-Histogramm, 1 Bin pro 16-Bit-Wert) per Checkbox
  „16Bit" unter Einstellungen → Overlay → Histogramm (Default aus);
  gilt für Histogramm-Leiste (Phase 6) und MTF-Funktionsfenster.
  Beim Zeichnen wird auf die **Pixelbreite des Widgets gepoolt** (Summen-Pooling
  pro Pixelspalte, 2026-12-18), damit 65536 Bins nicht als Fläche degenerieren.
  zur 8-Bit-Darstellung (`../tech-stack.md` § Architektur, Histogramm).
- **Nichtlinear = log10-Y-Achse** (Anzahl pro Stufe log10-skaliert, 0-Werte
  als kleinster darstellbarer Wert) — für dunkle Bilder.
- **Histogramm-Quelle im MTF-Fenster:** aktuell dargestelltes (Preview-)Bild,
  **komplettes Bild** (unabhängig vom Zoom), plus MTF-Streckkurve der
  eingestellten s/m/h-Parameter mit **Markierungslinien bei s und h**, live
  mit den Schiebereglern (Debounce gemäß Querschnitt).
- **Darstellung:** Liniengraph (keine Balken). **Hover:** Tooltip am Mauszeiger
  zeigt an der X-Position der Maus den Y-Wert (Anzahl Bildpunkte der gepoolten
  Monitorpixel-Spalte, 2026-12-18 — auch bei log10-Skala) der angezeigten Kanäle.
- **Kanalwahl:** Farbbild als **RGB — jede Farbe (R, G, B) als eigener
  Linengraph in Kanal-Farbe, überlagert** — oder einzeln R / G / B
  (Luminanz-Summendarstellung entfällt). Die Kanalwahl erfolgt über die
  **Farb-Checkboxen R/G/B** im MTF-Fenster (eine Steuerung für Histogramm-Anzeige
  und MTF-Anwendung — keine separate Combo). **Bei Monobildern (Graustufen)
  keine Kanalwahl** — die Buttons bleiben leer/deaktiviert.
- **Skalierung im MTF-Fenster:** linear/log10 umschaltbar, **Default linear**.
- **Größe im MTF-Fenster:** Höhe des Histogramms = **1,5 × sizeHint**
  des Widgets (50 % größer als die automatische Komponentengröße).
- **Feinabstimmung pro Regler (Semantik 2026-12-13):** Checkbox links neben jedem
  s/m/h-Schieberegler. Angehakt: Schieberegler bleibt an seiner Position, wird
  aber auf Basis eines festen Fensters interpretiert — **s: 0–0,1, m: 0,4–0,6,
  h: 0,9–1,0**; abgehakt: Basis **0–1**. Der Wert erscheint wie gehabt im
  Editierfeld. Umschaltbar während der aktuellen Stretch-Sitzung (solange nicht
  angewendet); beim Anwenden („Anwenden"/„OK") wird die aktuelle
  Schieberegler-Einstellung angewendet.
- **Kanalweise MTF (Farbbilder):** Drei Farb-Checkboxen R/G/B im MTF-Fenster wählen,
  auf welchen Kanal die aktuelle Histogrammtransformation angewendet wird
  (mehrere gleichzeitig, Voreinstellung alle drei); gemeinsamer Parametersatz
  s/m/h (konzept `../../konzepte/MTF-Transformation.md` §5). Die Buttons steuern
  zugleich die Histogramm-Anzeige: **ausgewählte Kanäle** als Linie in voller
  Kanal-Farbe, **abgewählte Kanäle dunkler** (nicht ausgeblendet). Autostretch:
  **verkettet/ungekettet** über „Linked" im Menü Einstellungen (Default **aus =
  ungerkettet** pro Kanal mit eigenen
  sigma-/zielhelligkeits-basierten Parametern; siehe
  `../../konzepte/MTF-Transformation.md` §6). Gilt nur für Autostretch.

## Kontext

- Übergeordnete Ziele und Kernprinzipien siehe `../mission.md` (insb.
  Kernprinzip 2 „Autostretch ist keine Manipulation" — das Histogramm im
  MTF-Fenster zeigt das Preview-Bild, unabhängig vom Dirty-Flag).
- 16-Bit-Pipeline aus Phase 4 (`../tech-stack.md`,
  `../2026-12-13-phase4-stretch-mtf/requirements.md`): `ImageDocument` hält
  `Format_RGBX64`/`Format_Grayscale16`.
- Querschnitt (`../roadmap.md`): Debounce bei Regler-/Eingabefeldern
  (~300 ms, Busy-Cursor währenddessen) gilt auch hier; Busy-Cursor für alle
  Aktivitäten inkl. Unterfenster; Sprachunterstützung Deutsch/Englisch für
  alle neuen UI-Texte; Fehlerbehandlung als bestätigungspflichtiger
  Klartext-Dialog mit Funktionsangabe.
- Die Komponente muss als eigenes Widget gekapselt sein, damit sie in Phase 6
  als Overlay im Hauptfenster und später in weiteren Fenstern einbindbar ist
  (`../tech-stack.md` § Architektur).
