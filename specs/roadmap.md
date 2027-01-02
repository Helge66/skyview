# skyview — Roadmap

Umsetzungsplan in kleinen Phasen — orientiert am Lastenheft. Phase 0 richtet
die Entwicklungsumgebung ein; ab Phase 1 ist jede Phase einzeln auslieferbar
(SemVer-Versionierung ab Phase 1, siehe `tech-stack.md` „Versionierung und Repository").

**User-Entscheid 2026-12-18 (historisch, inzwischen überholt):** Phase 8 und
Phase 9 waren vertauscht — „Oberfläche und Werkzeugleiste" (zuvor „Oberfläche
und Abschluss", Umbenennung 2026-12-18) wurde **Phase 8**, „Synchronbetrieb
mehrerer Instanzen" war danach **Phase 9**. Durch Folge-Entscheide (Menü-
Verdrahtung als eigene Phase 9, Sternenerkennung als neue Phase 10) ist der
Synchronbetrieb inzwischen **Phase 22** (nur Spec-Reihenfolge, keine
Implementierungs-Änderung; seit User-Entscheid 2026-12-23 HQ Mode als neue
Phase 10, seit User-Entscheid 2026-12-27 Manipulationshistorie als neue
Phase 11, seit User-Entscheid 2026-12-27 (2.) Histogramm-/MTF-Verbesserungen
als neue Phase 12 eingeschoben; seit User-Entscheid 2026-12-28 Bilddateifenster
(Markieren/Löschen/Verschieben) als neue Phase 12 eingeschoben — die Histogramm-/MTF-
Verbesserungen rücken dadurch auf Phase 13); seit User-Entscheid 2026-12-29
(Reihenfolge-Korrektur) „Readme und Manual" als neue Phase 14 eingefügt —
alle Phasen ab Phase 14 rücken dadurch um 1 nach hinten; seit User-Entscheid
2026-12-29 (Debayering) „Debayering" als neue Phase 15 eingeschoben — alle
Phasen ab Phase 15 rücken dadurch nochmals um 1 nach hinten; seit User-Entscheid
2026-12-30 (MCP Server integration) „MCP Server integration" als neue Phase 16
eingeschoben — alle Phasen ab Phase 16 rücken dadurch um 1 nach hinten; seit
User-Entscheid 2026-12-30 (2.) „MCP Server erweitert" als neue Phase 17
eingeschoben — alle Phasen ab Phase 17 rücken dadurch um 1 nach hinten; seit
User-Entscheid 2027-01-02 „MCP+Bildinfo" als neue Phase 18 eingeschoben —
alle Phasen ab Phase 18 rücken dadurch um 1 nach hinten).

## Phase 0 — Entwicklungsumgebung

- CMake-Projektstruktur aufsetzen (plattformübergreifend: Linux, Windows,
  macOS; GitHub-geeignete Struktur) gemäß `tech-stack.md`.
- Abhängigkeiten einbinden: Qt (GUI) und cfitsio (FITS).
- VS Code einrichten und prüfen: CMake konfigurieren, Build ausführen,
  Start/Debug direkt aus VS Code (`launch.json`/`tasks.json`) auf jedem
  Zielsystem verifizieren.
- Prüfung: Build fehlerfrei, Programm startet und debuggt aus VS Code,
  ausführbare Datei liegt vor.

## Querschnitt — Grundlagen für alle Phasen

Diese Bausteine werden ab Phase 1 gebraucht und von allen späteren Phasen
vorausgesetzt:

- Fenstergröße: Start-Default 80 % der Bildschirmbreite und -höhe; die beim
  Schließen gemerkte Größe wird nach einem Neustart wieder angenommen.
- Fehlerbehandlung: alle Fehler im Klartext mit Angabe der fehlerliefernden
  Funktion; die Anzeige ist bestätigungspflichtig und schließt nach Bestätigung.
- Sprachunterstützung: Deutsch und Englisch; Default = **Systemspracheinstellung**
  (Fallback Deutsch, User-Entscheid 2026-12-19); alle Dialoge sind ab dem
  ersten Fenster sprachfähig. Dialogfenster werden samt Text, Buttons
  (inkl. Qt-Standard-Buttons) und Fehlermeldungen in der gewählten UI-Sprache
  ausgegeben (s. `tech-stack.md`).
- Grundgerüst der Menüleiste mit Platzhaltern; die Menüpunkte werden in den
  Phasen 2–24 verdrahtet.
