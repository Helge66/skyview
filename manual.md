# Handbuch — skyview

Dieses Handbuch beschreibt die **aktuelle Version von skyview: 0.14.0**
(Version = abgeschlossene Phase, siehe `specs/tech-stack.md` „Versionierung";
 beim Abschluss einer jeden Phase wird diese Versionsnummer hier angepasst).
Änderungen an Funktionen und Bedienung werden mit der Programmversionsnummer
im `CHANGELOG.md` dokumentiert (nicht in diesem Dokument).

## Allgemein

**skyview** ist ein Bilddatei-Viewer zur vorwiegend Darstellung von
Astronomiebilddateien. Umsetzung in C/C++ mit nativer Qt6-GUI,
plattformübergreifend für **Linux, Windows und macOS**.

- **Dateiformate:** FIT, XISF, HEIF, TIFF, JPG, PNG, BMP, ARW (Einlesen und
  Speichern; FITS über cfitsio, TIFF über libtiff, HEIF über libheif, ARW über
  libraw, JPG/PNG/BMP über Qt, XISF mit eigenem Parser).
- **Randbedingungen:** Standardmonitore 12–50 Zoll; Auflösungen Full HD,
  WQHD, 4K UHD, 8K UHD.
- **Interne Verarbeitung:** 16-Bit-Pipeline; im **HQ Mode** werden
  >16-Bit-Quellen (FITS BITPIX 32/64/−32/−64, XISF UInt32/Float, TIFF
  32 Bit Float) verlustfrei als Float geladen, bearbeitet und gespeichert.
- **Lizenz:** GNU General Public License v3 — siehe `LICENSE`.

## Oberfläche

- **Menüleiste oben:** Datei (Öffnen, Speichern, Speichern unter, Beenden),
  Funktionen (Transformation, Historie), Einstellungen (Allgemein, Overlay),
  Hilfe (**Handbuch**, Über skyview).
- **Bildanzeige zentral:** schwarzer Bildbereich; Letterbox/Pillarbox-Ränder
  in Systemfarbe.
- **Werkzeugleiste unten:** Toggle-Buttons Autostretch (A), Histogramm (H),
  Clipping (●), Sterne-Detection (★), Bilddatei-Fenster (📁); zentriert
  Bildwechsel **<** **>**; Werkzeugmenü; Anzeige-Kurzinfo (HQ-Status,
  Auflösung, Pixelformat); Pixelanzeige rechts.
- **Histogramm-Leiste** (optional) zwischen Bildanzeige und Werkzeugleiste.
- **Bilddatei-Fenster** (optional, rechts): Liste der Bilddateien des
  Arbeitsverzeichnisses mit eigener Menüleiste (Arbeitsverzeichnis wählen /
  Verschieben / Löschen), Markieren per Strg+Klick / Strg+Ziehen / Strg+M,
  Kontextmenü per rechter Maustaste.

## Funktionen

- **Bild öffnen/speichern:** Datei → Öffnen… (Strg+O), Speichern (Strg+S),
  Speichern unter… (Strg+Alt+S); nichts wird ohne Rückfrage überschrieben.
