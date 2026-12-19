# Requirements — Phase 7 (Release 0.7.0): Pixelanzeige (Messen)

Datum: 2026-12-18
Branch: `feature/2026-12-18-phase7-pixelanzeige` (Vorschlag)

## Scope

Overlay-Funktion „Pixelanzeige“: Beim Überfahren des Bildes mit dem Mauszeiger
werden die Farbwerte des Bildpunkts unter dem Cursor angezeigt.

## Anforderungen

- **Werte:** R, G, B **relativ (0,000–1,000)**, **3 Nachkommastellen**, aus dem
  aktuell angezeigten Bild (16-Bit-Pipeline, Wert / 65535). Bei Graustufen
  R = G = B = Mono-Wert.
- **Position der Anzeige:** **rechts in der Ecke der Werkzeugleiste**
  (rechtes Label der unteren Werkzeugleiste), **übereinander in drei Zeilen**
  (R/G/B je eigene Zeile, User-Entscheid 2026-12-18), Schriftgröße **8 pt**
  (User-Entscheid 2026-12-18), z. B. „R 0,123\nG 0,456\nB 0,789“.
  Außerhalb des Bildes: keine Anzeige (Label leer).
- **Maus → Bildpixel:** Widget-Koordinaten / m_scale (Zoom), inkl.
  Scroll-Offset; funktioniert bei Letterbox/Pillarbox und gezoomtem Bild.
- **An/aus:** Checkbox **„Pixel“** in **Einstellungen → Overlay → Sektion
  „Messen“** (User-Entscheid 2026-12-18: Benennung „Pixel“, Default **an**),
  persistiert via QSettings (`overlay/pixelValuesVisible`). Zusätzlich Shortcut
  **Strg+P** (User-Entscheid 2026-12-18; zuvor Strg+M — Strg+P war mit Einpassen
  belegt, Einpassen wechselt auf Strg+L).
- **Reine Anzeige:** kein Dirty-Flag, keine Manipulation (mission.md
  Kernprinzipien 1–2); Autostretch-Werte werden mit angezeigt (angezeigtes Bild).

## Entscheidungen (User-Entscheid 2026-12-18)

- Default aus; Shortcut Strg+M; Graustufen R=G=B; Anzeige rechts in der
  Werkzeugleiste.
- User-Entscheid 2026-12-18 (nachträglich): Shortcut **Strg+P** statt Strg+M
  (Strg+P war mit Einpassen/Letterbox-Pillarbox belegt; Einpassen wechselt auf
  **Strg+L**); Anzeige **übereinander in drei Zeilen**, Schriftgröße **8 pt**.
- User-Entscheid 2026-12-18 (nachträglich): Checkbox-Benennung **„Pixel“**
  statt „an/aus“, Default **an** statt aus (QSettings-Default für
  `overlay/pixelValuesVisible` = true).
- Historischer Vermerk (User-Entscheid 2026-12-18): Phase 7 = Pixelanzeige
  ist neu eingeführt; siehe `../roadmap.md` für die aktuelle Phasenstruktur.