- Programm-Icon (eigenes Motiv, siehe `tech-stack.md` „Grafische
  Oberfläche"): Fenster-Icon zur Laufzeit, plattformspezifische Icons
  (`.ico`/`.icns`) für exe/Datei-Explorer.
- Bedienungsanleitung/Handbuch: verständlich kurz gehaltene, für Menschen
  lesbare Anleitung (Wie zu bedienen, Shortcutkeys etc.). **Ab Phase 14** in
  `manual.md` (Gliederung Allgemein/Oberfläche/Funktionen/Einstellungen,
  siehe Phase 14 und mission.md Kernprinzip 11; bis dahin `README.md` unter
  `## Kurzanleitung`). **Regel (2026-12-19, siehe mission.md Kernprinzip 6): Jede
  Änderung, die eine neue Bedienung durch den Anwender erfährt (neue Features,
  Menüs, Shortcuts, sichtbares UI-Verhalten), wird dort sofort dokumentiert**
  — die Anleitung ist bei jeder solchen Änderung immer aktuell zu halten.
- **Globale Shortcut-Regel (alle Phasen, 2026-12-13):** Jede Funktion
  (Menüpunkt) und jedes Ein-/Ausschalten soll über einen **Shortcutkey**
  aufrufbar sein. Zulässige Shortcutkeys: Tastenkombinationen aus
  **Strg, Alt oder Shift mit einem Buchstaben oder einer Zahl** sowie die
  **Funktionstasten F1–F12**, solange diese nicht anderweitig belegt sind.
  Werden **neue Shortcutkeys** benötigt, muss der User einem Vorschlag
  zustimmen. Belegung und Änderungen werden in der **Shortcut-Tabelle** gepflegt (ab Phase 14
  in `manual.md`, bis dahin in `README.md` im Abschnitt Kurzanleitung — siehe
  Phase 14); individuelle Belegung über Einstellungen → Tastaturkurzbefehle (Phase 9).
  Hat ein Menüpunkt oder eine Sektion einen Shortcut, wird die Tastenkombination **als Hinweis im Menü angezeigt** (rechtsbündig, graue Schrift — Qt-Standard via
  `QAction::setShortcut`; **Abweichung (User-Entscheid 2026-12-19):** zeichnet
  der Plattform-Stil den Hinweis nicht grau, wird nur der Shortcut-Text über
  einen `QProxyStyle` auf den Menü-Widgets grau gezeichnet — kein `setStyle`
  auf App-Ebene, das restliche Painting bleibt Plattform-Stil); Änderungen
  der Belegung aktualisieren den Hinweis automatisch über die `QAction`.
- **Rückfrage-Regel (alle Phasen, 2026-12-15):** Konstruktive Entscheidungen
  von Tragweite werden **vor der Umsetzung** dem User als Vorschlag mit
  Alternativen zur Zustimmung vorgelegt. Das betrifft insbesondere:
  (a) Abweichungen von oder Änderungen an Constitution/Specs,
  (b) technische Kompromisse/Workarounds statt der spezifizierten Lösung
  (z. B. simulierte statt echter Transparenz im Overlay),
  (c) sichtbare Änderungen des UI-Verhaltens (Position, Darstellung, Defaults),
  (d) Namenskonventionen und Testdaten.
  Der Entscheid wird mit Datum im betroffenen Spec festgehalten (Muster:
  „User-Entscheid 2026-12-15 …"). Reine Umsetzungsdetails innerhalb eines
  bereits freigegebenen Specs (Variablennamen, Code-Struktur) brauchen keine
  Rückfrage.
- Plattform-Theme & Color Scheme: Die Anwendung übernimmt die eingestellten
  Plattform-Themes/-Stile und das Color Scheme des Users der jeweiligen
  Plattform (Linux (Ubuntu etc.), Windows, macOS) — umgesetzt durch das
  Qt-Standardverhalten (nativer Plattform-Stil und System-Palette), ohne
  eigenes Styling zu erzwingen — **keine Farbvorgabe, Systemvorgabe**
  (User-Entscheid 2026-12-26). Einzige Ausnahme: die Bildfläche selbst
  (`ImageView`) ist schwarz (Bildanzeige, keine UI-Farbe). Die Letterbox-/
  Pillarbox-Balken des Viewports und die Histogramm-Leiste folgen der
  System-Palette (Window) — siehe Phase 6 (Histogramm-Hintergrund = Balken-Farbe).
- Verlustfreiheit: In der Bearbeitungskette Einlesen → Bearbeiten →
  Ausgeben/Speichern kein Verlust von Auflösung/Qualität der Bildinformationen
  (siehe mission.md Kernprinzip 5). Ausnahme: die Monitor-Anzeige, die durch
  den Monitor vorgegeben ist.
- Busy-Cursor: Während automatischer Aktivitäten (Lesen, Schreiben,
  Prozessieren etc.), in denen der Anwender das Programm nicht bedienen kann,
  zeigt der Mauszeiger an, dass das Programm beschäftigt ist (z. B.
  `Qt::WaitCursor` über `QGuiApplication::setOverrideCursor`). Gilt für **alle**
  Aktivitäten — auch in Unterfenstern/Funktionsfenstern (z. B. bei der
  Einstellung der Histogrammtransformation in Phase 4).
- Debounce bei Regler-/Eingabefeldern: Eine Neuberechnung aufgrund von
  Schieberegler-Bewegungen erfolgt erst, wenn der Anwender den Regler eine
  gewisse Zeit (z. B. 300 ms) nicht bewegt hat (QTimer-Debounce); während der
  Warte-/Berechnungszeit wird der Busy-Cursor angezeigt (siehe oben). Gilt für
  alle Phasen.
- **Grid-Layout der Werkzeugleiste (global, User-Entscheid 2026-12-24):** Die
  untere Werkzeugleiste hat eine feste Anordnung von links nach rechts —
  **Toggle-Gruppe (A/H/Clipping/Sterne) | Spacer | Bildwechsel `< >`
  (zentriert, Steuerbuttons etwas größer und fett hervorgehoben,
  User-Entscheid 2026-12-24) | Spacer | Werkzeugmenü-Button 🖌 |
  fester Abstand (8 px, User-Entscheid 2026-12-24) |
  Anzeige-Kurzinfo (vertikaler Stapel, von oben nach unten: HQ-Status-Badge,
  Bildpixel (Auflösung), Pixelformat — Bittiefe als „Bit" ausgeschrieben,
  User-Entscheid 2026-12-24) |
  Pixelanzeige (ganz rechts) | fester Abstand (16 px) zum rechten
  Fensterrand (Korrektur User-Entscheid 2026-12-24: Abstand zwischen
  Pixelanzeige und rechtem Fensterrand, nicht zur Kurzinfo)**. Die beiden
  Spacer sind expanding, alle
  anderen Spalten fix; bei schmalem Fenster kollabieren zuerst die Spacer.
  Die Reihenfolge ist in `MainWindow::setupToolBar()` über die Folge der
  `addWidget()`-Aufrufe festgelegt; die Sichtbarkeits-Persistierung
  (Sektion „Werkzeugleiste“ in Einstellungen → Allgemein) bleibt davon
  unberührt.
- **Einstellungen (global, User-Entscheid 2026-12-16):** Alle Einstellungen
  im Menü „Einstellungen" werden via QSettings persistiert (plattformüblich) —
  unabhängig davon, ob die Änderung über das Menü oder über einen Shortcut
  erfolgt. **Ausnahme (User-Entscheid 2026-12-19):** Toolbar-Toggle-Buttons
  (Phase 8) übernehmen beim Start den persistierten Menü-Wert; ihre eigene
  Änderung wird nicht persistiert und ändert **nicht** die Menü-Checkbox
  (Button und Menü sind nach dem Start entkoppelt); Änderung über Menü oder
  Shortcut persistiert und spiegelt sich im Button. **Untermenü Einstellungen → Overlay:** zentrales Menü für änderbare
  Default-Einstellungen der Overlays. Eine Sektion pro Overlay; zukünftige
  Overlays bzw. Anzeige-Panels ergänzen dort ihre Parameter (z. B. Histogramm:
  an/aus, linear/log10, Höhe 40–480 px Default 120 px; Clipping: Schwarzpunkt-/
  Weißpunkt-Schwellen — Phase 6).
- **Darstellung im Menü „Einstellungen" (global, User-Entscheid 2026-12-17,
  zentriert 2026-12-17):** Alle Sektionen des Menüs „Einstellungen" und seiner
  Untermenüs sind **sichtbar getrennt** (Separator, `QMenu::addSeparator`) und
  jede Sektion erhält eine **kurze, zentrierte Überschrift** (z. B. „Overlay",
  „Stretch"), die den Inhalt prägnant benennt.
- Klassen-/Strukturdiagramm: Im Projekt-Root wird `CLASS-DIAGRAM.md` geführt
  (Klassendiagramm der Anwendung mit kurzer Beschreibung der Klassen und
  Strukturen, z. B. Mermaid). Bei jeder Änderung der Klassen/Struktur
  (neue Klassen, Schnittstellen, Beziehungen) ist das Diagramm zu
  überschreiben und immer aktuell zu halten.
- Unit-Tests (Qt Test) in `tests/` über CMake/CTest; laufen lokal und in der CI
  auf allen drei Plattformen zusätzlich zum Build (siehe `tech-stack.md`
  „Test und Validierung").
- **Backlog-Regel (2026-12-18):** Am Ende dieser Roadmap wird ein **Backlog**
  geführt (`## Backlog`). Darin werden fehlende Anforderungen und Wünsche
  gesammelt — aus Konsistenzprüfungen (Vibe) oder Anweisungen des Users.
  Sukzessive werden sie durch Vorschläge mit Rückfrage (Vibe während
  Planungsphasen) oder direkte Anweisung (User) in konkrete Phasen
  überführt. Erledigte Einträge werden gestrichen.

## Phase 1 (Release 0.1.0)

- GUI-Grundgerüst ohne Funktion.
- FITS-Datei einlesen.
- FITS-Datei linear anzeigen.
- Dateiauswahl mit Filter der möglichen Bildformate (Extension); während
  der Auswahl auf alle Formate (*) umstellbar.

## Phase 2 (Release 0.2.0) — Einlesen und Speichern

- Alle Formate einlesen und speichern (FIT, XISF, HEIF, TIFF, JPG, PNG, BMP, ARW),
  inklusive Metadaten.
- Arbeitsverzeichnis-Logik: Das Verzeichnis der geöffneten Datei ist das
  Arbeitsverzeichnis; beim Laden aus einem anderen Verzeichnis wechselt es.
- Rückfrage bei ungespeicherten Manipulationen vor dem Laden eines neuen Bildes
  (nicht bei Autostretch). Die Dirty-Flag-Schnittstelle ist ab Phase 1
  vorhanden; das Manipulations-Tracking wird erst ab Phase 4 aktiv — die
  Rückfrage aktiviert sich, sobald Manipulationen vorliegen.
- Rückfrage beim Überschreiben einer Datei durch Speichern.
- Menüs „Speichern“ (unter Name und Ort der eingelesenen Datei) und
  „Speichern unter“ (wahlfreier Name, Verzeichnis, Format).
- Alle Manipulationen werden vor dem Speichern destruktiv angewendet, außer
  Autostretch.

## Phase 3 (Release 0.3.0) — Anzeige

- Skalierung an die Bildschirm-Fenstergröße, gleichachsig (keine Verzerrung).
- Passt ein Bild nicht in das Anzeigefenster, wird es in der Achse, in der
  es nicht hineinpasst, zentriert dargestellt und in dieser Achse ein
  Scrollbalken im Anzeigefenster angezeigt.
- Beim Öffnen aus dem Programm heraus wird das Bild auf die aktuelle
  Fenstergröße skaliert; beim Öffnen über die Dateizuordnung (Programm nicht
  geöffnet) auf die vorgegebene Fenstergröße (siehe Querschnitt).
- Einpassen wahlweise als Letterbox (Default) oder Pillarbox (Einstellung).
- Zoom: stufenlos über das Mausrad.
- Zoom über Auswahlfenster: Hineinzoomen durch Ziehen eines Auswahlfensters
  mit der **linken Maustaste + Strg** (Zug von links nach rechts; Änderung
  2026-12-16); das Auswahlfenster wird auf die Anzeigefenstergröße gezoomt.
- Zoom-Reset: **linke Maustaste + Strg**, Mauszeiger von rechts nach links
  ziehen (Änderung 2026-12-16) — zurück auf die an die Fenstergröße skalierte
  Gesamtansicht.
- Passt das gezoomte Bild nicht in das Anzeigefenster, werden an den Achsen,
  in denen es nicht hineinpasst, Scrollbalken im Anzeigefenster angezeigt.
- RGB-Anzeige plus wahlweise Anzeige der Einzelkanäle Rot, Grün und Blau.

## Phase 4 (Release 0.4.0) — Stretch-Funktionen: Histogramm-Transformation

Die Histogramm-Transformation wird als **MTF (Midtone Transfer Function)**
umgesetzt, beschrieben in `konzepte/MTF-Transformation.md`. Alle
Konzeptänderungen (mathematisch) werden in diesem Dokument gepflegt.

Phase 4 umfasst die Histogramm-Transformation, unterteilt in:

**Testbild:** Reales Testbild für Phase 4 (Stretch-Tests, manuelle
Endprüfung): `testdata/linear-rgb-32f.fit`.

- **Manueller Stretch:** Histogramm-Transformation im Funktionsfenster
  über das Menü **Funktionen → Transformation → Histogrammtransformation**.
  Das Funktionsfenster erlaubt die Einstellung der MTF-Parameter
  **Schwarzpunkt (s), Mitteltöne (m), Weißpunkt (h)** am aktuellen Bild
  (Parameter siehe `konzepte/MTF-Transformation.md` §1). Die Änderung der
  Parameter wird **direkt (live) auf das aktuelle Bild angewendet**.
  „OK“ übernimmt die Änderung, „Abbrechen“ verwirft sie; das Funktionsfenster
  schließt sich nach „OK“ oder „Abbrechen“.
  Während der Bearbeitung im Histogrammtransformationsfenster (MTF) muss die
  Bedienung des Anzeigefensters weiterhin möglich sein (Zoom, Shortcutkeys
  etc.) — das Funktionsfenster darf das Hauptfenster nicht blockieren
  (nicht-modal). Das MTF-Funktionsfenster erhält einen **Reset-Button**, der
  die Parameter auf die Default-Werte (Identität: s=0, m=0,5, h=1) zurücksetzt.
  Die Einstellung der Parameter (s/m/h) muss **mindestens auf 6 Nachkommastellen**
  möglich sein und erfolgt **als Schieberegler und Editierfeld** (kombiniert,
  synchronisiert — z. B. QSlider + QDoubleSpinBox mit 6 Dezimalstellen).
  Zusätzlich erhält das MTF-Funktionsfenster einen **„Anwenden"-Button**: Er
  wendet die aktuell eingestellte Streckung **temporär (iterativ) auf das Bild
  an** und setzt die Parameter danach auf Default zurück — so kann die MTF
  iterativ angewendet werden, bis die Darstellung passt. Beim Verlassen des
  Fensters mit **„Abbrechen"** werden alle iterativen Streckungen **nach
  Rückfrage** verworfen (Originalbild); mit **„OK"** werden alle iterativen
  Streckungen übernommen (kumulativ angewendet, Dirty-Flag gesetzt).
  Der während der Histogrammtransformation gewählte **Zoom der Anzeige wird
  beibehalten** (Bildwechsel durch die Vorschau setzt den Zoom nicht zurück).
  Das MTF-Funktionsfenster hat die **2,5-fache Breite, die minimal durch die
  enthaltenen Komponenten vorgegeben ist** (d. h. 2,5 × minimumSizeHint des
  Dialog-Inhalts, z. B. 2,5 × sizeHint des Layouts).
  Startwerte des Fensters: **s=0, h=1 (voller Bereich, kein Clip), m=0,5** —
  wie Siril; Autostretch nutzt separat sigma-/zielhelligkeits-basierte Defaults
  (siehe `konzepte/MTF-Transformation.md` §6).
  Schieberegler mit Debounce gemäß Querschnitt (Neuberechnung erst nach
  ~300 ms Stillstand, Busy-Cursor währenddessen).
  **Feinabstimmung pro Regler:** Zu jedem der drei Schieberegler (s/m/h) gibt
  es links eine Checkbox. Ist sie gesetzt, **bleibt der Schieberegler an seiner
  Position**, aber die Position wird auf Basis eines festen 1/10-Fensters
  interpretiert (statt 0–1) — bei gleicher Schieberegler-Auflösung für feinere
  Einstellungen:
  - **Schwarzpunkt (s):** Basis **0–0,1**
  - **Mitteltöne (m):** Basis **0,4–0,6**
  - **Weißpunkt (h):** Basis **0,9–1,0**
  Ist die Checkbox deaktiviert, wird die Position auf Basis **0–1** interpretiert.
  Der so ermittelte Wert wird wie gehabt im Editierfeld angezeigt. Die Einstellung
  kann **während der aktuellen Stretch-Sitzung** (solange der Stretch noch
  nicht auf das Bild angewendet wurde) jederzeit umgeschaltet werden; beim
  Anwenden („Anwenden"/„OK") wird die **aktuelle Einstellung der
  Schieberegler** auf das Bild angewendet.
  **Kanalweise Anwendung bei Farbbildern:** Drei **Farb-Checkboxen** im
  MTF-Fenster wählen, auf welchen Kanal die aktuelle Histogrammtransformation
  angewendet wird (mehrere Kanäle gleichzeitig möglich; Voreinstellung alle
  drei = RGB). Die Checkboxen haben **keine Beschriftung** und sind in der
  **jeweiligen Kanal-Farbe** (R = rot, G = grün, B = blau) eingefärbt.
  Ein gemeinsamer Parametersatz (s/m/h) — siehe
  `konzepte/MTF-Transformation.md` §5. Bei Graustufenbildern keine Farb-Checkboxen.
  Die Farb-Checkboxen steuern **zugleich die Histogramm-Anzeige** — es gibt keine
  separate Kanalwahl-Combo. **Ausgewählte Kanäle** werden als Linie in voller
  Kanal-Farbe gezeigt, **abgewählte Kanäle dunkler** (nicht ausgeblendet).
- **Autostretch:** automatische Histogramm-Transformation, nicht als
  Manipulation gewertet, Parameter manuell änderbar; sigma- und
  zielhelligkeits-basiert nach `konzepte/MTF-Transformation.md` §6 (s = max(0,
  Median − 2,8·MADn) mit MADn = 1,4826·MAD wie Siril `filters/mtf.c`; h = 1,0,
  m so dass Median auf 0,25 fällt). **Verkettet/
  ungerkettet** über die Einstellung **„Linked"** im Menü **Einstellungen →
  Stretch → Sektion „Stretch"** (Default
  **aus = ungerkettet**, jeder Kanal einzeln mit eigenen Parametern; an =
  **verkettet**, alle Kanäle gemeinsam). Gilt nur für Autostretch, nicht für die
  manuelle MTF (diese bleibt verkettet mit gemeinsamem Parametersatz).

Weitere Funktionen sind in eigenen Phasen am Ende aufgeplant:
Sättigung (Phase 21), Curves Transformation (Phase 23), Generalised Hyperbolic
Stretch (GHS, Phase 24), Arc-Sinus-Transformation (Phase 25).

## Phase 5 (Release 0.5.0) — Histogramm-Komponente

- **Wiederverwendbare Histogramm-Komponente** (eigenes Widget, z. B.
  `HistogramWidget`): X-Achse = Helligkeit der Bildpunkte (**256 Bins**
  (Default, 16-Bit-Werte per >>8 aggregiert) **oder 65536 Bins** (16-Bit-
  Histogramm, 1 Bin pro Wert — wählbar per Checkbox „16Bit" unter
  Einstellungen → Overlay → Histogramm, User-Entscheid 2026-12-18,
  Default aus; Zeichnen per Summen-Pooling auf die Pixelbreite, damit die
  Linie nicht zur Fläche degeneriert; Kammfilter (Median, Fenster 3) wirkt
  erst NACH dem Pooling auf die Pixelspalten, nicht auf die Roh-Bins), Y-Achse =
  Anzahl der Bildpunkte pro Helligkeitsstufe. **Darstellung als Liniengraph**
  (keine Balken). **Hover:** Bewegt der Mauszeiger über das Anzeigefeld, wird
  per Tooltip an der X-Position der Maus der jeweilige Y-Wert (Anzahl
  Bildpunkte der gepoolten Monitorpixel-Spalte (Summe der Bins dieser Spalte
  mit Helligkeitsbereich; 2026-12-18 — konsistent zur Anzeige, auch bei
  log10-Skala) der angezeigten Kanäle
  angezeigt. Die Komponente ist als eigenes
  Widget gekapselt und damit **in beliebigen Fenstern einbindbar**
  (aktuell: MTF-Funktionsfenster; später u. a. Hauptfenster-Overlay in
  Phase 6).
- **Kanäle wahlweise umschaltbar:** Farbbild als **RGB — jede Farbe (R, G, B)
  als eigener Linengraph in Kanal-Farbe, überlagert** — oder einzeln R / G / B.
  Die Kanalwahl erfolgt über die **Farb-Checkboxen R/G/B** (eine Steuerung für
  Histogramm-Anzeige und MTF-Anwendung, siehe Phase 4): ausgewählte Kanäle in
  voller Kanal-Farbe, abgewählte Kanäle **dunkler dargestellt** (nicht
  ausgeblendet). **Bei Monobildern (Graustufen) ist keine Kanalwahl möglich** —
  die Checkboxen bleiben deaktiviert.
- **Darstellung linear oder nichtlinear umschaltbar:** linear = reale Anzahl;
  nichtlinear = Y-Achse log10-skaliert (0-Werte als kleinster darstellbarer
  Wert) — für dunkle Bilder, damit schwache Signale sichtbar bleiben.
- **Overlay-Modus:** Die Komponente kann halbtransparent gezeichnet werden
  (für Overlay-Einbindung, z. B. im Anzeigebereich des Hauptfensters in
  Phase 6).
- **Erste Einbindung — MTF-Funktionsfenster (Phase 4):** Im
  Histogrammtransformationsfenster wird oberhalb der Schieberegler (s/m/h)
  die Histogramm-Komponente angezeigt: Histogramm des **aktuell dargestellten
  (Preview-)Bildes** plus die **MTF-Streckkurve** der eingestellten Parameter,
  live aktualisierend mit den Schiebereglern (Debounce gemäß Querschnitt).
  Die **Höhe des Histogramms** im MTF-Fenster ist **50 % größer als die
  automatische Komponentengröße** (1,5 × sizeHint des Widgets).

## Phase 6 (Release 0.6.0) — Analyse-Overlays

- **Shortcut-Migration (globale Shortcut-Regel, Querschnitt):** erste AG der
  Phase — die provisorischen Tasten `1`–`4`/`P` aus Phase 3 werden auf
  Strg+1–4/Strg+L migriert (Einpassen; User-Entscheid 2026-12-18: Strg+L statt
  Strg+P, da Strg+P die Pixelanzeige Phase 7 belegt), zusätzlich **Strg+A für
  Autostretch an/aus** und
  **Strg+H für Histogramm an/aus** (zuvor F2, User-Entscheid 2026-12-18;
  Belegung gemäß Shortcut-Tabelle in `README.md`, Abschnitt Kurzanleitung).
- **Pan (Verschieben des Bildausschnitts):** Wird ein Ausschnitt eines Bildes
  angezeigt, ist das Bild mit der Maus verschiebbar: **linke Maustaste allein
  heftet das Bild an den Mauszeiger** — der Ausschnitt folgt der Maus; **beim
  Loslassen bleibt der aktuell sichtbare Ausschnitt** im Anzeigefenster.
  **Strg + linke Maustaste** ist die Zoom-Auswahl (Phase 3, Änderung 2026-12-16).
- **Zoom-Prozentanzeige:** Beim Zoomen (rein/raus, Mausrad oder Auswahl) wird
  nach dem Debounce die **Zoomstufe in Prozent zentral im Anzeigefenster für
  1 Sekunde** als Overlay-Label angezeigt (plattformübliche Textfarbe).
  **Der Prozentwert ist auf die Pixeldarstellung auf dem Monitor bezogen:
  100 % = 1 Bildpixel auf 1 Monitorpixel** (entspricht Skalierung m_scale = 1,0;
  Anzeige „125 %“ = m_scale 1,25). Ergänzung 2026-12-16.
- **Clipping-Overlay (Über-/Unterbelichtung):** einschaltbares Overlay, das
  Pixel am unteren/oberen Helligkeitsrand markiert. Parameter über das Menü
  **Einstellungen → Overlay → Sektion „Clipping"** (User-Entscheid 2026-12-16),
  dort **persistiert** (QSettings, plattformüblich).
  Schwellen sind absolute Werte bezogen auf die maximale 16-Bit-Auflösung
  (65535); Defaults: **Schwarzpunkt-Clipping < 0,05 %** (Wert < 0,0005 × 65535),
  **Weißpunkt-Clipping > 99 %** (Wert > 0,99 × 65535).
- **Histogramm-Leiste:** Histogramm des aktuell angezeigten Bildes (gesamtes
  Bild, unabhängig vom Zoom) als eigene Leiste **zwischen Bildanzeige und
  Werkzeugleiste** — **kein Overlay im Bild** (User-Entscheid 2026-12-16),
  eingebunden über die Histogramm-Komponente aus Phase 5. **Hintergrundfarbe =
  Hintergrundfarbe des sichtbaren Viewports (Letterbox-/Pillarbox-Balken), nicht
  die des Hauptfensters** (User-Entscheid 2026-12-16, präzisiert: Balken-Farbe). **Keine
  Kanalauswahl:** Je nach angezeigtem Bild (RGB oder Mono) wird das jeweilige
  Histogramm gezeigt, auch bei Umschaltung der Anzeige per Strg+1–4. **Keine
  linear/log10-Umschaltung im Widget:** Die Histogramm-Einstellungen erfolgen
  im Menü **Einstellungen → Overlay → Sektion „Histogramm"** (Histogramm an/aus,
  Default **aus**; linear / log10, Default **linear**; **Höhe 40–480 px,
  Default 120 px**), persistiert via QSettings (siehe Querschnitt). Einträge der
  Sektion **untereinander** (vertikales Layout); die linear/log10-Checkbox trägt
  die Beschriftung **„Log10“** (Korrektur 2026-12-17, zuvor „Skalierung“).
- (Platesolve und Tilt sind in eigene Phasen ausgelagert: Phase 20 Tilt,
  Phase 26 Platesolve — siehe unten.)

## Phase 7 (Release 0.7.0) — Pixelanzeige (Messen)

- **Overlay-Funktion „Pixelanzeige":** Beim Überfahren des Bildes mit dem
  Mauszeiger werden die **Farbwerte R, G, B relativ (0,000–1,000, 3
  Nachkommastellen)** des Bildpunkts unter dem Cursor angezeigt. Anzeige
  **rechts in der Werkzeugleiste** (rechtes Label der unteren Werkzeugleiste),
  **übereinander in drei Zeilen** (eine Zeile pro Kanal,
  User-Entscheid 2026-12-18), **Schriftgröße 8 pt** (User-Entscheid 2026-12-18);
  bei Graustufen R=G=B=Mono-Wert.
  Außerhalb des Bildes: keine Anzeige (Label leer).
- **Wertequelle:** aktuell angezeigtes Bild (`ImageDocument::image()`, 16-Bit-
  Pipeline RGBX64/Grayscale16), Wert / 65535. Reine Anzeige — kein Dirty-Flag.
- **An/aus:** Checkbox **„Pixel“** in **Einstellungen → Overlay → Sektion
  „Messen“** (zentrierte Kurzüberschrift, Separator wie andere Sektionen),
  Default **an** (User-Entscheid 2026-12-18: Benennung „Pixel“, Default an),
  persistiert via QSettings (`overlay/pixelValuesVisible`).
  Zusätzlich Shortcut **Strg+P** (User-Entscheid 2026-12-18; zuvor Strg+M —
  Entscheid 2026-12-18: Strg+P geht an die Pixelanzeige, Einpassen
  (Letterbox/Pillarbox) wechselt dafür auf **Strg+L**, da eine Taste nicht
  doppelt belegt sein darf) zum Umschalten.
- Mausposition → Bildpixel: Widget-Koordinaten / m_scale, inkl. Scroll-Offset
  und Zoom; funktioniert bei Letterbox/Pillarbox und gezoomtem Bild.
- Details siehe `specs/2026-12-18-phase7-pixelanzeige/`.

## Phase 8 (Release 0.8.0) — Oberfläche und Werkzeugleiste

**User-Entscheid 2026-12-18 (historisch):** Menü-Verdrahtung ist eigene Phase 9;
alle Phasen ab alter Phase 9 um 1 nach hinten geschoben. *(Inzwischen durch die
Folge-Entscheide weiter verschoben — siehe aktuelle Phasen 10–23.)*
**User-Entscheid 2026-12-18:** Phase 10 = Sternenerkennung (neu, erweiterter
Scope: FWHM/HFR/Elongation/Roundness/SNR/Helligkeitsverteilung); Tilt rückt
direkt im Anschluss auf Phase 11; Sättigung und Synchronbetrieb tauschen
(Phase 12/13); alle weiteren Phasen +1 (Curves 14, GHS 15, Arc-Sinus 16,
Platesolve 17).

**Werkzeugleiste (unten):** Die Werkzeugleiste enthält von links nach rechts:

- **Toggle-Buttons (Persistierungsregel User-Entscheid 2026-12-19:** Startwert
  aus den persistierten Menü-Einstellungen (Overlay/Stretch); Änderung über
  Button wird **nicht** persistiert und ändert **nicht** die Menü-Checkbox;
  Änderung über Menü oder Shortcut persistiert und spiegelt sich im Button;
  Sterne-Detection bis Phase 19 immer aus beim Start, danach gleiche Regel
  wie andere Toggles):
  - **Autostretch** — Taste/Label `A`, An/Aus (verknüpft mit Shortcut Strg+A,
    Phase 6)
  - **Histogramm** — Taste/Label `H`, An/Aus (verknüpft mit Shortcut Strg+H,
    Phase 6; Histogramm-Parameter einschließlich Höhe ausschließlich im Menü
    Einstellungen → Overlay → Sektion „Histogramm“, User-Entscheid 2026-12-16)
  - **Clipping** — Icon roter Punkt, An/Aus, Shortcut **Strg+C**
    (User-Entscheid 2026-12-18; Parameter persistiert in
    Einstellungen → Overlay → Sektion „Clipping“, Phase 6)
  - **Sterne-Detection** — Icon Stern, An/Aus, Shortcut **Strg+Shift+S**
    (User-Entscheid 2026-12-18; Taste vormals Strg+S — Kollision mit Speichern,
    Entscheid 2026-12-18; Funktion vorläufig ohne Belegung — die eigentliche
    Peak-Detection folgt in Phase 19 (Sternenerkennung))
- **Zentriert: Bildwechsel** — zwei Buttons `<` und `>`, laden das
  vorherige bzw. nächste Bild im Arbeitsverzeichnis (nur Formate, die skyview
  lesen kann: FIT, XISF, HEIF, TIFF, JPG, PNG, BMP, ARW; Arbeitsverzeichnis-Logik
  gemäß Phase 2). **Etwas größer und fett hervorgehoben** (User-Entscheid
  2026-12-24, siehe Grid-Layout im Querschnitt)
- **Rechts (Grid-Layout, User-Entscheid 2026-12-24, siehe Querschnitt):**
  kleiner Button **Werkzeugmenü** (Icon Pinsel, vorläufig ohne Funktion;
  User-Entscheid 2026-12-19: Pinsel statt Schraubenschlüssel), dann
  **fester Abstand (8 px)** und direkt daneben die **Anzeige-Kurzinfo**
  (Phase 10: HQ-Status-Badge über Bildformat-Label; Abstand User-Entscheid
  2026-12-24), **ganz rechts** die Pixelanzeige (Phase 7) — rechtes
  Label, drei Zeilen RGB, 8 pt; dahinter **fester Abstand (16 px) zum
  rechten Fensterrand** (Korrektur User-Entscheid 2026-12-24: Abstand zwischen
  Pixelanzeige und Fensterrand, nicht zur Kurzinfo)

## Phase 9 (Release 0.9.0) — Menü-Verdrahtung

- Jeder Menüpunkt mit Shortcut zeigt die Tastenkombination als grauen Hinweis
  rechts im Menü (Qt-Standard, `QAction::setShortcut`); Toolbar-Buttons zeigen
  den Shortcut zusätzlich im Tooltip. Belegung aus der Shortcut-Tabelle in
  `README.md` (Abschnitt Kurzanleitung). Shortcut-Actions existieren (Phase 6/7),
  sind aber fensterweit ohne Menü-Eintrag verdrahtet; der sichtbare Menü-Hinweis
  wird in dieser Phase ergänzt.
- **Datei-Menü mit Shortcuts (User-Entscheid 2026-12-18):** Öffnen **Strg+O**,
  Speichern **Strg+S**, Speichern unter **Strg+Alt+S** (zuvor Strg+Shift+S —
  seit 2026-12-18 an Sterne-Detection vergeben).
- Einstellungen-Menü (User-Entscheid 2026-12-19): Menüreihenfolge **Allgemein,
  Stretch, Overlay**. Untermenü **Allgemein** mit Sektion **„Sprache“**:
  **Sprachwahl** de/en — Default = **Systemspracheinstellung** (Fallback
  Deutsch); nach der Auswahl werden alle Dialoge **sofort live** in der neuen
  Sprache ausgegeben und die Wahl via QSettings persistiert (de/en-Sprachdateien
  vorhanden). Ebenfalls unter Allgemein: Sektion **Werkzeugleiste**.
  **AG5 „Tastaturkurzbefehle“ ist gestrichen** (User-Entscheid 2026-12-19):
  Shortcutkeys sind fest im Programm vorgegeben (Dokumentation in der
  Shortcut-Tabelle `README.md`); Änderungen der Belegung nur mit User-Zustimmung
  gemäß globaler Shortcut-Regel.

## Phase 10 (Release 0.10.0) — HQ Mode (High Quality Mode)

**User-Entscheid 2026-12-23:** Neue Phase 10 „HQ Mode"; alle bisherigen Phasen
ab Phase 10 um 1 nach hinten geschoben (Sternenerkennung 11, Tilt 12, Sättigung
13, Synchronbetrieb 14, Curves 15, GHS 16, Arc-Sinus 17, Platesolve 18).
Detail-Spec: `specs/2026-12-23-phase10-hq-mode/`.

- **Einstellung:** Einstellungen → Allgemein → Sektion **„HQ Mode"** (an/aus,
  Default **aus**, persistiert via QSettings `hqmode/enabled`).
- **Semantik beim Einlesen:** Bilddaten mit Auflösung ≤ 16 Bit (Ganzzahl) werden
  immer wie bisher als 16-Bit-Ganzzahl verarbeitet (`QImage::Format_RGBX64` /
  `Format_Grayscale16`) — unabhängig vom HQ Mode. Bilddaten mit Format > 16 Bit
  (Ganzzahl 32/64 oder Float 32/64 — FITS, XISF, TIFF usw.): HQ Mode **aus** →
  wie bisher linear auf 16 Bit skaliert; HQ Mode **an** → verlustfrei als Float
  gehalten: `QImage::Format_RGBX32FPx4` (RGB). Mono > 16 Bit wird als
  `Format_RGBX32FPx4` mit repliziertem Kanal gespeichert (Qt kennt kein
  Grayscale-Float-Format — User-Entscheid 2026-12-23).
- **Wertebereich Float:** normiert auf [0,1]; Histogramm-Bins und
  Clipping-Schwellen (%) beziehen sich bei Float-Bildern auf 1.0 statt 65535
  (User-Entscheid 2026-12-23).
- **Anzeige:** Der aktive HQ-Status der eingelesenen Datei wird in der
  Werkzeugleiste als Status-Badge angezeigt (z. B. „HQ" hervorgehoben bei
  Float-Bild), rechts direkt neben dem Werkzeugmenü-Button als vertikaler
  Stapel: **HQ-Badge, darunter Bildpixel (Auflösung), darunter Pixelformat**
  (Bittiefe als „Bit" ausgeschrieben, z. B. „16 Bit Int" / „32 Bit Float" —
  User-Entscheid 2026-12-24; Grid-Layout siehe Querschnitt); die Einstellung
  selbst liegt nur im Menü (User-Entscheid 2026-12-23).
  **Pixelformat der QUELLDATEI (User-Entscheid 2026-12-24):** Auflösung und
  Pixelformat zeigen die Bittiefe und den Datentyp des **eingelesenen Bildes**
  (Quell-Bittiefe aus den Loader-Metadaten `sourceBitDepth`/`sourceDataType`),
  auch wenn intern mit 16 Bit verarbeitet wird — z. B. „8 Bit Int" für ein
  8-Bit-JPEG, „32 Bit Float" für ein Float32-FITS (auch mit HQ aus, intern
  16 Bit). Auflösung = Auflösung der Quelle (keine Neuberechnung).
- **Speichern:** Writer (FITS/XISF/TIFF) erkennen `Format_RGBX32FPx4` und
  schreiben Float verlustfrei zurück (z. B. FITS BITPIX -32 ohne /65535)
  (User-Entscheid 2026-12-23). **„Speichern"** schreibt exakt im Einleseformat
  und Pixelformat der Quelldatei (gleiche Auflösung); **„Speichern unter…"**
  ist wahlfrei in allen unterstützten Dateiformaten mit wählbarem Pixelformat
  möglich (Default Einleseformat; bei nicht unterstützten Formaten Auswahl
  inaktiv; kein Resampling) — User-Entscheid 2026-12-24, siehe mission.md
  Kernprinzip 5.
- Umsetzung stufenweise in AGs (siehe Detail-Spec): AG1 Lesen ≤16 Bit, HQ an;
  AG2 Lesen >16 Bit, HQ aus; AG3 Lesen+Anzeigen ≤16 Bit, HQ an; AG4 Lesen+
  Anzeigen >16 Bit, HQ aus; AG5 Lesen+Anzeigen >16 Bit, HQ an (Float-Pfad +
  Toolbar-Badge); AG6 Umstellung auf `std::unique_ptr<ImageDocument>` +
  Renames (`m_pristine` → `m_original`, `m_document` → `m_current`,
  `m_stretchBase` → `m_Process`, inkl. `ImageView`; User-Entscheid
  2026-12-24); AG8 Histogramm HQ an/aus; AG9 MTF-Stretch HQ an/aus;
  AG10 Clipping HQ an/aus; AG11 Speichern im HQ-Modus (Float verlustfrei);
  AG12 Pixelwertanzeige im HQ Mode (Doku: volle Präzession aus dem Dokument,
  FPx4 float [0,1] ohne /65535, 3 Nachkommastellen — User-Entscheid 2026-12-24).

## Phase 11 (Release 0.11.0) — Manipulationshistorie ✅ abgeschlossen 2026-12-27

Umgesetzt auf Branch `feature/2026-12-27-phase11-manipulationshistorie`
(AG1–AG6, CTest 9/9 grün, manuelle Endprüfung ok). Details siehe unten.

**User-Entscheid 2026-12-27:** Neue Phase 11 „Manipulationshistorie"; alle
bisherigen Phasen ab Phase 11 um 1 nach hinten geschoben (Sternenerkennung 13,
Tilt 14, Sättigung 15, Synchronbetrieb 16, Curves 17, GHS 18, Arc-Sinus 19,
Platesolve 20 — durch die Folge-Entscheide unten nochmals +1 ab Phase 12;
aktuell: Phasen 14–24).
Architektur-Entscheid siehe mission.md Kernprinzip 7.
Detail-Spec: `specs/2026-12-27-phase11-manipulationshistorie/`.

- **Architektur:** `m_original` als von `ImageDocument` abgeleitete Klasse hält
  das Originalbild (eingelesene Datei) + chronologische Liste der
  klassifizierten Manipulationen mit Parametern (Streckung, Sättigung, Crop etc.).
- `m_current` enthält das aktuelle Bild; bestätigte Manipulationen („OK" /
  „Anwenden") werden darauf angewendet. `m_Process` enthält das Bild während
  einer Manipulation und wird währenddessen im Bild-Fenster angezeigt.
- **Deterministisches Replay:** `m_current` muss durch Anwendung der gespeicherten
  Manipulationen auf das Originalbild erzeugbar sein (inkl. derselben Quantisierung
  pro Schritt wie im Live-Pfad).
- **Neues Bild laden → Historie löschen.**
- **Menü Funktionen → „Historie" (erster Eintrag):** Anzeige aller Änderungen,
  **umgekehrte Chronologie (jüngster Eintrag oben)**, max. 10 Zeilen sichtbar
  (danach Rollbalken), alle Parameter lesbar; Button **„Anwenden"** am gewählten
  Stand erzeugt das Bild in `m_current` bis zu diesem Stand, löscht die jüngere
  Historie **und schließt den Dialog**; Button **„Schließen"** schließt ohne
  Änderung (User-Entscheid 2026-12-27).
- **Autostretch (User-Entscheid 2026-12-27, ergänzt 2026-12-27):** allein nicht
  Teil der Historie, nie mitgespeichert; Replay auf das Original; Anzeige auf
  `m_current`. **Wird bei aktivem Autostretch eine Transformation auf dem
  gestreckten Bild angewendet (OK/Anwenden), wird Autostretch als erster History-
  Eintrag (Typ Autostretch + Auto-Parameter) aufgenommen** (siehe mission.md
  Kernprinzip 7).

## Phase 12 (Release 0.12.0) — Bilddateifenster: Markieren, Löschen, Verschieben ✅ abgeschlossen 2026-12-29

**User-Entscheid 2026-12-28:** Neue Phase 12; alle bisherigen Phasen ab
Phase 12 um 1 nach hinten geschoben (Histogramm-/MTF-Verbesserungen 13,
Sternenerkennung 15, Tilt 16, Sättigung 17, Synchronbetrieb 18, Curves 19,
GHS 20, Arc-Sinus 21, Platesolve 22). Erweiterung des Bilddatei-Fensters
(mission.md Kernprinzip 9 und 10). Reiner Spec-Eintrag — keine Implementierung
ohne Freigabe.

- **Menüleiste des Bilddateifensters:** Das Bilddatei-Fenster (rechts, siehe
  Kernprinzip 9) erhält eine eigene Menüleiste mit zwei Icon-Buttons:
  **Löschen** (Lösch-Icon) und **Verschieben** (Verschiebe-Icon).
- **Markieren (Toggle-Funktion):** **Strg + linke Maustaste** auf einen
  Dateinamen in der Bilddateiliste toggelt die Markierung dieser Bilddatei
  (markiert ↔ nicht markiert); markierte Einträge sind in der Liste sichtbar
  hervorgehoben. **Strg+Leertaste** toggelt die Markierung des **aktuell angezeigten
  Bildes** (das auch in der Bilddateiliste mitgeführt wird; User-Entscheid
  2027-01-02: Strg+M wechselt auf Strg+Leertaste, da Strg+M für
  Metadaten-Anzeige (Phase 18) benötigt wird). Die Markierung
  bleibt über Bildwechsel hinaus erhalten.
  **Korrekturen/Ergänzungen 2026-12-29 (bei Umsetzung beschlossen):** Strg+Leertaste
  toggelt den **Dateinamen unter dem Marker** (Marker per ↑/↓/Maus bewegbar,
  unabhängig vom angezeigten Bild); Markierung markierter Dateien ist **deutlich
  unterscheidbar** vom Marker des angezeigten Bildes; **Strg+Ziehen** markiert
  alle überfahrenen Dateinamen; **Kontextmenü (rechte Maustaste)**: Alle
  markieren / Alle entmarkieren / Löschen… / Verschieben… (Einzeldatei unter
  dem Cursor); Menüleiste mit **drei** Buttons in der Reihenfolge
  Arbeitsverzeichnis wählen / Verschieben / Löschen (Verschieben+Löschen
  **ausgegraut ohne Markierung**); **beim Wechsel des Arbeitsverzeichnisses
  werden alle Markierungen demarkiert**.
- **Löschen:** **Löschtaste (Entf)** im Bilddateifenster (oder der Lösch-Button
  in dessen Menüleiste) → **Rückfrage** auf das Löschen der markierten
  Bilddateien (Anzahl/Namen); bei positiver Bestätigung werden die markierten
  Bilddateien gelöscht und die Liste aktualisiert. Sind **keine** Dateien
  markiert: nichts tun, kurzer Hinweis „Keine Datei markiert"
  (User-Entscheid 2026-12-28).
- **Verschieben:** **Strg+V** (Verschiebetaste; User-Entscheid 2026-12-28,
  Zustimmung gemäß globaler Shortcut-Regel, Belegung in der Shortcut-Tabelle
  `README.md`) oder der Verschiebe-Button in der Menüleiste des
  Bilddateifensters → **Dialogfenster zur Wahl des Zielordners** für die zum
  Verschieben markierten Bilddateien; im Dialog kann per **rechter Maustaste**
  ein **neues Verzeichnis angelegt** werden. Nach Auswahl des
  Zielverzeichnisses werden die markierten Bilder dorthin **verschoben**
  (nicht kopiert) und die Liste aktualisiert. Sind **keine** Dateien markiert:
  nichts tun, kurzer Hinweis (User-Entscheid 2026-12-28).

## Phase 13 (Release 0.13.0) — Histogramm-/MTF-Verbesserungen ✅ abgeschlossen 2026-12-27

**User-Entscheid 2026-12-27 (2.):** Neue Phase 12 (inzwischen Phase 13); alle
bisherigen Phasen ab Phase 12 um 1 nach hinten geschoben (Sternenerkennung 15,
Tilt 16, Sättigung 17, Synchronbetrieb 18, Curves 19, GHS 20, Arc-Sinus 21,
Platesolve 22 — durch die Folge-Entscheide 2026-12-28 und 2026-12-29 nochmals
+2 ab Phase 13). Aus dem
Backlog überführt (Backlog-Regel). Detail-Spec:
`specs/2026-12-27-phase13-histogram-mtf-verbesserungen/`:

- **Fehler: Histogramm-Kammfilter (Median, Fenster 3) funktioniert nicht wie
  gewünscht (2026-12-19):** Analyse am Testbild
  `testdata/test-histogramm-auto-linear-rgb-16i.tiff` (2026-12-27): Kamm sitzt in
  den **Roh-Bins**, nicht nach dem Pooling. **Entschieden:** Median Fenster 3
  **vor dem Pooling auf die Roh-Bins** Anuwenden (statt auf die Pixelspalten) —
  nur Anzeige, Rohdaten (Tooltip) bleiben ungefiltert (mission.md Kernprinzip 8,
  User-Entscheid 2026-12-27; Details im Phase-12-Plan AG1).
- **MTF-Fenster: Rückfrage bei OK ohne „Anwenden" (2026-12-19):** Wurde per
  „Anwenden" gestreckt, das Fenster aber mit **OK** verlassen, ohne dass die
  Änderung angewendet wurde: **Rückfrage** („Änderung anwenden?"), nicht
  stillschweigend verwerfen (User-Entscheid 2026-12-19).
  **Erweiterung 2026-12-29:** Die Rückfrage bei OK erfolgt bei **jedweder** nicht
  angewendeten Änderung (Schieberegler/Eingabe seit letztem „Anwenden"/OK),
  auch wenn vorher nie „Anwenden" gedrückt wurde (reine Vorschau-Änderung).
  **Korrektur 2026-12-29:** Der interne Reset der Regler nach „Anwenden"
  (StretchDialog::onApply → onReset) darf **kein** `parametersChanged` auslösen
  — sonst wäre `m_paramsDirty` nach „Anwenden" wieder true und OK würde
  fälschlich nachfragen. Umsetzung: `m_suppressEmit` + `m_debounce->stop()` in
  `onApply`; Regressionstest `applyThenOkWithoutChangeDoesNotAsk`.
- **MTF-Fenster: Kanalwahl als Toggle-Button** — *(User-Entscheid 2026-12-27:
  nicht gewollt, wieder entfernt; Kanalwahl nur über die Farb-Checkboxen R/G/B).*
- **MTF-Fenster: gesetzte Checkbox deutlicher hervorheben** — aktivierte
  Checkbox durch kräftigere schwarze Umrandung klarer erkennbar (User-Entscheid
  2026-12-19).
- **Sprachauswahl unter Einstellungen als Dropdown.**
- **Histogramm X-Achse log2 — entfernt (User-Entscheid 2026-12-27):** Die geplante
  log2-Skalierung der X-Achse wurde auf User-Wunsch wieder entfernt (Constitution,
  Specs, Source, Tests); die X-Achse bleibt **linear**.
- **Histogramm X-Achse in Helligkeitsstufen beschriftet (User-Entscheid
  2026-12-27):** Checkbox **„Helligkeitsstufen (X-Achse)“** in derselben Sektion
  (Default **aus**, persistiert `overlay/histogramXLabels`) — X-Achse mit
  10 Teilstrichen, beschriftet mit der jeweiligen Helligkeit (Skala je 16Bit:
  0–255 bzw. 0–65535); **letzter Wert rechtsbündig** an der Graph-Kante
  (User-Entscheid 2026-12-27).
- **Bildwechsel-Shortcuts (User-Entscheid 2026-12-27):** Die Steuerbuttons
  `<`/`>` erhalten die Shortcutkeys **Pfeiltaste links (←)** und **Pfeiltaste
  rechts (→)** — genehmigte Ausnahme von der globalen Shortcut-Regel
  (User-Zustimmung liegt vor); Belegung in der Shortcut-Tabelle `README.md`,
  Hinweis im Tooltip der Buttons.
- **Bilddatei-Fenster (optional, rechts) (mission.md Kernprinzip 9,
  User-Entscheid 2026-12-27):** Fenster rechts mit den Bilddateien des
  Arbeitsverzeichnisses, gefiltert auf anzeigbare Formate (FIT, XISF, HEIF,
  TIFF, JPG, PNG, BMP, ARW); **sortierbar** nach Name und Dateityp; Laufbalken
  rechts; Markierung zeigt synchron zu `<`/`>` auf das aktuell angezeigte Bild;
  Auswahl per Mauszeiger lädt die Datei. Sichtbarkeit persistiert als Checkbox
  unter **Einstellungen → Allgemein**, plus **Toggle-Button mit Bilddatei-Icon**
  in der Werkzeugleiste und Shortcut **Strg+F** (neue Belegung, User-Zustimmung
  gemäß globaler Shortcut-Regel).

## Phase 14 (Release 0.14.0) — Readme und Manual ✅ abgeschlossen 2026-12-29

**User-Entscheid 2026-12-29:** Neue Phase 14 „Readme und Manual" (Reihenfolge-Korrektur:
die bereits abgeschlossene Histogramm-/MTF-Phase bleibt Phase 13); alle Phasen ab
Phase 14 um 1 nach hinten geschoben (Sternenerkennung 15, Tilt 16, Sättigung 17,
Synchronbetrieb 18, Curves 19, GHS 20, Arc-Sinus 21, Platesolve 22 — nach
User-Entscheid 2026-12-29 (Debayering als neue Phase 15) und 2026-12-30 (MCP
Server integration als neue Phase 16) aktuell: Sternenerkennung
19, Tilt 20, Sättigung 21, Synchronbetrieb 22, Curves 23, GHS 24, Arc-Sinus 25,
Platesolve 26 — nach User-Entscheid 2026-12-30 (2.) „MCP Server erweitert" als
neue Phase 17 und User-Entscheid 2027-01-02 „MCP+Bildinfo" als neue Phase 18
rücken alle Phasen ab Phase 17 bzw. 18 um 1 nach hinten).
Reiner Spec-Eintrag — **keine Implementierung ohne Freigabe.**

- **Dokument `manual.md`** (Repo-Root, Auslieferung über die Installationsskripte,
  z. B. `/usr/share/doc/skyview/manual.md`): Die Abschnitte **„Kurzbeschreibung"**
  (Einleitung unter dem README-Titel) und **„Shortcut-Tabelle"** (bisher
  Unterabschnitt der Kurzanleitung in `README.md`) werden in das Dokument
  `manual.md` überführt; daraus wird eine **Anleitung zum Programm skyview**
  aufgebaut. Gliederung von `manual.md`:
  - **Allgemein:** was macht das Programm (Randbedingungen, Auflösung,
    Dateiformate etc.)
  - **Oberfläche:** wie ist die Oberfläche aufgebaut
  - **Funktionen:** welche Funktionen machen was
  - **Einstellungen:** welche Einstellungen bewirken was
- **Versionsbezug:** Zukünftig werden alle Änderungen zu Funktionen und Bedienung
  unter Angabe der **Programmversionsnummer** geführt. `manual.md` ist eine
  Anleitung für die **aktuelle Version** — **keine Änderungshistorie** im Dokument
  mitführen.
- **Keine User-Entscheidungen** in `manual.md` (reine Bedienungsanleitung).
- **Menü Hilfe:** neuer Menüpunkt **„Handbuch"** (erster Eintrag im Menü Hilfe) zeigt
  die mit ausgelieferte Datei `manual.md` an (Markdown-Datei interpretieren /
  gerendert anzeigen).
- **Menü Hilfe → „Über skyview":** zusätzlicher Hinweis auf die **Lizenz** und ein
  **Link auf die Lizenzdatei** (Lieferartefakt der Installationsskripte, z. B.
  `/usr/share/doc/skyview/LICENSE`).

## Phase 15 — Debayering (Entmosaikieren von Bayer-Rohbildern)

**User-Entscheid 2026-12-29:** Neue Phase 15 „Debayering"; alle bisherigen Phasen
ab Phase 15 rücken um 1 nach hinten (Sternenerkennung 16, Tilt 17, Sättigung 18,
Synchronbetrieb 19, Curves 20, GHS 21, Arc-Sinus 22, Platesolve 23 — nach
User-Entscheid 2026-12-30 (MCP Server integration als neue Phase 16) aktuell:
Sternenerkennung 19, Tilt 20, Sättigung 21, Synchronbetrieb 22, Curves 23,
GHS 24, Arc-Sinus 25, Platesolve 26 — nach User-Entscheid 2026-12-30 (2.)
„MCP Server erweitert" als neue Phase 17 und User-Entscheid 2027-01-02
„MCP+Bildinfo" als neue Phase 18 rücken alle Phasen ab Phase 17 bzw. 18
um 1 nach hinten).
Reiner Spec-Eintrag — **keine Implementierung ohne Freigabe.** Constitution:
Kernprinzip 12 in `mission.md`.

- **Erkennung beim Einlesen:** Das Programm erkennt beim Einlesen anhand
  **Dateityp und Metadaten**, ob ein Bild bereits debayered ist (RGB) oder
  debayert werden kann (Mono-Rohdaten mit Bayer-/CFA-Muster).
- **Grundsatzentscheidung 2026-12-29 (fundamentaler Eingriff auf die Bilddaten):**
  Debayering ist ein fundamentaler Eingriff auf die Bilddaten/Bilddatei —
  Folgemanipulationen haben nur Gültigkeit auf das jeweilige Ursprungsbild
  (RGB bzw. Mono undebayert). **Die Umsetzung des Debayering erfolgt beim
  Einlesen auf `m_original`:** Ist Debayer aktiv, wird das **debayered Bild
  in `m_original` gespeichert**; ist Debayer inaktiv, das **Rohbild**.
  **Debayer wird nicht in die Änderungshistorie aufgenommen** (kein
  History-Eintrag in `m_original`). Debayer ist **keine Manipulation** und
  setzt **kein Dirty-Flag** (Kernprinzip 2/12) — bei nur Debayering und
  Bildwechsel erfolgt **keine Rückfrage auf Speicherung**.
- **Toggle-Button-Neuladen:** Wird der Toggle-Button Debayer betätigt, wird die
  **Bilddatei neu eingelesen** (mit der neuen Debayer-Vorgabe, auf `m_original`).
  Wurden auf den aktuellen Bilddaten Manipulationen durchgeführt, erfolgt
  zuvor eine **Rückfrage auf Verwerfen aller Änderungen**. Während einer
  laufenden Manipulation (MTF-Funktionsfenster offen) ist der Toggle **gesperrt**.
- **Einstellung:** Menü **Einstellungen → Allgemein → Sektion „Debayer"**:
  **Checkbox „debayer"** (Default **aus**, User-Entscheid 2026-12-29 (2.);
  QSettings-Keys bleiben, nur Label umbenannt) plus zwei persistent
  gespeicherte Dropdowns (QSettings):
  **Pattern** [Auto, RGGB, BGGR, GBRG, GRBG] (Auto = Pattern aus den Metadaten,
  manuelle Auswahl überschreibt Auto) und **Algorithmus** [RCD (Default),
  VNG4, AMAZE, AHD, DCB, HPHD, IGV, LMMSE, Fast Debayer]
  (User-Entscheid 2026-12-29 (2.)); zusätzlich eine **persistierte Checkbox
  für die User-Rückfrage bei aktivem Debayer, ob das Bild debayert werden
  soll** — die Antwort „Nein" gilt **nur für dieses eine Bild** (nicht
  dauerhaft).
