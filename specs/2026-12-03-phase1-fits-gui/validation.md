# Validation — Phase 1 (Release 0.1.0): GUI-Grundgerüst + FITS-Anzeige

Datum: 2026-12-03
Branch: `feature/2026-12-03-phase1-fits-gui`

Legt fest, wie die Implementierung dieser Phase erfolgreich geprüft wird.
Referenzen: `../mission.md`, `../roadmap.md` (Phase 1 + Querschnitt),
`../tech-stack.md`, sowie `requirements.md` und `plan.md` in diesem Verzeichnis.

## Muss-Kriterien (alle müssen erfüllt sein)

1. **Build und Start:** Projekt kompiliert per CMake auf dem Zielsystem
   (Linux, Windows oder macOS) und startet/debuggt direkt aus VS Code;
   am Ende liegt eine ausführbare Datei vor (`../tech-stack.md`).
2. **GUI-Grundgerüst:** Hauptfenster öffnet sich mit Menüleiste oben
   (Platzhalter), Werkzeugleiste unten (Platzhalter) und zentralem
   Bildanzeigebereich (`../roadmap.md` Phase 1 + Querschnitt).
3. **Fenstergröße:** Beim ersten Start 80 % der Bildschirmbreite und -höhe;
   nach Verändern und Neustart wird die gemerkte Größe wieder angenommen.
4. **FITS einlesen:** Eine gültige FITS-Datei (inkl. Metadaten/Header) wird
   über cfitsio vollständig eingelesen — Testbild:
   `./testdata/streched-rgb-32f.fit`.
5. **Lineare Anzeige:** Das FITS-Bild wird linear (ohne Stretch) im
   Bildanzeigebereich dargestellt, gleichachsig an die Fenstergröße skaliert
   (keine Verzerrung), Letterbox-Default.
6. **Fehlerbehandlung:** Bei ungültiger/nicht lesbarer FITS-Datei erscheint
   ein Klartext-Fehlerdialog mit Angabe der fehlerliefernden Funktion; nach
   Bestätigung schließt er sich.
7. **Sprache:** Alle sichtbaren Dialoge/Texte sind in Deutsch (Default) bzw.
   Englisch über das i18n-Scaffolding ausgebbar.
8. **Dateiauswahl-Filter:** Der Öffnen-Dialog zeigt einen Filter der
   unterstützten Bildformate (Extension) und lässt sich während der Auswahl
   auf alle Formate (*) umstellen.

## Prüfschritte

1. Projekt in VS Code öffnen, CMake konfigurieren, Build ausführen —
   keine Fehler, ausführbare Datei vorhanden.
2. Programm aus VS Code starten (Debug) — Hauptfenster mit Menü-/
   Werkzeugleiste und leerem Bildbereich erscheint.
3. Fenstergröße messen: initial 80 % von Breite/Höhe; Fenster verkleinern,
   Programm beenden, neu starten — gemerkte Größe aktiv.
4. Testbild `./testdata/streched-rgb-32f.fit` laden — RGB-Bild (NAXIS=3,
   5863×3926×3, BITPIX=-32) erscheint linear, verzerrungsfrei,
   letterbox-eingepasst; Größe des Fensters ändern — Skalierung passt sich an.
5. Ungültige Datei laden (z. B. Textdatei mit .fits-Endung) — Klartext-
   Fehlerdialog mit Funktionsangabe; nach OK schließt er sich.
6. Sprache testweise auf Englisch umstellen — Dialoge/Texte auf Englisch.
7. Öffnen-Dialog aufrufen — Formatfilter der unterstützten Formate
   (`*.fit`, `*.fits`) ist ausgewählt; im Filter-Dropdown auf „Alle Dateien
   (*)“ umstellen möglich.

## Testdaten

- Positives Beispiel: `./testdata/streched-rgb-32f.fit` — reale RGB-Astronomie-
  FITS-Datei (5863×3926×3 Pixel, BITPIX=-32, Objekt M39, erstellt mit Siril).
  Hinweis: Die Datei trägt die Endung `.fit` (nicht `.fits`); das Einlesen
  muss unabhängig von der Dateiendung funktionieren.
- Negatives Beispiel: eine ungültige Datei (z. B. Textdatei mit .fit-Endung).

## Ergebnisdokumentation

- Pro Prüfschritt: bestanden/nicht bestanden mit kurzer Notiz.
- Festhalten auf dem Branch `feature/2026-12-03-phase1-fits-gui`; erst bei
  allen Muss-Kriterien „bestanden“ ist Phase 1 abgeschlossen.

## Abschluss (Stand 2026-12-08)

Alle Muss-Kriterien 1–8 **bestanden**:

1. Build fehlerfrei per CMake/Ninja, ausführbare Datei `build/skyview`;
   VS-Code-Start/Debug und CI siehe Phase-0-Abschluss.
2. GUI-Grundgerüst verifiziert (Menüleiste oben, Werkzeugleiste unten,
   zentraler Bildanzeigebereich).
3. Fenstergröße 80 % initial, gemerkte Größe nach Neustart wieder angenommen.
4. `testdata/streched-rgb-32f.fit` vollständig eingelesen (5863×3926 RGB,
   BITPIX=-32, Header inkl. OBJECT/ROWORDER/TELESCOP).
5. Lineare Anzeige per Screenshot geprüft: Bildinhalt mittig, Letterbox
   schwarz, gleichachsig skaliert.
6. Fehlerfall (Textdatei mit .fit-Endung) wirft SkyviewError mit
   Funktionsangabe `FitsLoader::load` → Klartext-Fehlerdialog.
7. i18n: Deutsch default, Englisch über .qm verifiziert.
8. Dateiauswahl-Filter `Bilddateien (*.fit *.fits);;Alle Dateien (*)`.

Automatisierter Nachweis: Test-Harness gegen die Repo-Quellen, 33/33 PASS.
Branch-Stand: `7241009`, `20fddf9`, `80b4b72` auf
`feature/2026-12-03-phase1-fits-gui` — **Phase 1 ist abgeschlossen**.
