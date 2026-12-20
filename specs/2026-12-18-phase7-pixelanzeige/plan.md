# Plan — Phase 7 (Release 0.7.0): Pixelanzeige (Messen)

Datum: 2026-12-18
Branch: `feature/2026-12-18-phase7-pixelanzeige` (Vorschlag; Anlage nach Freigabe)

Referenzen: `../mission.md` (Overlays sind reine Anzeige — kein Dirty-Flag,
Kernprinzipien 1–2), `../roadmap.md` (Phase 7 + Querschnitt), `../tech-stack.md`.

## AG1 — Pixelwert-Ermittlung unter dem Mauszeiger

- `ImageView` hat bereits `setMouseTracking(true)`; in `mouseMoveEvent` die
  Widget-Position auf Bildkoordinaten abbilden: `bild = widgetPos / m_scale`
  (inkl. Zoom); Grenzen gegen Bildgröße clampen; außerhalb des Bildes → kein Wert.
- Pixelwert aus `ImageDocument::image()` lesen (RGBX64/Grayscale16, 16-Bit-
  Pipeline), Kanäle / 65535.0 → relativ 0,0–1,0.
- Signal `pixelHovered(QPoint imagePos, double r, double g, double b)` an
  MainWindow; bei Graustufen r=g=b=Mono-Wert.

## AG2 — Anzeige in der Werkzeugleiste (rechts)

- `QLabel` rechtsbündig in der unteren Werkzeugleiste (`setupToolBar`),
  **übereinander in drei Zeilen** (User-Entscheid 2026-12-18), Schrift **8 pt**
  (User-Entscheid 2026-12-18), z. B. „R 0,123\nG 0,456\nB 0,789“ —
  **3 Nachkommastellen** (`QString::number(v,'f',3)`).
  Außerhalb des Bildes / wenn aus: Label leer bzw. versteckt.

## AG3 — An/aus: Menü + Shortcut + Persistenz

- Checkbox **„Pixel“** (Default **an**, User-Entscheid 2026-12-18) in
  **Einstellungen → Overlay → Sektion „Messen“** (zentrierte Kurzüberschrift +
  Separator gemäß Querschnitt „Darstellung im Menü Einstellungen“), persistiert
  (`overlay/pixelValuesVisible`, QSettings).
- Shortcut **Strg+P** zum Umschalten (User-Entscheid 2026-12-18; zuvor Strg+M —
  Entscheid 2026-12-18: Strg+P an Pixelanzeige, Einpassen auf Strg+L),
  in README-Shortcut-Tabelle eintragen.
- Reine Anzeige: kein Dirty-Flag, keine Manipulation.

## AG4 — Tests und Doku

- Unit-Tests: Pixel-Mapping bei Zoom/Scroll/Pan, 3 Nachkommastellen,
  Graustufen (R=G=B), außerhalb Bild → leer, Checkbox persistiert, Strg+P toggelt.
- `CLASS-DIAGRAM.md`, `README.md` (Kurzanleitung + Shortcut-Tabelle), `CHANGELOG.md`.
- Version auf 0.7.0 (CMakeLists.txt) bei Umsetzung.