- **Toggle-Button in der Werkzeugleiste** mit Shortcut **Strg+B**
  (User-Zustimmung gemäß globaler Shortcut-Regel): **nicht-persistentes**
  Umschalten Debayer / Nicht-Debayer (Neuladen der Datei); **ausgegraut, wenn
  kein Debayering möglich** (Bild bereits RGB oder keine Mosaik-Information
  vorhanden).
- **Toggle-Button-Reihenfolge in der Werkzeugleiste** (und Checkboxen unter
  Einstellungen → Allgemein → Werkzeugleiste): **Autostretch, Debayer,
  Histogramm, Clipping, Star Detection, DateinamenMenü** — alle Toggle-Buttons
  in derselben Größe.
- **Vorschlag Debayering-Erkennung:** FITS/XISF — Metadaten-Keywords
  (z. B. `BAYERPAT`, `COLORTYP`, `CFAPATTERN`, `XBAYROFF`/`YBAYROFF`) und
  Kanalzahl 1 → debayer-fähig, Pattern aus Keyword, sonst Auto; ARW über
  libraw — Rohdaten mit Bayer-Filter (`filters` ungleich 0, 3 Farben) →
  debayer-fähig; JPG/PNG/BMP/HEIF und TIFF — per Default bereits debayered
  (RGB), Ausnahme TIFF mit PhotometricInterpretation = CFA.
