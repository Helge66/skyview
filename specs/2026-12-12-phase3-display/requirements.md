# Requirements — Phase 3 (Release 0.3.0): Anzeige

Datum: 2026-12-12
Branch: `feature/2026-12-12-phase3-display`

## Kontext

Dieses Feature setzt **Phase 3 „Anzeige"** aus `../roadmap.md` um und baut
auf **Phase 2** (`../2026-12-11-phase2-load-save/`) auf: Alle Formate lassen
sich einlesen und speichern, die Arbeitsverzeichnis-Logik und die
Rückfragen (ungespeicherte Manipulationen, Überschreiben) sind verdrahtet,
die Schnittstellen `IImageLoader`/`IImageWriter`/`ImageDocument` inkl.
Dirty-Flag-Schnittstelle sind vorhanden (siehe `../tech-stack.md` §
Architektur). Phase 1 lieferte das GUI-Grundgerüst und die lineare Anzeige
(`../2026-12-03-phase1-fits-gui/`).

Übergeordnete Ziele und Kernprinzipien siehe `../mission.md`; technische
Rahmenbedingungen (C/C++, native Qt-GUI, plattformübergreifend Linux/Windows/
macOS, modularer schlanker Stack, Unit-Tests via Qt Test/CTest lokal + CI)
siehe `../tech-stack.md`.

## Scope (Umfang)

**In Scope** (`../roadmap.md` Phase 3):

1. Skalierung an die Bildschirm-Fenstergröße, gleichachsig (keine
   Verzerrung).
2. Beim Öffnen aus dem Programm heraus wird das Bild auf die aktuelle
   Fenstergröße skaliert; beim Öffnen über die Dateizuordnung (Programm
   nicht geöffnet) auf die vorgegebene Fenstergröße (Querschnitt:
   Start-Default 80 % der Bildschirmbreite und -höhe, zuletzt gemerkte
   Größe nach Neustart).
3. Einpassen wahlweise als Letterbox (Default) oder Pillarbox
   (Einstellung).
4. Zoom: stufenlos über das Mausrad; Hineinzoomen durch Ziehen eines
   Auswahlfensters mit der linken Maustaste (Zug von links nach rechts —
   das Auswahlfenster wird auf die Anzeigefenstergröße gezoomt); Reset durch
   linke Maustaste mit Zug von rechts nach links (Klarstellung 2026-12-12:
   Zoom/Reset erfolgen über das Auswahlfenster mit der linken Maustaste,
   nicht mauszeiger-zentriert).
5. RGB-Anzeige plus wahlweise Anzeige der Einzelkanäle Rot, Grün und Blau.
6. Passt ein Bild nicht in das Anzeigefenster, wird es in der Achse, in der
   es nicht hineinpasst, zentriert dargestellt und in dieser Achse ein
   Scrollbalken angezeigt (Ergänzung 2026-12-12, siehe `../roadmap.md`
   Phase 3).
7. Passt das gezoomte Bild nicht in das Anzeigefenster, werden an den
   Achsen, in denen es nicht hineinpasst, Scrollbalken angezeigt
   (Ergänzung 2026-12-12).

**Out of Scope:**

- Stretch-Funktionen (Phase 4), Sättigung (Phase 10), Histogramm (Phase 5),
  Platesolve/Tilt (Phase 15/13), Synchronbetrieb (Phase 8), finale
  Menü-/Werkzeugleisten-Verdrahtung (Phase 9).
- Autostretch als Funktion selbst (Phase 4); Phase 3 liefert nur die
  skalierbare Anzeige, auf der es später arbeitet.

## Entscheidungen

- Skalierung und Einpassen (Letterbox/Pillarbox) erfolgen in `ImageView`
  (Bildanzeigebereich, siehe `../tech-stack.md` § Modulzuordnung) per
  `QImage::scaled` mit `Qt::KeepAspectRatio`; Default ist Letterbox,
  Pillarbox ist als Einstellung umschaltbar. Da das Einstellungen-Menü erst
  in Phase 9 verdrahtet wird, ist die Umschaltung in Phase 3 provisorisch
  per Tastaturkurzbefehl bedienbar (User-Entscheid 2026-12-12).
- Zoom-Zustand (Skalierungsfaktor, Ausschnitt) wird in `ImageView`
  gehalten und auf das skalierte Basisbild angewendet; Reset (linke
  Maustaste, Zug von rechts nach links) stellt den „auf Fenstergröße
  eingepassten" Zustand wieder her. Zoom per Mausrad ist stufenlos, Zoom per
  Auswahlfenster (linke Maustaste, links nach rechts) zoomt das Auswahlfenster
  auf die Anzeigefenstergröße.
- Scrollbalken: Der Bildanzeigebereich (`ImageView`) liegt in einem
  `QScrollArea`-Container mit zentrierter Ausrichtung (`Qt::AlignCenter`);
  Scrollbalken erscheinen automatisch nur an den Achsen, in denen das
  angezeigte Bild nicht in das Anzeigefenster passt (horizontal und/oder
  vertikal), und das Bild wird in der nicht passenden Achse zentriert.
