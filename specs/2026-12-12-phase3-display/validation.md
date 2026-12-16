# Validation — Phase 3 (Release 0.3.0): Anzeige

Datum: 2026-12-12
Branch: `feature/2026-12-12-phase3-display`

Legt fest, wie die Implementierung dieser Phase erfolgreich geprüft wird.
Referenzen: `../mission.md`, `../roadmap.md` (Phase 3 + Querschnitt),
`../tech-stack.md` (inkl. § Architektur), sowie `requirements.md` und
`plan.md` in diesem Verzeichnis.

## Muss-Kriterien (alle müssen erfüllt sein)

1. **Build und Tests:** Projekt kompiliert per CMake fehlerfrei; alle
   Unit-Tests (CTest) bestanden, lokal und in der CI grün auf allen drei
   Plattformen (`../tech-stack.md` „Test und Validierung").
2. **Gleichachsige Skalierung:** Das Bild wird an die Fenstergröße skaliert,
   das Seitenverhältnis bleibt erhalten (keine Verzerrung) — geprüft per
   Unit-Test der Skalierungsfunktion und manuell mit Bildformaten
   unterschiedlicher Ratio (quer/hoch/quadratisch). ✅ manuell geprüft
   2026-12-12, erfüllt.
3. **Skalierung bei Fenstergrößenänderung:** Ändert der User die
   Fenstergröße, wird das Bild passend neu skaliert. ✅ manuell geprüft
   2026-12-12, erfüllt.
3a. **Zentrierung + Scrollbalken beim Einlesen:** Passt ein eingelesenes
   Bild nicht in das Anzeigefenster, wird es in der Achse, in der es nicht
   hineinpasst, zentriert dargestellt und in dieser Achse ein Scrollbalken
   angezeigt (Ergänzung 2026-12-12, `../roadmap.md` Phase 3). An der
   passenden Achse erscheint kein Scrollbalken.
4. **Öffnen aus dem Programm:** Beim Öffnen über den Dateidialog wird das
   Bild auf die aktuelle Fenstergröße skaliert.
5. **Öffnen über Dateizuordnung:** Beim Öffnen über die Dateizuordnung
   (Programm nicht geöffnet) wird die vorgegebene Fenstergröße verwendet
   (Start-Default 80 % der Bildschirmbreite und -höhe; nach einem Neustart
   die beim Schließen gemerkte Größe — Querschnitt) und das Bild darauf
   skaliert.
6. **Letterbox/Pillarbox:** Default ist Letterbox; die Umschaltung auf
   Pillarbox ist in Phase 3 provisorisch per Tastaturkurzbefehl erreichbar
   und zeichnet die freien Flächen seitlich statt oben/unten (dauerhafte
   Menü-Einstellung folgt in Phase 8).
7. **Zoom Mausrad:** Stufenloses Zoomen über das Mausrad.
7a. **Scrollbalken beim Zoomen:** Passt das gezoomte Bild nicht mehr in
   das Anzeigefenster, werden an den Achsen, in denen es nicht hineinpasst,
   Scrollbalken angezeigt und das Bild dort zentriert gehalten; beim
   Herauszoomen verschwinden die Scrollbalken wieder, sobald das Bild
   passt (Ergänzung 2026-12-12).
8. **Zoom Auswahlfenster / Reset:** Ziehen eines Auswahlfensters mit der
   linken Maustaste von links nach rechts zoomt das Auswahlfenster auf die
   Anzeigefenstergröße (Klarstellung 2026-12-12); Zug der linken Maustaste
   von rechts nach links setzt auf die Gesamtansicht zurück (Reset).
9. **Kanalwahl:** Neben der RGB-Anzeige (Default) sind die Einzelkanäle
   Rot, Grün und Blau wahlweise anzeigbar (in Phase 3 provisorisch per
   Tastaturkurzbefehl); die Umschaltung verändert das
   Bilddokument nicht und löst keine Speicher-Rückfrage aus (reine
   Anzeigeoperation, kein Dirty-Flag — mission.md Kernprinzipien 1–2).
10. **Fehlerbehandlung:** Fehler (z. B. nicht lesbare Datei) erscheinen als
    bestätigungspflichtiger Klartext-Fehlerdialog mit Funktionsangabe
    (Querschnitt, unverändert aus Phase 1/2).
11. **Sprache:** Alle Dialoge und Fehlermeldungen erscheinen in der
    gewählten UI-Sprache (Deutsch Default / Englisch, Querschnitt).
12. **Plattform-Theme & Color Scheme:** Kein eigenes Styling erzwungen
    (kein `setStyle`/Stylesheet im Code); Menüs/Dialoge erscheinen im
    nativen Plattform-Stil mit System-Palette (Querschnitt). Nur der
    Bildanzeigebereich ist schwarz (Letterbox/Pillarbox).
13. **Busy-Cursor:** Während automatischer Aktivitäten (Lesen/Schreiben/
    Prozessieren), in denen der Anwender das Programm nicht bedienen kann,
    wird ein Warte-Cursor angezeigt (Querschnitt, `../roadmap.md`).
14. **Verlustfreiheit:** Loader/Writer skalieren nicht und reduzieren die
    Qualität nicht (Code-Prüfung: kein `scaled()` im IO-Pfad; losslose
    Formate verlustfrei). Ausnahme nur die Monitor-Anzeige
    (mission.md Kernprinzip 5, Querschnitt).
15. **Klassendiagramm:** `CLASS-DIAGRAM.md` im Projekt-Root ist vorhanden,
  enthält alle Klassen/Schnittstellen des aktuellen Stands (Phase 3) mit
  Kurzbeschreibung und ist aktuell (Querschnitt).
16. **Kurzanleitung:** `README.md` enthält eine verständlich kurze
    Kurzanleitung (Bedienung, Shortcutkeys) und deckt alle in Phase 3
    eingeführten Bedienungen ab (Querschnitt, `../roadmap.md`).

## Abschluss

Alle Muss-Kriterien erfüllt (Unit-Tests + CTest grün, manuelle Endprüfung
2026-12-12). **Phase 3 abgeschlossen am 2026-12-12** (Release 0.3.0).
