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
6. **Bedienungsanleitung in der README (2026-12-19).** In der `README.md` unter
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
   in roadmap.md Phase 12 wird eine bessere Variante analysiert und umgesetzt.

## Erfolg sieht so aus

Der User öffnet ein Astronomiebild, bearbeitet es temporär mit den
Stretch-Funktionen, sieht Histogramm, Platesolve- und Tilt-Informationen und
speichert das Ergebnis erst, wenn er es ausdrücklich möchte.
