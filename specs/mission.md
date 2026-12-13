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

## Erfolg sieht so aus

Der User öffnet ein Astronomiebild, bearbeitet es temporär mit den
Stretch-Funktionen, sieht Histogramm, Platesolve- und Tilt-Informationen und
speichert das Ergebnis erst, wenn er es ausdrücklich möchte.