- **Debayer-Algorithmus:** persistierte Auswahl in Sektion „Debayer":
  **RCD (Default)**, VNG4, AMAZE, AHD, DCB, HPHD, IGV, LMMSE, Fast Debayer
  (User-Entscheid 2026-12-29 (2.)).
- **Testbilder:** `./testdata/linear-rgb-32f.fit` (RGB) und
  `./testdata/linear-ndb-16i.fits` (non-debayered) plus synthetisierte Bilder
  (Konsoleneingabe User 2026-12-29).

## Phase 16 (Release 0.16.0) — MCP Server integration ✅ abgeschlossen 2026-12-30

Umgesetzt auf Branch `feature/2026-12-30-phase16-mcp-server`
(`src/mcp/`: McpServer/McpBridge/McpTools/McpPathGuard, stdio + HTTP-Loopback
mit Endpoint-Registry und Instanznamen im Fenstertitel; 7 Tools; Build
`build-debug` grün, CTest 13/13 inkl. AG9-HTTP-Test; live per MCP-Client gegen
laufende Instanz geprüft). Manuelle Endprüfung AG8 (VS-Code-Copilot-Chat) siehe
`specs/2026-12-30-phase16-mcp-server/validation.md`.

**User-Entscheid 2026-12-30:** Neue Phase 16 „MCP Server integration"; alle
bisherigen Phasen ab Phase 16 rücken um 1 nach hinten (nach User-Entscheid
2026-12-30 (2.) „MCP Server erweitert" als neue Phase 17 und User-Entscheid
2027-01-02 „MCP+Bildinfo" als neue Phase 18 aktuell:
Sternenerkennung 19, Tilt 20, Sättigung 21, Synchronbetrieb 22, Curves 23,
GHS 24, Arc-Sinus 25, Platesolve 26). Konzept: `konzepte/MCP-Server.md`;
Kernprinzip 13 in `mission.md`. Reiner Spec-Eintrag — **keine Implementierung
ohne Freigabe.**

