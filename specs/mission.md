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

## Erfolg sieht so aus

Der User öffnet ein Astronomiebild, bearbeitet es temporär mit den
Stretch-Funktionen, sieht Histogramm, Platesolve- und Tilt-Informationen und
speichert das Ergebnis erst, wenn er es ausdrücklich möchte.
