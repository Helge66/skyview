# skyview — Mission

## Was skyview ist

skyview ist ein Bilddatei-Viewer zur vorwiegend Darstellung von
Astronomiebilddateien. Langfristig sollen alle Bildformate eingelesen, angezeigt
und bearbeitet werden können (FIT, XISF, HEIF, TIFF, JPG, PNG, BMP, ARW) — sowohl
Mono- als auch Farbbilddateien, inklusive der in der Datei enthaltenen Metadaten.

## Kernprinzipien

1. **Temporär und destruktiv.** Bilddateien werden eingelesen und nur temporär
   manipuliert. Änderungen werden erst durch explizites Speichern des Users
   wirksam — destruktiv, aber nachträglich änderbar. Wird ein neues Bild geladen,
   während ungespeicherte Manipulationen vorliegen, erfolgt eine Rückfrage an den
   User.
2. **Autostretch ist keine Manipulation.** Die automatische
   Histogramm-Transformation (Autostretch) gilt nicht als Manipulation der
   Bilddatei: Sie wird nie mitgespeichert und löst keine Speicher-Rückfrage aus.
   Optional kann sie vor dem Speichern explizit auf das Bild angewendet werden.
3. **Der User behält die Kontrolle.** Nichts wird ohne seine Zustimmung
   überschrieben oder gespeichert: Weder ungespeicherte Änderungen noch das
   Überschreiben einer vorhandenen Datei erfolgen ohne Rückfrage.
4. **Dateiauswahl mit Formatfilter.** Bei der Auswahl einer Bilddatei wird
   ein Filter der möglichen Bildformate (Extension) verwendet. Dieser Filter
   muss während der Auswahl auf alle Formate (*) umstellbar sein.