- **Anbindung/Transport:** skyview selbst ist der **MCP-Server** — **stdio**
  (JSON-RPC 2.0 über stdin/stdout) **und** bei aktivem MCP zusätzlich ein
  **HTTP auf 127.0.0.1** (Loopback, pro Instanz freier OS-Port, `/mcp`;
  User-Entscheid 2026-12-30) — damit können externe MCP-Clients eine **laufende
  Instanz** steuern, nicht nur eine vom Client gestartete. Umgesetzt mit dem
  C++-SDK **Neumann-Labs/mcp-cpp** (C++20, MCP-Protokollrevision 2025-11-25).
  skyview steuert **nur die laufende Instanz** (startet/beendet nichts außerhalb
  seiner selbst).
- **Sourcecode:** Der gesamte MCP-Server-Sourcecode liegt im Unterverzeichnis
  **`src/mcp/`** (alle MCP-Klassen/-Dateien dort; GUI-Code bleibt außerhalb).
- **Arbeitsverzeichnis-Regel (grundsätzliche Vorgabe):** Der MCP-Server darf **nur
  innerhalb und unterhalb des Arbeitsverzeichnisses** arbeiten — dateibezogene Zugriffe
  sind auf Pfade unterhalb des Arbeitsverzeichnisses beschränkt. Er darf **nie das
  Arbeitsverzeichnis selbst wählen**; die Wahl des Arbeitsverzeichnisses obliegt
  ausschließlich dem User (GUI).
