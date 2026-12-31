# Validation — Phase 5 (Release 0.5.0): Histogramm-Komponente

Datum: 2026-12-13
Branch: `feature/2026-12-13-phase5-histogram`

Legt fest, wie die Implementierung dieser Phase erfolgreich geprüft wird.
Referenzen: `../mission.md`, `../roadmap.md` (Phase 5 + Querschnitt),
`../tech-stack.md`, sowie `requirements.md` und `plan.md` in diesem
Verzeichnis.

## Muss-Kriterien (alle müssen erfüllt sein)

1. **Build und Tests:** Projekt kompiliert per CMake fehlerfrei; alle
   Unit-Tests (CTest) bestanden, lokal und in der CI grün auf allen drei
   Plattformen (`../tech-stack.md` „Test und Validierung").
2. **Binning:** Histogramm hat 256 Bins; 16-Bit-Werte werden per >>8
   aggregiert — per Unit-Test gegen ein konstruiertes Testbild mit bekannten
   Werten (z. B. 0x0000 → Bin 0, 0xFFFF → Bin 255, 0x0100 → Bin 1).
3. **Kanalmodi:** Farbbild zeigt die Kanäle R/G/B als eigene Linien in
   Kanal-Farbe; per Farb-Checkboxen (eine Steuerung für Histogramm + MTF)
   umschaltbar, welche Kanäle die MTF erhält — **ausgewählte Kanäle in voller
   Farbe, abgewählte dunkler (nicht ausgeblendet)**; per Unit-Test geprüft
   (konstruiertes Bild mit unterschiedlichen Kanalwerten + Render-Farbcheck).
   Bei Monobildern (Graustufen) ist keine Kanalwahl möglich (Checkboxen
   deaktiviert, eine Linie). Luminanz-Summendarstellung existiert nicht.
4. **Skalierung:** linear = reale Anzahl; nichtlinear = Y-Achse log10-skaliert
   mit 0 als kleinster darstellbarer Wert — per Unit-Test der Skalierungsfunktion.
5. **Wiederverwendbarkeit:** `HistogramWidget` ist ein eigenes QWidget und
   in mindestens einem Fenster eingebunden (MTF-Funktionsfenster); der
   Overlay-Zeichenmodus (halbtransparent) ist vorhanden und per Test
   (Render-Ausgabe mit Alpha) prüfbar. Darstellung als Liniengraph; Hover
   über dem Anzeigefeld zeigt per Tooltip den Y-Wert (Rohwert) an der
   Maus-X-Position — per Test des Tooltip-Textes prüfbar.
6. **MTF-Einbindung:** Farb-Checkboxen R/G/B im MTF-Fenster (nicht bei Graustufen)
   wählen die Kanäle, auf die die aktuelle MTF angewendet wird; Histogramm zeigt
   die ausgewählten Kanäle. Per Unit-Test: MTF wirkt nur auf ausgewählte Kanäle,
   nicht ausgewählte bleiben bitgenau unverändert.
   **Realdaten-Kreuzcheck:** MTF nur auf Kanal R von `testdata/linear-rgb-32f.fit`
   anwenden (Farb-Checkbox R) muss dem Stretch von `testdata/linear-r-32f.fit`
   (mono) entsprechen — analog G/B mit `linear-g-32f.fit` / `linear-b-32f.fit`.
6b. **Graustufen-Pfad:** Mit mono-Testbild `testdata/linear-r-32f.fit` prüfen:
   Farb-Checkboxen deaktiviert, Histogramm zeigt eine Mono-Linie (Maske 0),
   `Histogram::computeAll` liefert r==g==b==mono.
6a. Im Histogrammtransformationsfenster wird oberhalb der
   Schieberegler das Histogramm des aktuell dargestellten (Preview-)Bildes
   mit **1,5 × sizeHint Höhe** (50 % größer als die automatische
   Komponentengröße)
   angezeigt, plus die MTF-Streckkurve der eingestellten s/m/h-Parameter;
   Kurve und Histogramm aktualisieren sich live mit den Schiebereglern
   (Debounce ~300 ms gemäß Querschnitt, Busy-Cursor währenddessen).
   Manuelle Prüfung mit `testdata/linear-rgb-32f.fit`.
7. **Querschnitt:** Debounce + Busy-Cursor auch bei der Histogrammberechnung
   im MTF-Fenster; alle neuen UI-Texte deutsch/englisch; Fehler als
   bestätigungspflichtiger Klartext-Dialog mit Funktionsangabe.
8. **Doku aktuell:** `README.md`, `CLASS-DIAGRAM.md` (neue Klasse
   `HistogramWidget` + Histogramm-Modul) und `CHANGELOG.md` aktualisiert;
   Version 0.5.0.

## Ergebnis (2026-12-13)

- Build fehlerfrei; CTest 7/7 grün (tst_fitsloader, tst_mainwindow,
  tst_errordialog, tst_imageio, tst_imageview, tst_mtfstretch, tst_histogram).
- Manuelle Endprüfung mit `testdata/linear-rgb-32f.fit`: bestanden
  (Product Owner, 2026-12-13).
- Phase 5 abgeschlossen — Release 0.5.0.