- Kanalwahl (RGB / R / G / B) ist in Phase 3 provisorisch per
  Tastaturkurzbefehl auslösbar (User-Entscheid 2026-12-12); die dauerhafte
  Verdrahtung in Menü/Werkzeugleiste folgt in Phase 9.
- Kanalwahl (RGB / R / G / B) wird als Anzeige-Modus in `ImageView`
  umgesetzt (Extraktion des jeweiligen Kanals aus dem `ImageDocument`),
  ohne das Dokument zu verändern (keine Manipulation, kein Dirty-Flag —
  analog mission.md Kernprinzip 2 für reine Anzeigeoperationen).
- Öffnen über Dateizuordnung vs. aus dem Programm: Unterscheidung über
  CLI-Parameter beim Programmstart (`src/main.cpp`), Fenstergröße gemäß
  Querschnitt vorbelegen.

## Busy-Cursor (umgesetzt 2026-12-12)

Während automatisischer Aktivitäten (Lesen, Schreiben, Prozessieren etc.),
in denen der Anwender das Programm nicht bedienen kann, soll der Mauszeiger
anzeigen, dass das Programm beschäftigt ist (Querschnitt, `../roadmap.md`,
`../tech-stack.md` „Grafische Oberfläche"). Umsetzung z. B. über
`QGuiApplication::setOverrideCursor(Qt::WaitCursor)` um die jeweilige
Aktivität. Umsetzung: RAII-Guard `BusyCursor` in `src/MainWindow.cpp` —
`setOverrideCursor(Qt::WaitCursor)` um `ImageIO::load` (`openFile`) und
`ImageIO::save` (`saveTo`), `restoreOverrideCursor()` im Destruktor (auch bei
Fehlern sichergestellt). Test: `tst_mainwindow::busyCursorRestoredAfterLoad`.

## Verlustfreiheit (Prüfung, keine Implementierung)

Anforderung (mission.md Kernprinzip 5, Querschnitt `../roadmap.md`): In der
Kette Einlesen → Bearbeiten → Ausgeben/Speichern kein Verlust von
Auflösung/Qualität; Ausnahme nur die Monitor-Anzeige.

**Prüfergebnis Stand 2026-12-12:** Auflösung verlustfrei — kein `scaled()`
im gesamten Loader/Writer-Pfad (`src/*Loader.cpp`, `src/*Writer.cpp`),
volle Bildgröße bleibt erhalten. Qualität: FIT/XISF/TIFF/PNG/BMP verlustfrei.

**Offener Punkt — umgesetzt 2026-12-12:** JPG/HEIF wurden mit
Bibliothek-Default-Qualität geschrieben. Jetzt: `QtImageWriter` setzt
`setQuality(100)` (JPG Qualität 100, PNG/BMP bleiben verlustfrei),
`HeifWriter` kodiert verlustfrei (`heif_encoder_set_lossless(1)`,
Fallback `heif_encoder_set_lossy_quality(100)`). Test: `tst_imageio::jpgSavedAtMaxQuality`.

## Plattform-Theme & Color Scheme

Die Anwendung übernimmt Themes/Stil und Color Scheme des Users der jeweiligen
Plattform (Linux (Ubuntu etc.), Windows, macOS) über das Qt-Standardverhalten
(Querschnitt, `../roadmap.md` und `../tech-stack.md` „Grafische
Oberfläche"). **Prüfung Stand 2026-12-12:** bereits umgesetzt — im Code
kein `setStyle`/Stylesheet, nur der Bildanzeigebereich (`ImageView`) ist
intentional schwarz; Menüs/Dialoge liegen im nativen Plattform-Stil.

## Dokumentation

- `CLASS-DIAGRAM.md` im Projekt-Root ist bei jeder Klassen-/Strukturänderung
  zu aktualisieren (Querschnitt, `../roadmap.md` / `../tech-stack.md` §
  Architektur). Stand 2026-12-12: Diagramm vorhanden und aktuell für Phase 3
  (inkl. `ImageView` mit Zoom/Kanalwahl und `QScrollArea`-Container).

- Die in Phase 3 eingeführten provisorischen Tastaturkurzbefehle (Kanalwahl
  `1`–`4`, Letterbox/Pillarbox `P`) und die Maussteuerung (Mausrad-Zoom,
  Auswahlfenster-Zoom/Reset mit linker Maustaste) werden in der Kurzanleitung
  in `README.md` geführt und sind dort aktuell zu halten (Querschnitt,
  `../roadmap.md`).

## Mit dem User abgestimmt (2026-12-12)

- Phase-3-Umfang entspricht exakt der Roadmap (keine Zusatz-Features).
- Letterbox/Pillarbox-Umschaltung: provisorisch per Tastaturkurzbefehl in
  Phase 3, Menü-Verdrahtung in Phase 9.
- Zoom/Reset über Auswahlfenster mit linker Maustaste (links→rechts zoomen,
  rechts→links Reset) — Anforderung präzisiert am 2026-12-12.
- Kanalwahl RGB/R/G/B: provisorisch per Tastaturkurzbefehl in Phase 3,
  Menü/Werkzeugleiste in Phase 9.
- Über nicht passende Bilder (Zentrierung + Scrollbalken je Achse beim
  Einlesen und beim Zoomen) — siehe `../roadmap.md` Phase 3, ergänzt am
  2026-12-12.