- **Dokumentation:** Die MCP-Funktion wird in `manual.md` dokumentiert — Funktion und
  ein Bedienbeispiel (z. B. skyview aus der VS-Code-AI-Console bedienen).
- **Start-Schalter:** Menü **Einstellungen → MCP → Sektion „MCP Server"**: Checkbox
  **„An/Aus"**, persistiert via QSettings (Default **aus**). Bei „an" startet der
  MCP-Server zusammen mit skyview (stdio-Loop parallel zur GUI; GUI bleibt
  sichtbar, auf headless-Systemen Offscreen-Plattform möglich).
- **Plattformen:** Linux, Windows, macOS — stdio ist plattformneutral; Build, Unit-Tests
  (Qt Test/CTest) und CI laufen auf allen drei Plattformen.
- **MCP-Tools (Werkzeuge für die KI):**
  - **Toggle-Buttons bedienen** (nicht-persistente Toolbar-Toggles): **Autostretch**
    an/aus, **Debayer** an/aus, **Clipping** an/aus.
  - **Bildinhalt lesen:** `m_current`, `m_Process`, `m_original` — jeweils inklusive
    **Metadaten** und (bei `m_original`) der **Manipulationshistorie**.
  - **Kanalwahl:** Umschaltung der Anzeige **RGB / R / G / B**.
  - **Dateizugriff (beschränkt, User-Entscheid 2026-12-30):** **Einlesen** einer
    Bilddatei (`skyview_open_image`) und **„Speichern unter“**
    (`skyview_save_image_as`) — nur relative Pfade innerhalb/unterhalb des
    Arbeitsverzeichnisses; **nie die Quelldatei überschreiben** (bei existierender
    Zieldatei Fehler; Überschreiben nur per GUI-Rückfrage), nie außerhalb des
    Arbeitsverzeichnisses, nie das Arbeitsverzeichnis wechseln.