5. **Verlustfreiheit in der Bearbeitungskette.** Vom Einlesen über das
   Bearbeiten bis zum Ausgeben/Speichern darf kein Verlust in Auflösung oder
   Qualität der Bildinformationen auftreten. Einzige Ausnahme ist die Anzeige
   auf dem Monitor, die durch den Monitor vorgegeben ist.
   Präzisierung (2026-12-24): Die Anzeige-Kurzinfo in der Werkzeugleiste
   (Bildpixel/Pixelformat) zeigt **Auflösung und Bittiefe/Datentyp der
   eingelesenen Quelldatei** — auch wenn intern mit einer anderen Bittiefe
   gearbeitet wird (z. B. 8-Bit-JPEG intern 16 Bit → Anzeige „8 Bit Int").
   Präzisierung (2026-12-24, Speichern): **„Speichern"** schreibt die Bilddaten
   verlustfrei **exakt im Einleseformat und Pixelformat der Quelldatei**
   (gleiche Auflösung); liegt intern eine andere Bittiefe vor (z. B.
   Float32-Quelle mit HQ aus → intern 16 Bit), wird beim Schreiben in das
   Quell-Pixelformat konvertiert. **„Speichern unter…"** erlaubt die wahlfreie
   Speicherung in allen unterstützten Dateiformaten (fit, tiff, xisf, heif, jpg,
   png, bmp, arw) mit wählbarem Pixelformat (z. B. 16 Bit Int, 32 Bit Float),
   soweit das gewählte Format es unterstützt — Auflösung und Bildinhalt bleiben
   unverändert (kein Resampling). Default ist immer das Einleseformat und
   Einlese-Pixelformat des Bildes; ist für ein Dateiformat keine Pixelformat-Wahl
   möglich (z. B. JPEG/BMP/HEIF/ARW nur 8 Bit), ist die Auswahl **inaktiv**
   (User-Entscheid 2026-12-24).
   Präzisierung (2026-12-24, Pixelwertanzeige): Die Pixelwertanzeige in der
   Werkzeugleiste liest die Farbwerte **aus dem Dokument in voller Präzision**
   (nicht aus dem 8-Bit-Anzeigebild): 16-Bit-Pipeline /65535, HQ-Float (FPx4)
   direkt aus [0,1] (kein /65535); Anzeige relativ 0,000–1,000 mit 3
   Nachkommastellen in beiden Modi; bei Autostretch/MTF die Werte des
   aktuell angezeigten (gestreckten) Bildes.
   Präzisierung (2026-12-17): Die 16-Bit-Pipeline quantisiert jede Streck-Ausgabe
   auf 16-Bit-Ganzzahlen; **iteratives Strecken auf Basis dieser Ganzzahlen
   führt zu Qualitätsverlusten durch die Auflösungsbegrenzung** (die
   Quantisierung kumuliert mit jeder Anwendung). Autostretch wird daher immer
   auf das unveränderte Original angewendet, nie auf ein gestrecktes
   Zwischenprodukt.
6. **Bedienungsanleitung (2026-12-19; ab Phase 14 in `manual.md`, siehe
   Kernprinzip 11).** Bis Phase 14 in der `README.md` unter
   `## Kurzanleitung` wird eine kurze, für Menschen lesbare Beschreibung der
   Bedienung von skyview geführt. **Jede Änderung, die eine neue Bedienung
   durch den Anwender erfährt (neue Features, Menüs, Shortcuts,
   UI-Verhalten), wird dort sofort dokumentiert** — die Kurzanleitung ist
   immer aktuell zu halten (siehe auch `roadmap.md` Querschnitt).
7. **Manipulationshistorie und deterministische Rekonstruktion
   (User-Entscheid 2026-12-27, Details in roadmap.md Phase 11):**
   - `m_current` (`std::unique_ptr<ImageDocument>`) enthält das **aktuelle Bild**;
     bestätigte Manipulationen (Funktionsfenster verlassen mit „OK" oder
     „Anwenden") werden auf dieses Objekt angewendet.
   - `m_Process` (`std::unique_ptr<ImageDocument>`) enthält das Bild **während**
     einer Manipulation (z. B. Schieberegler Mittelton bei der MTF-Transformation)
     und wird währenddessen im Bild-Fenster angezeigt.
   - `m_original` — **von `ImageDocument` abgeleitete Klasse** — speichert das
     **Originalbild (eingelesene Datei)** plus die **chronologische Liste der
     klassifizierten Manipulationen (mit Parametern)** (Streckung, Sättigung,
     Crop etc.). Durch Anwendung der gespeicherten Manipulationen auf das
     Originalbild muss sich das bearbeitete Bild in `m_current`
     **deterministisch** erzeugen lassen (Replay inkl. derselben Quantisierung
     pro Schritt).
   - Wird ein **neues Bild eingelesen, wird die Änderungshistorie gelöscht**.
   - Menü **Funktionen → erster Eintrag „Historie"**: chronologische Anzeige aller
     Änderungen; „Anwenden" am gewählten Änderungsstand erzeugt das Bild in
     `m_current` bis zu diesem Stand und löscht die jüngere Historie; „Schließen"
     schließt das Menü.
   - **Autostretch (User-Entscheid 2026-12-27, ergänzt 2026-12-27):** Autostretch
     allein ist **nicht Teil der Manipulationshistorie** und wird nie
     mitgespeichert (Kernprinzip 2 bleibt bestehen). **Wird jedoch bei
     eingeschaltetem Autostretch eine Transformation auf Basis des gestreckten
     Bildes durchgeführt und angewendet (OK/Anwenden), wird der Autostretch als
     eigener History-Eintrag (Typ „Autostretch" mit den verwendeten Auto-Parametern,
     verkettet/ung verkettet) vor den Transformations-Einträgen aufgenommen** —
     damit bleibt das Replay deterministisch. Beim Replay wird der Autostretch auf
     das **Originalbild** angewendet (nie auf ein gestrecktes Zwischenprodukt).
     Zur Anzeigezeit wird Autostretch auf das aktuell bearbeitete Bild (`m_current`)
     angewendet — auch wenn dieses bereits gestreckt wurde (hebt die Präzisierung
     2026-12-17 zu Kernprinzip 5 in diesem Punkt auf).

8. **Histogramm-Anzeigequalität (User-Entscheid 2026-12-27):** Der Kammfilter
   gegen den Kammeffekt in der Histogramm-Anzeige ist **reine Anzeige** — die
   Rohdaten (Tooltip) bleiben ungefiltert. Der bisherige D-Medianfilter (Fenster 3,
   wirkt nach dem Pooling auf die Pixelspalten) verhält sich nicht wie gewünscht;
   in roadmap.md Phase 13 wird eine bessere Variante analysiert und umgesetzt.
   **Ergänzung (User-Entscheid 2026-12-27, Phase 13):** Die **X-Achse** des
   Histogramms bleibt **linear** — eine kurzzeitig umgesetzte log2-Skalierung
   („Log2 (X-Achse)") wurde auf User-Entscheid 2026-12-27 wieder entfernt
   (Constitution, Specs, Source, Tests). Optional kann die X-Achse **in
   Helligkeitsstufen beschriftet** werden — Checkbox **„Helligkeitsstufen
   (X-Achse)“** unter Einstellungen → Overlay → Sektion „Histogramm", **Default
   aus**, persistiert (`overlay/histogramXLabels`); 10 Teilstriche, linear
   (0, 7282, …, 65535). Gilt für die Histogramm-Leiste im Hauptfenster; das
   Histogramm im MTF-Funktionsfenster behält seine eigene Log10-Y-Steuerung.
9. **Bilddatei-Fenster (optional, rechts) (User-Entscheid 2026-12-27):** Optional
   wird rechts ein Fenster mit den **Bilddateien des Arbeitsverzeichnisses**
   angezeigt, gefiltert auf die von skyview anzeigbaren Formate (FIT, XISF,
   HEIF, TIFF, JPG, PNG, BMP, ARW). Die Liste ist **sortierbar** (Name,
   Dateityp), mit **Laufbalken rechts**; die **Markierung** zeigt auf den Namen
   des aktuell angezeigten Bildes und ist **synchron mit den Bildwechsel-Buttons
   `<`/`>`**. Auswahl per Mauszeiger in der Liste lädt die gewählte Datei ein.
   Sichtbarkeit: **persistiert** als Checkbox unter Einstellungen → Allgemein
   (analog der „Werkzeugleiste"-Persistierung), plus **Toggle-Button mit
   Bilddatei-Icon** in der Werkzeugleiste und Shortcut **Strg+F**
   (neue Belegung gemäß globaler Shortcut-Regel, User-Entscheid 2026-12-27).
   **User-Entscheid 2026-12-27 (Phase 13):** Die Bildwechsel-Buttons `<`/`>`
   erhalten die Shortcutkeys **Pfeiltaste links (←)** und **Pfeiltaste rechts
   (→)** — ausdrücklich genehmigte Ausnahme von der globalen Shortcut-Regel
   (roadmap.md Querschnitt: nur Strg/Alt/Shift + Taste oder F1–F12); die Belegung
   ist in der Shortcut-Tabelle gepflegt (ab Phase 14 in `manual.md`, bis dahin
   `README.md`; siehe Kernprinzip 11), der Hinweis erscheint
   im Tooltip der Buttons.
10. **Bilddateifenster: Markieren, Löschen, Verschieben (User-Entscheid
   2026-12-28, Details in roadmap.md Phase 12):** Das Bilddatei-Fenster
   (Kernprinzip 9) erhält eine eigene Menüleiste mit einem **Lösch-Button
   (Icon)** und einem **Verschiebe-Button (Icon)**. **Strg + linke Maustaste**
   auf einen Dateinamen in der Liste toggelt die Markierung dieser Bilddatei;
   **Strg+Leertaste** toggelt die Markierung des **Dateinamens unter dem Marker**
   (Korrektur 2026-12-29; Marker per Pfeiltasten ↑/↓ oder Maus bewegbar,
   unabhängig vom angezeigten Bild; Strg+Ziehen markiert alle überfahrenen
   Dateinamen; User-Entscheid 2027-01-02: Strg+M wechselt auf Strg+Leertaste,
   da Strg+M für Metadaten-Anzeige (Information → Metadaten, roadmap.md
   Phase 18) benötigt wird). Markierte Dateien sind in der Liste **deutlich unterscheidbar
   vom Marker des angezeigten Bildes** hervorgehoben; beim **Wechsel des
   Arbeitsverzeichnisses werden alle Markierungen demarkiert**. Die Menüleiste
   des Bilddateifensters hat drei Buttons (Arbeitsverzeichnis wählen /
   Verschieben / Löschen; Verschieben und Löschen **ausgegraut, solange nichts
   markiert**); per **rechter Maustaste** öffnet sich ein Kontextmenü (Alle
   markieren / Alle entmarkieren / Löschen… / Verschieben… der Einzeldatei
   unter dem Cursor). **Löschtaste (Entf)** im Bilddateifenster löscht nach
   **Rückfrage** (positive Bestätigung erforderlich) die markierten
   Bilddateien; **Strg+V** (Verschiebetaste) öffnet einen Dialog zur Wahl des
   Zielordners (Anlegen eines neuen Verzeichnisses per rechter Maustaste
   möglich) und verschiebt die markierten Bilddateien dorthin. Sind keine
   Dateien markiert, passiert nichts außer einem kurzen Hinweis
   (User-Entscheid 2026-12-28).

11. **Dokumentation: Handbuch `manual.md` und Hilfe-Menü (User-Entscheid 2026-12-29,
   Details in roadmap.md Phase 14):** Die Bedienungsanleitung lebt im Dokument
   `manual.md` (Gliederung: Allgemein / Oberfläche / Funktionen / Einstellungen);
   Änderungen an Funktionen und Bedienung werden mit **Programmversionsnummer**
   geführt (Anleitung für die aktuelle Version, keine Änderungshistorie, keine
   User-Entscheidungen im Dokument). Menü **Hilfe** erhält als ersten Eintrag
   **„Handbuch"** (zeigt die ausgelieferte `manual.md` gerendert an); **„Über
   skyview"** nennt die **Lizenz** und verlinkt die **Lizenzdatei** (Lieferartefakt
   der Installationsskripte).

12. **Debayering (User-Entscheid 2026-12-29, Details in roadmap.md Phase 15;
    Grundsatzentscheidung 2026-12-29 — fundamentaler Eingriff auf die Bilddaten):**
   Beim Einlesen wird anhand **Dateityp und Metadaten** erkannt, ob ein Bild
   bereits debayered ist (RGB) oder debayert werden kann (Mono-Rohdaten mit
   Bayer-/CFA-Muster). Debayering ist ein **fundamentaler Eingriff auf die
   Bilddaten/Bilddatei**: Folgemanipulationen haben nur Gültigkeit auf das
   jeweilige Ursprungsbild (RGB bzw. Mono undebayert). **Die Umsetzung des
   Debayering erfolgt beim Einlesen auf `m_original`:** Ist Debayer aktiv,
   wird das **debayered Bild in `m_original` gespeichert**; ist Debayer
   inaktiv, das **Rohbild**. **Debayer wird nicht in die Änderungshistorie
   aufgenommen** (kein History-Eintrag in `m_original`). Debayer ist
   **keine Manipulation** (Kernprinzip 2 analog): kein Dirty-Flag, keine
   Speicher-Rückfrage beim Bildwechsel. Wird der **Toggle-Button Debayer**
   betätigt, wird die **Bilddatei neu eingelesen** (mit der neuen
   Debayer-Vorgabe); wurden auf den aktuellen Bilddaten Manipulationen
   durchgeführt, erfolgt zuvor eine **Rückfrage auf Verwerfen aller Änderungen**.
   Während einer laufenden Manipulation (MTF-Funktionsfenster offen) ist der
   Toggle-Button **gesperrt**. Einstellung unter **Einstellungen → Allgemein →
   Sektion „Debayer"**: Checkbox **„debayer"** (Default aus; QSettings-Keys
   bleiben bestehen, nur das Label heißt „debayer") + persistierte Dropdowns
   Pattern [Auto, RGGB, BGGR, GBRG, GRBG] und Algorithmus [RCD (Default),
   VNG4, AMAZE, AHD, DCB, HPHD, IGV, LMMSE, Fast Debayer] + persistierte
   Checkbox für die **User-Rückfrage bei aktivem Debayer, ob das Bild debayert
   werden soll** (die Antwort „Nein" gilt **nur für dieses eine Bild**, nicht
   dauerhaft); alles persistiert via QSettings. Zusätzlich **nicht-persistenter
   Toggle-Button in der Werkzeugleiste** (Shortcut **Strg+B**), ausgegraut,
   wenn kein Debayering möglich (bereits RGB / keine Mosaik-Information).
   **Toggle-Button-Reihenfolge in der Werkzeugleiste** (und Checkboxen unter
   Einstellungen → Allgemein → Werkzeugleiste): **Autostretch, Debayer,
   Histogramm, Clipping, Star Detection, DateinamenMenü** — alle Toggle-Buttons
   in derselben Größe.

13. **MCP-Server-Schnittstelle (User-Entscheid 2026-12-30, Details in roadmap.md
    Phase 16 und `konzepte/MCP-Server.md`):** skyview kann als **MCP-Server**
    (stdio-Transport plus — bei aktivem MCP — HTTP auf 127.0.0.1 (Loopback);
    JSON-RPC 2.0, C++-SDK Neumann-Labs/mcp-cpp;
    User-Entscheid 2026-12-30) von einer KI angesteuert werden. Der MCP-Client
    startet skyview als Subprozess (stdio) oder hängt sich per HTTP-Loopback an
    eine **laufende Instanz**; skyview steuert **nur die laufende Instanz**.
    **Headless (2027-01-02, Phase 17):** Start per CLI-Flag `--mcp` (Subprozess
    eines MCP-Clients, z. B. Mistral Desktop) läuft **headless** — in
    `main.cpp` wird vor dem `QApplication` `QT_QPA_PLATFORM=offscreen` gesetzt
    (`qputenv`), das Fenster bleibt unsichtbar und kein DISPLAY ist nötig;
    nur das Flag schaltet um, der GUI-Start (auch mit MCP-Checkbox an) bleibt
    unberührt. Start-Schalter: persistierte Checkbox
    **Einstellungen → MCP → Sektion „MCP Server"** (An/Aus, Default aus).
    **Erlaubte MCP-Tools:** Toggle-Buttons **Autostretch, Debayer, Clipping**
    bedienen (nicht-persistente Toolbar-Toggles); Bildinhalt **`m_current`,
    `m_Process`, `m_original` lesen** (inkl. Metadaten und Manipulationshistorie
    bei `m_original`); **Kanalwahl RGB/R/G/B** umschalten; **Einlesen und
    „Speichern unter“** von Bilddateien (nur relative Pfade innerhalb/unterhalb
    des Arbeitsverzeichnisses, nie Quelldatei überschreiben, nie Arbeitsverzeichnis
    wählen). Der gesamte
    MCP-Sourcecode liegt in **`src/mcp/`**. **Arbeitsverzeichnis-Regel:** Der
    MCP-Server darf **nur innerhalb und unterhalb des Arbeitsverzeichnisses**
    arbeiten und **nie das Arbeitsverzeichnis selbst wählen** — die Wahl des
    Arbeitsverzeichnisses obliegt ausschließlich dem User (GUI). Die Funktion ist
    in `manual.md` dokumentiert (inkl. Bedienbeispiel).
    **Verzeichnismodell und Startverhalten (User-Entscheid 2027-01-01, Phase 17
    AG10/AG11):** Drei
    Verzeichnisebenen — **Standard-Verzeichnis** (persistiertes Feld Einstellungen →
    Allgemein → Bilddateien: `leer` = keine Auswahl, `.` = Root-Verzeichnis der letzten
    Sitzung dieser Instanz, sonst direkter Pfad), **Root-Verzeichnis** (nur User per GUI:
    Button „Root-Verzeichnis wählen" oder Datei öffnen; nie per MCP) und
    **Arbeitsverzeichnis** (Basis aller relativen Dateioperationen von User und MCP;
    bei Root-Wahl = Root; wechselbar durch User im Bilddateifenster und durch MCP
    innerhalb des Root-Baums). **Root-Wahl (User-Entscheid 2027-01-01):** Nur
    Root-Verzeichnis-Button, Menü Datei → Öffnen und CLI-Dateiargument setzen das
    Root (und persistieren `lastRoot`); Klick im Bilddateifenster, `<`/`>`,
    Debayer-Neuladen und MCP-open nicht. **Startverhalten:** User-Start mit deaktiviertem MCP und
    leerem Standard-Verzeichnis → keine Aktivität; User-Start mit aktivem MCP und leerem
    Standard-Verzeichnis → Aufforderung an den User zum Setzen des Standard-Verzeichnisses
    (Hinweis MCP-Server aktiv) und Öffnen des Dialogs zum Setzen des Standard-Verzeichnisses
    (Verzeichnisauswahldialog neben dem Feld in den Einstellungen); MCP-Start (stdio via
    `--mcp` oder http in der laufenden Instanz) mit leerem Standard-Verzeichnis → dieselbe
    Aufforderung, zusätzlich sind **sämtliche Datei-/Verzeichnisaktionen des MCP
    unterdrückt** (isError „kein Root-Arbeitsverzeichnis gesetzt"), bis der User per GUI
    ein Root setzt — die GUI bleibt voll bedienbar. Bei `.` → Root der letzten Sitzung,
    bei Pfad → dieser Pfad, jeweils als Root **und** Arbeitsverzeichnis; existiert das
    aufgelöste Verzeichnis nicht mehr, wird es wie `leer` behandelt.
    **Root-Arbeitsverzeichnis-Regel (User-Entscheid 2026-12-30, Phase 17):**
    Es gibt zwei Verzeichnisebenen — das **Root-Arbeitsverzeichnis** (höchstes
    wählbares Verzeichnis) und das **Arbeitsverzeichnis** (gleich oder ein
    Unterverzeichnis des Root). Das Root-Arbeitsverzeichnis wird
    **ausschließlich durch User-Auswahl an der Oberfläche** gesetzt: Button
    **„Root-Verzeichnis wählen"** im Bilddateifenster (ersetzt den früheren
    Arbeitsverzeichnis-Dialog) oder **Menü Datei → Öffnen** bzw.
    **CLI-Dateiargument** (`skyview <datei>`, z. B. „Öffnen mit" aus dem
    Dateibrowser) — dann wird das Verzeichnis der geöffneten Bilddatei Root
    **und** Arbeitsverzeichnis und als `dirguard/lastRoot` persistiert.
    **Klick auf eine Datei im Bilddateifenster, Bildwechsel `<`/`>` und
    Debayer-Neuladen setzen das Root nicht** (User-Entscheid 2027-01-01);
    ebenso setzt MCP das Root nie (auch `skyview_open_image` ändert das Root
    der Sitzung nicht). Das MCP-Tool darf das Root **niemals** wählen. Das Arbeitsverzeichnis darf durch User
    (Doppelklick auf Verzeichniseintrag bzw. „.." im Bilddateifenster) und MCP
    gewechselt werden, aber nur **gleich oder unterhalb des Root**; im Root
    wird kein „.." angezeigt. Alle Datei-/Verzeichniszugriffe laufen über
    **eine zentrale Prüffunktion mit Actor-Parameter (`User`/`Mcp`)**
    (`DirGuard`, Nachfolger von `McpPathGuard`): MCP-Dateioperationen
    (Einlesen, Speichern, Speichern unter, Einzel-/Mehrfachdateioperationen)
    dürfen nur innerhalb des Root-Baums arbeiten (Pfade relativ zum
    Arbeitsverzeichnis, kanonisches Ergebnis innerhalb Root); User-Zugriffe
    über GUI-Dialoge sind frei, Datei/Öffnen setzt dabei Root neu, Speichern
    unter außerhalb des Root wird abgelehnt. Default für Root und
    Arbeitsverzeichnis: persistiertes Feld unter **Einstellungen →
    Allgemein → Bilddateien** (` leer` = keine Auswahl, `.` = Verzeichnis
    der letzten Session, sonst direkter Pfad). Wird das Root extern
    gelöscht/umbenannt, sind Root und Arbeitsverzeichnis leer. **Absolute Sperre:**
    Der MCP-Server darf **niemals persistierte Einstellungen (QSettings) ändern** —
    ausschließlich nicht-persistierende Zustände und Lesezugriffe (technisch
    abgesichert und per Unit-Test verifiziert). **Transparenz:** Die Schnittstelle
    ist für den Entwickler (Mensch) lesbar (selbsterklärende Tool-Namen/-Beschreibungen,
    Doku in `konzepte/MCP-Server.md`, `CLASS-DIAGRAM.md` aktuell). **Mitpflege:**
    MCP-Server und Schnittstelle werden in **jeder Entwicklungsphase mitgepflegt** —
    jede Änderung der Schnittstelle bedarf eines User-Entscheids und wird
    automatisch in den MCP-Server eingepflegt. **Plattformen:** Linux, Windows,
    macOS (stdio ist plattformneutral; Build/Tests/CI auf allen drei Plattformen).

## Erfolg sieht so aus

Der User öffnet ein Astronomiebild, bearbeitet es temporär mit den
Stretch-Funktionen, sieht Histogramm, Platesolve- und Tilt-Informationen und
speichert das Ergebnis erst, wenn er es ausdrücklich möchte.