- **Bildwechsel im Arbeitsverzeichnis:** Buttons **<** **>** oder **←**/**→**
  mit Wrap-Around; Klick in der Bilddateiliste lädt die Datei.
- **Zoom/Pan:** Mausrad zoomt stufenlos (Zoom-Prozentanzeige 1 s zentral);
  **Strg + linke Maustaste** zieht ein Auswahlfenster (Hineinzoomen),
  von rechts nach links setzt zurück; bei gezoomtem Bild verschiebt die linke
  Maustaste den Ausschnitt.
- **Einpassen:** Letterbox (Default) / Pillarbox per **Strg+L**.
- **Farbkanäle:** RGB/Rot/Grün/Blau per **Strg+1–4**.
- **Stretch:** Funktionen → Transformation → Histogrammtransformation
  (MTF-Fenster mit Schwarzpunkt/Mitteltöne/Weißpunkt, Live-Vorschau,
  „Anwenden"/OK/Abbrechen); Autostretch (Strg+A) schaltet die automatische
  Histogramm-Transformation an/aus. Beim Beenden mit **OK** werden nicht
  angewendete Schieberegler-Änderungen (seit letztem „Anwenden"/OK) per
  Rückfrage angeboten („Änderung anwenden?") — auch wenn vorher nie „Anwenden"
  gedrückt wurde.
- **Overlays:** Histogramm-Leiste (Strg+H, inkl. 16Bit/Kammfilter/
  Helligkeitsstufen), Clipping (Strg+C), Pixelanzeige/Messen (Strg+P),
  Sterne-Detection (Strg+Shift+S).
- **Bilddatei-Fenster** (Strg+F): Dateien markieren (Strg + linke Maustaste,
  Strg+Ziehen, Strg+M am Marker, Pfeiltasten ↑/↓), markierte Dateien löschen
  (Entf, mit Rückfrage) oder verschieben (Strg+V, Zielordner-Dialog);
  Kontextmenü per rechter Maustaste (Alle markieren / Alle entmarkieren /
  Löschen… / Verschieben…).
- **Historie:** Funktionen → Historie zeigt die Manipulationshistorie des
  Bildes.
- **Hilfe:** Handbuch (dieses Dokument, gerendert) und Über skyview (Version,
  Lizenz).

## Einstellungen

- **Allgemein:** Sprache (Deutsch/Englisch, Default Systemsprache),
  Bilddatei-Fenster (anzeigen, Breite), **Stretch** (Autostretch „auto"
  an/aus Strg+A, „Link" verkettet an/aus), **Debayer** („debayer" an/aus mit
  Strg+B, Pattern [Auto, RGGB, BGGR, GBRG, GRBG], Algorithmus
  [RCD (Default), VNG4, AMAZE, AHD, DCB, HPHD, IGV, LMMSE, Fast Debayer],
  Rückfrage-Checkbox ob debayert werden soll), Werkzeugleiste (einzelne
  Buttons ein-/ausblenden), HQ Mode (an/aus).
- **Overlay:** Histogramm (sichtbar Strg+H, log, 16Bit, Kammfilter,
  Helligkeitsstufen, Höhe), Clipping (sichtbar Strg+C, Schwarz-/Weißpunkt),
  Messen/Pixelanzeige (Strg+P), Sternanalyse (Strg+Shift+S).

## Shortcut-Tabelle

Zentrale Liste aller Shortcutkeys (globale Shortcut-Regel siehe
`specs/roadmap.md` Querschnitt):

| Funktion | Taste |
|---|---|
| Farbkanal RGB | Strg+1 |
| Farbkanal Rot | Strg+2 |
| Farbkanal Grün | Strg+3 |
| Farbkanal Blau | Strg+4 |
| Letterbox/Pillarbox umschalten | Strg+L |
| Datei → Öffnen | Strg+O |
| Datei → Speichern | Strg+S |
| Datei → Speichern unter | Strg+Alt+S |
| Autostretch an/aus | Strg+A |
| Histogramm an/aus | Strg+H |
| Clipping-Overlay an/aus | Strg+C |
| Sterne-Detection an/aus | Strg+Shift+S |
| Pixelanzeige (Messen) an/aus | Strg+P |
| Bilddatei-Fenster an/aus | Strg+F |
| Vorheriges Bild im Arbeitsverzeichnis | ← (Pfeiltaste links) |
| Nächstes Bild im Arbeitsverzeichnis | → (Pfeiltaste rechts) |
| Bilddatei in Liste markieren/demarkieren | Strg + linke Maustaste |
| Dateiname unter dem Marker markieren/demarkieren | Strg+M |
| Markierte Bilddateien löschen | Entf (Löschtaste) |
| Markierte Bilddateien verschieben | Strg+V |
| Debayer an/aus (Bayer-Rohbild entmosaikieren) | Strg+B |

**Debayer (Phase 15):** Beim Einlesen wird anhand Dateityp und Metadaten
erkannt, ob ein Bild debayer-fähig ist (Mono-Rohdaten mit Bayer-Muster, z. B.
FITS/XISF mit `BAYERPAT`, TIFF mit CFA). Debayering ist ein **fundamentaler
Eingriff auf die Bilddaten** und erfolgt beim **Einlesen auf das Original
(`m_original`)**: Debayer aktiv → debayertes Bild gespeichert, sonst Rohbild;
kein Eintrag in der Änderungshistorie. Der Toolbar-Toggle **B** (Strg+B) lädt
die **Bilddatei mit neuer Debayer-Vorgabe neu ein** — bei Manipulationen zuvor
Rückfrage auf Verwerfen aller Änderungen; während einer laufenden Manipulation
gesperrt; ausgegraut, wenn das Bild bereits RGB ist. Pattern (Auto/ manuell),
Algorithmus und Rückfrage-Checkbox („Nein" gilt nur für dieses Bild) unter
Einstellungen → Allgemein → Debayer. Debayer ist **keine Manipulation**: kein
Dirty-Flag, keine Speicher-Rückfrage beim Bildwechsel. **Toggle-Reihenfolge in
der Werkzeugleiste:** Autostretch, Debayer, Histogramm, Clipping, Star
Detection, DateinamenMenü (alle gleiche Größe).

Unter **Einstellungen** tragen nur die Sektions-Zeilen einen Shortcut — als
grauer Hinweis inline rechts direkt hinter der Funktions-Checkbox sichtbar.
Shortcutkeys sind fest im Programm vorgegeben.