- **Absolute Sperre:** Der MCP-Server darf **niemals persistierte Einstellungen
  (QSettings) ändern** — ausschließlich nicht-persistierende Zustände (Toolbar-Toggles,
  Kanalwahl) und Lesezugriffe. Technisch abgesichert (MCP-Layer ruft nur
  `persist=false`-Pfade) und per Unit-Test verifiziert (QSettings nach MCP-Aufrufen
  unverändert).
- **Transparenz für den Entwickler (Mensch):** Die Schnittstelle ist menschenlesbar —
  selbsterklärende Tool-Namen und -Beschreibungen (JSON-Schema, de/en analog
  UI-Sprache), Dokumentation in `konzepte/MCP-Server.md`, Mitführung im
  Klassendiagramm `CLASS-DIAGRAM.md`.
- **Mitpflege:** MCP-Server und Schnittstelle werden **in jeder Entwicklungsphase
  mitgepflegt** — jede Erweiterung/Änderung der Schnittstelle bedarf eines
  User-Entscheids (Rückfrage-Regel, Datum im Spec) und wird automatisch in den
  MCP-Server eingepflegt (jede neue Phase liefert ihre MCP-Tools gleich mit).

## Phase 17 (Release 0.17.0) — MCP Server erweitert ✅ abgeschlossen 2027-01-01 (AG1–AG11, Releases 0.17.0–0.17.4)

**User-Entscheid 2026-12-30 (2.):** Neue Phase 17 „MCP Server erweitert"; alle
bisherigen Phasen ab Phase 17 rücken um 1 nach hinten (nach User-Entscheid
2027-01-02 „MCP+Bildinfo" als neue Phase 18 aktuell: Sternenerkennung 19,
Tilt 20, Sättigung 21, Synchronbetrieb 22, Curves 23, GHS 24, Arc-Sinus 25,
Platesolve 26). Reiner Spec-Eintrag — **keine Implementierung ohne Freigabe.**

Erweiterung der MCP-Schnittstelle (`src/mcp/`, Phase 16) um folgende
Funktionen. Es gelten dieselben harten Regeln wie in Phase 16: nur relative
Pfade innerhalb/unterhalb des Arbeitsverzeichnisses (`McpPathGuard`,
Symlink-Ziele müssen ebenfalls innerhalb auflösen), nie überschreiben, nie
persistierte Einstellungen ändern, nie das Arbeitsverzeichnis wählen;
Aufrufe asynchron auf den GUI-Thread delegiert.

- **Histogrammtransformation (MTF):** MTF-Parameter (Schwarzpunkt/Mitteltöne/
  Weißpunkt) lesen und setzen — analog „Anwenden"/OK im MTF-Fenster
  (Manipulation, Dirty-Flag wie GUI; keine Persistenz über MCP).
- **Bilddateiliste auslesen:** Liste der Bilddateien des Arbeitsverzeichnisses
  (Dateiname, ggf. Markierungszustand, Größe/Format) an die KI liefern —
  Nur-Lesezugriff, analog Bilddatei-Fenster (Phase 12).
- **Verzeichnisbaum auslesen:** Baum/Listing des Arbeitsverzeichnisses
  (Verzeichnisse + Bilddateien, rekursiv oder Ebene für Ebene) als
  Nur-Lesezugriff, damit die KI innerhalb des Arbeitsverzeichnisbaums
  navigieren kann.
- **Markierung setzen/lesen:** Markierungsmenge der Bilddateiliste per MCP
  setzen, aufheben und auslesen (analog Strg+Klick/Strg+Leertaste in der GUI) —
  Voraussetzung für alle Operationen auf der Markierungsmenge. Alternative
  (im Detail-Spec zu entscheiden): Operationen nehmen eine explizite
  Dateiliste als Argument statt der GUI-Markierung.
- **Bilddateiliste — Unterverzeichnis im Arbeitsverzeichnis anlegen.**
- **Bilddateiliste — markierte Bilddateien verschieben, kopieren, löschen und
  Softlink (Symlink) anlegen** (analog GUI: Verschieben Strg+V, Löschen Entf;
  Kopieren und Softlink als neue MCP-Operationen auf der Markierungsmenge).
- **Verzeichnisbaum innerhalb des Arbeitsverzeichnisses:** Verzeichnis anlegen
  und löschen (**rmdir nur bei leerem Verzeichnis** — rekursives Löschen von
  Verzeichnissen ist nicht vorgesehen; im Detail-Spec zu bestätigen).
- **Symlink (Softlink) innerhalb des Arbeitsverzeichnisbaums erstellen** — Ziel
  und Linkziel müssen innerhalb des Arbeitsverzeichnisses liegen.
  *Plattform-Hinweis:* Softlinks benötigen unter Windows das Privileg
  `SeCreateSymbolicLinkPrivilege` — ohne **Admin** nur mit aktiviertem
  **Entwicklermodus** (sonst `ERROR_PRIVILEGE_NOT_HELD`); Fehlerfall
  entsprechend spezifizieren.
  **Hinweis für `manual.md` (bei Umsetzung von Phase 17 aufzunehmen):** Die
  MCP-Symlink-Funktion und die Windows-Rechtevoraussetzung (Admin bzw.
  Entwicklermodus) sind im Handbuch zu dokumentieren.
- **Einzeldatei innerhalb des Arbeitsverzeichnisbaums:** verschieben,
  löschen, Softlink erstellen.
- **Kollisionsregel:** „nie überschreiben" gilt auch für Verschieben/Kopieren/
  Symlink auf ein existierendes Ziel → Fehler (isError), nie GUI-Rückfrage aus
  MCP heraus. Gleiches gilt für MTF bei Dirty-Flag: MCP löst keine
  GUI-Rückfrage aus; bei Dirty → Fehler oder definiertes Verhalten laut
  Detail-Spec.
- **MTF-Semantik:** `skyview_mtf_get` / `skyview_mtf_set` analog „Anwenden"
  (setzt Parameter, Dirty-Flag wie GUI); „OK"/„Abbrechen" des MTF-Fensters
  bleibt GUI vorbehalten — MCP persistiert nichts.
- Tool-NamenVorschlag: `skyview_mtf_get` / `skyview_mtf_set`,
  `skyview_fs_list` / `skyview_fs_tree`, `skyview_fs_mark`,
  `skyview_fs_mkdir`, `skyview_fs_rmdir`, `skyview_fs_move` / `_copy` /
  `_delete` / `_symlink` (Markierungsmenge), `skyview_file_move` / `_delete` /
  `_symlink` (Einzeldatei). Detail-Spec (Parameter, Fehlerfälle, GUI-Rückfragen bei
  Dirty/Löschen) vor Umsetzung anlegen.

**Abschluss 2026-12-30 (Branch `feature/2026-12-30-phase17-mcp-server-erweitert`,
Spec: `specs/2026-12-30-phase17-mcp-server-erweitert/`):** umgesetzt als AG1–AG9 —
MTF-Tools inkl. MTF-Session (`skyview_mtf_get/_set/_apply/_ok/_cancel`), Lese-Tools
(`skyview_fs_list/_tree/_mark`), Verzeichnis-Tools (`_mkdir/_rmdir`),
Dateioperationen (`skyview_fs_move/_copy/_delete/_symlink`,
`skyview_file_move/_delete/_symlink`) und **AG9 Root-Arbeitsverzeichnis**
(`DirGuard` mit Actor User/MCP, 3 neue Tools `skyview_set_working_dir`/
`_get_working_dir`/`_get_root_dir`, gesamt 24 Tools; GUI: Root-Button,
Doppelklick-Navigation, „..“ außerhalb Root). Build grün, CTest 13/13 PASS
(tst_mcpserver 23/23). Windows-CI-Fix: MSVC-C2139 bei `QCOMPARE` mit
nlohmann::json umgangen (explizite `.get<T>()`-Konvertierung im Test).
- **AG10 (2027-01-01, User-Entscheid 2027-01-01, umgesetzt, 0.17.3):**
  Verzeichnisregeln präzisiert — Standard-Verzeichnis (leer/`.` = letzte Sitzung/Pfad)
  mit Startverhaltens-Matrix: User-Start + MCP aus + leer → keine Aktivität; User-Start
  + MCP aktiv + leer → User-Prompt (Hinweis MCP aktiv) + Dialog zum Setzen des
  Standard-Verzeichnisses; MCP-Start (stdio `--mcp` oder http) + leer → Prompt +
  **Unterdrückung sämtlicher Datei-/Verzeichnisaktionen des MCP** (isError, bis der
  User per GUI ein Root setzt; GUI bleibt bedienbar). `.`/Pfad → Root = Arbeitsverzeichnis
  = letzter-Session-Root/Pfad; nicht mehr existierendes Verzeichnis → wie „leer“.
  Details in `specs/2026-12-30-phase17-mcp-server-erweitert/` (AG10), Kernprinzip 13
  (mission.md), `konzepte/MCP-Server.md` §3.1. Test: `ag17DirDefaultStartupAndSuppression`.
- **AG11 (2027-01-01, User-Entscheid 2027-01-01, umgesetzt, 0.17.4):** Root-Wahl
  präzisiert — nur **Root-Verzeichnis-Button**, **Menü Datei → Öffnen** und
  **CLI-Dateiargument** (`skyview <datei>` / „Öffnen mit") setzen Root =
  Arbeitsverzeichnis = Dateiverzeichnis und persistieren `dirguard/lastRoot`.
  **Klick im Bilddateifenster, `<`/`>`, Debayer-Neuladen und MCP-`open_image`
  setzen das Root nicht** (`openFile(…, setRoot=false)`; MCP änderte bisher
  implizit das Sitzungs-Root — behoben). Details in der Phase-17-Spec (AG11).
  Test: `ag17PanelOpenDoesNotSetRoot` (tst_mcpserver 25/25).

## Phase 18 — MCP + Bildinfo

**User-Entscheid 2027-01-02:** Neue Phase 18 „MCP+Bildinfo"; alle bisherigen
Phasen ab Phase 18 rücken um 1 nach hinten (Sternenerkennung 19, Tilt 20,
Sättigung 21, Synchronbetrieb 22, Curves 23, GHS 24, Arc-Sinus 25,
Platesolve 26). Reiner Spec-Eintrag — **keine Implementierung ohne Freigabe.**

### MCP-Schnittstelle: Histogramm auslesen

- **Neues MCP-Tool** `skyview_histogram_get` in `src/mcp/` (Erweiterung der
  MCP-Schnittstelle aus Phase 16/17): Liefert das Histogramm des aktuell
  angezeigten Bildes (`m_current`) an die KI.
- **Bittiefe wählbar:** Parameter `bits` — **16 (Default)** oder **8**.
  - 16 Bit: 65536 Bins (1 Bin pro 16-Bit-Wert), Wertebereich 0–65535.
  - 8 Bit: 256 Bins (Werte per >>8 aggregiert), Wertebereich 0–255.
- **Kanalinfo inklusive:** Das Tool liefert die Histogramme **pro Kanal**
  (R, G, B bei Farbbildern; bei Monobildern nur ein Kanal „L"/„Mono") —
  die Kanalinfo (Name, Farbe, Bins-Array) ist Bestandteil der Antwort.
  Entspricht der Anzeige der Histogramm-Leiste (Phase 6) bzw. des
  Histogramms im MTF-Fenster (Phase 5).
- Es gelten dieselben harten Regeln wie in Phase 16/17: nur Lesezugriff,
  keine Persistenzänderung, asynchrone Ausführung auf dem GUI-Thread.
- **Mitpflege:** Das Tool wird im `konzepte/MCP-Server.md` und im
  Klassendiagramm `CLASS-DIAGRAM.md` dokumentiert.

### Metadaten-Anzeige (Menü Information → Metadaten)

- **Neuer Menüpunkt** unter **Information → Metadaten** (Shortcut **Strg+M**,
  User-Entscheid 2027-01-02; die bisherige Belegung von Strg+M — Markieren
  des Dateinamens unter dem Marker im Bilddateifenster, Kernprinzip 10 —
  wechselt auf **Strg+Leertaste**). Der Dialog zeigt die Metadaten des
  aktuell angezeigten Bildes (`m_current`).
- **Sektion „Info" (oberste Sektion):** Allgemeine Daten zur Bilddatei —
  **Zeitstempel** (Datum/Uhrzeit der Datei, aus Dateisystem), **Dateigröße**
  (in Bytes/KB/MB lesbar), Dateiname, Dateipfad (relativ zum Arbeitsverzeichnis).
- **Sektion „Header":** Alle Informationen, die im Header der Bilddatei
  enthalten sind (formatabhängig, z. B. FITS-Keywords, XISF-Properties,
  TIFF-Tags, EXIF-Daten bei ARW/JPG). **Scrollbalken bei sehr vielen
  Einträgen** (vertikaler Scrollbalken rechts in der Sektion).
- Die Anzeige ist **Nur-Lese** — keine Bearbeitung der Metadaten.
- Der Dialog ist **nicht-modal** (Hauptfenster bleibt bedienbar).

### Werkzeugleiste: Bildinfo um Farbmodell erweitern

- Die **Anzeige-Kurzinfo** in der unteren Werkzeugleiste (Grid-Layout,
  Querschnitt; aktuell: HQ-Status-Badge, Bildpixel/Auflösung, Pixelformat)
  wird um die Information **Farbmodell** des aktuell angezeigten Bildes
  (`m_current`) ergänzt.
- **Farbmodell-Werte:** MONO, RGB, RGBA, CMYK, LAB, YCbCr.
- Anzeige als zusätzliches Label in der Kurzinfo (vertikaler Stapel,
  z. B. zwischen HQ-Badge und Bildpixel oder unter dem Pixelformat —
  genaue Position im Detail-Spec).

### MCP: stdio-Smoke-Test

- **Kleiner stdio-Test**, der `initialize` sendet und
  `serverInfo.name == "skyview"` in der Antwort erwartet; idealerweise in
  einem sauberen Container der Zieldistribution (Ubuntu/Debian-Paket +
  Qt-Abhängigkeiten), damit der Start von `skyview --mcp` durch einen
  MCP-Client (z. B. Mistral Desktop, headless ohne DISPLAY) reproduzierbar
  geprüft wird (User-Anweisung 2027-01-02, aus Backlog überführt).

### MCP: Rückfragen über den MCP-Server

- Bei Ausführung von MCP-Tools dürfen in skyview **alle Rückfragen
  (GUI-Dialoge) unterdrückt bzw. über den MCP-Server answered/abgebildet**
  werden — Ausnahme: die Wahl des Rootverzeichnisses bleibt GUI-only.
  Hintergrund: Im Headless-Betrieb (`skyview --mcp`, ab 0.17.7 offscreen)
  ist kein User am Fenster; heute blockieren z. B. Dirty-Rückfragen
  (`skyview_open_image`, Debayer-Neuladen) oder die Root-Aufforderung den
  Tool-Fluss (User-Anweisung 2027-01-02, aus Backlog überführt).

## Phase 19 — Sternenerkennung (Star Detection)

**User-Entscheid 2026-12-18:** Neue Phase 10; Tilt rückt auf Phase 11 direkt
im Anschluss; Synchronbetrieb und Sättigung tauschen (Phase 12/13); alle
weiteren Phasen +1. *(Verschoben auf Phase 19 durch User-Entscheide
2026-12-27/2026-12-28/2026-12-29, 2026-12-29 (Debayering als neue Phase 15),
2026-12-30 (MCP Server integration als neue Phase 16) und 2026-12-30 (2.)
(MCP Server erweitert als neue Phase 17) und 2027-01-02 (MCP+Bildinfo als
neue Phase 18), siehe Phasen 11–18.)*

- **Sternenerkennung** an **linearen und gestreckten Bildern** (Auswertung am
  aktuell angezeigten Bild, analog Clipping User-Entscheid 2026-12-18):
  lokale Peak-Detection, dann Vermessung der erkannten Sterne.
- **Vermessung pro Stern:** FWHM, HFR (Half Flux Radius), Elongation
  (Achsenverhältnis), Roundness, Peak-Helligkeit, SNR, Hintergrundpegel.
- **Aggregierte Statistik:** Sternanzahl, mittlere Helligkeit, Helligkeitsverteilung
  (Histogramm der Sternhelligkeiten), mittlere FWHM/HFR/Elongation.
- Ausgabe als Overlay (Markierung erkannter Sterne) und/oder Messtabelle;
  Details siehe eigene Spec (anzulegen unter `specs/`).
- Der Toolbar-Button **Sterne-Detection** (Phase 8, Icon Stern, Strg+Shift+S)
  schaltet diese Funktion an/aus.

## Phase 20 — Tilt

- Tilt: Verkippung aus der Geometrie der Sterne berechnen (lokale Peak-Detection
  aus Phase 19) und als Rechteck-Overlay anzeigen.

## Phase 21 — Sättigung

- Sättigung als Funktionsfenster mit „OK“ und „Abbrechen“ (Skalierungsfaktor
  0–200 %); setzt das Dirty-Flag (Manipulation). Das Funktionsfenster
  schließt sich nach „OK“ oder „Abbrechen“.

## Phase 22 — Synchronbetrieb mehrerer Instanzen

- Mehrere Instanzen mit verschiedenen Bilddateien synchronisieren; Teilnehmer
  sind auswählbar.
- Masterinstanz ist die erste Instanz, die in den Synchronbetrieb geschaltet
  wird.
- ViewSync: Bildausschnitt in Position und Größe sowie Programm-Fenstergröße
  synchronisieren.
- ProcSync: alle Manipulationen der Masterinstanz am temporär bearbeiteten Bild
  synchronisieren.

## Phase 23 — Curves Transformation

- Curves Transformation als Funktionsfenster mit „OK“ und „Abbrechen“;
  das Funktionsfenster schließt sich nach „OK" oder „Abbrechen".

## Phase 24 — Generalised Hyperbolic Stretch (GHS)

- GHS als Funktionsfenster mit „OK" und „Abbrechen"; das Funktionsfenster
  schließt sich nach „OK" oder „Abbrechen".

## Phase 25 — Arc-Sinus-Transformation

- Arc-Sinus-Transformation als Funktionsfenster mit „OK" und „Abbrechen";
  das Funktionsfenster schließt sich nach „OK" oder „Abbrechen".

## Phase 26 — Platesolve

- Platesolve: Himmelskoordinaten ermitteln (online via astrometry.net, mit
  manuellem RA/Dec-Fallback), Objekte über die Kataloge (Messier, NGC, IC, LDN,
  SH2 — eingebettete Katalogdatei im Repo) identifizieren und per Kreis-Overlay
  markieren und beschriften.

## Backlog

Sammlung offener Anforderungen/Wünsche (siehe Backlog-Regel im Querschnitt).
Sukzessive Überführung in Phasen durch Vibe-Vorschlag mit Rückfrage oder
User-Anweisung.

- **Bildbearbeitung: Ausschneiden (Crop)** — Bild auf einen wählbaren
  Rechteck-Ausschnitt zuschneiden; setzt Dirty-Flag (Manipulation).
- **Bildbearbeitung: Rotation** — frei (beliebiger Winkel) und fest
  (90°/180°/270°); setzt Dirty-Flag (Manipulation).
- **Bildbearbeitung: Spiegeln** — horizontal und vertikal; setzt Dirty-Flag
  (Manipulation).
- **Ausgestaltung Werkzeugmenü** — Inhalt des Werkzeugmenü-Buttons (Phase 8,
  Icon Pinsel) festlegen und umsetzen.
- **Pixelmathematik** — Bildpunkt-Rechenoperationen (z. B. Addition,
  Subtraktion, Multiplikation, Division mit Konstante oder zweitem Bild) auf
  die 16-Bit-Pipeline; setzt Dirty-Flag (Manipulation).
- **Preview Bilddateien im Arbeitsverzeichnis** — kleine Vorschaubilder
  (Thumbnails) der Bilddateien im Arbeitsverzeichnis anzeigen, z. B. als
  Popup/Overlay beim Bildwechsel oder in einem eigenen Panel.
- **Detail-Spec Sternenerkennung anlegen** (Phase 19): Peak-Detection-Algorithmus
  + Schwellen, FWHM/HFR/Elongation-Berechnung, Ausgabeformat (Overlay vs.
  Messtabelle), Performance bei großen Bildern. Ohne Spec nicht umsetzbar.
- **Detail-Spec Tilt anlegen** (Phase 20): Formel aus Stern-Positionen,
  Toleranzen, Rechteck-Overlay-Darstellung; baut auf Phase 19 auf.
- **Protokoll für Multi-Instanz-Sync spezifizieren** (Phase 22 + tech-stack.md
  Architektur): Transport zwischen Instanzen (TCP/LocalSocket/…),
  Nachrichtenformat für ViewSync/ProcSync, Master-Election. Ohne Protokoll
  keine Umsetzung möglich.


