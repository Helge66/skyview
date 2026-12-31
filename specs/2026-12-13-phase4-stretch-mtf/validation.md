# Validation — Phase 4 (Release 0.4.0): Stretch-Funktionen: Histogramm-Transformation (MTF)

Datum: 2026-12-13
Branch: `feature/2026-12-13-phase4-stretch-mtf`

Legt fest, wie die Implementierung dieser Phase erfolgreich geprüft wird.
Referenzen: `../mission.md`, `../roadmap.md` (Phase 4 + Querschnitt),
`../tech-stack.md`, `../../konzepte/MTF-Transformation.md`, sowie
`requirements.md` und `plan.md` in diesem Verzeichnis.

## Muss-Kriterien (alle müssen erfüllt sein)

1. **Build und Tests:** Projekt kompiliert per CMake fehlerfrei; alle
   Unit-Tests (CTest) bestanden, lokal und in der CI grün auf allen drei
   Plattformen (`../tech-stack.md` „Test und Validierung").
2. **MTF-Mathematik:** Forward-Transformation nach `konzepte/MTF-Transformation.md`
   §3 (korrigiert 2026-12-13: stetig, Shadow-/Highlight-Clip) korrekt;
   Randbedingungen §2.1–2.3 (Siril-kompatibel): ungültige Parameter (außerhalb
   0≤s<h≤1, 0<m<1; m = 0/1, s ≥ h) werden abgewiesen; Identität bei m=0,5
   auf [s,h] (unabhängig von s,h);
   monotone Steigerung auf [0,1], Wertebereich [0,1].
3. **Roundtrip (Verlustfreiheit):** MTF⁻¹(MTF(x)) = x für alle x ∈ [s,h] mit
   |Δ| ≤ 1e-6 (double) — per Unit-Test (Kernprinzip 5, `../mission.md`);
   außerhalb [s,h] gewolltes Clipping auf 0 bzw. 1.
4. **Manueller Stretch:** Menü Funktionen → Transformation →
   Histogrammtransformation öffnet das Funktionsfenster; Parameter
   Schwarzpunkt/Mitteltöne/Weißpunkt (s/m/h) werden live auf das aktuelle Bild
   angewendet; „OK" übernimmt (Dirty-Flag gesetzt), „Abbrechen" verwirft
   (Original wiederhergestellt); Fenster schließt nach OK/Abbrechen.
   Das Funktionsfenster ist nicht-modal — Zoom/Shortcutkeys am Anzeigefenster
   bleiben währenddessen bedienbar. Reset-Button setzt s/m/h auf Default
   (0 / 0,5 / 1) zurück. Parametereingabe mindestens auf 6 Nachkommastellen,
   als Schieberegler und Editierfeld kombiniert (synchronisiert).
   Zoom der Anzeige bleibt während der MTF-Bearbeitung erhalten; MTF-Fenster
   ist 2,5-mal so breit wie die minimal durch die enthaltenen Komponenten
   vorgegebene Breite (2,5 × minimumSizeHint). Schieberegler mit Debounce
   gemäß Querschnitt: MTF erst nach ~300 ms Stillstand neu berechnet;
   Busy-Cursor auch im MTF-Fenster während der Berechnung.
   „Anwenden"-Button: Streckung wird kumulativ temporär angewendet und die
   Parameter auf Default zurückgesetzt (iterative Anwendung möglich);
   „Abbrechen" verwirft alle iterativen Streckungen nach Rückfrage,
   „OK" übernimmt sie kumulativ (Dirty-Flag).
5. **Autostretch:** automatische Histogramm-Transformation, Parameter manuell
   änderbar; setzt **kein** Dirty-Flag, wird nicht mitgespeichert, löst keine
   Rückfrage aus (mission.md Kernprinzip 2) — per Unit-Test.
   **Realdaten-Check ungerkettet (konzept §5):** Autostretch auf
   `testdata/linear-rgb-32f.fit` muss kanalweise dem Einzel-Stretch auf
   `testdata/linear-r-32f.fit` / `-g.fit` / `-b.fit` (mono) entsprechen —
   eigene sigma-/zielhelligkeits-basierte Parameter pro Kanal (konzept §6).
6. **Rückfrage ungespeicherte Manipulationen:** nach einer übernommenen
   Manipulation (Dirty-Flag) erscheint vor dem Laden eines neuen Bildes die
   Rückfrage (Phase 2); nicht bei Autostretch.
7. **Speichern:** Manipulationen werden vor dem Speichern destruktiv
   angewendet, außer Autostretch; gespeicherte Datei ist wieder einlesbar.
8. **Testbild:** Stretch-Tests und manuelle Endprüfung mit dem realen
   Testbild `testdata/linear-rgb-32f.fit` (`../roadmap.md` Phase 4).
9. **Fehlerbehandlung/Sprache:** Fehler (z. B. ungültige MTF-Parameter)
    erscheinen als bestätigungspflichtiger Klartext-Fehlerdialog mit
    Funktionsangabe in der gewählten UI-Sprache (Querschnitt).
10. **Doku aktuell:** `README.md` Kurzanleitung und `CLASS-DIAGRAM.md` sind
    aktualisiert (Querschnitt).

## Ergebnis (2026-12-13)

- Build fehlerfrei; CTest 6/6 grün (tst_fitsloader, tst_mainwindow,
  tst_errordialog, tst_imageio, tst_imageview, tst_mtfstretch).
- Manuelle Endprüfung mit `testdata/linear-rgb-32f.fit`: bestanden
  (Product Owner, 2026-12-13).
- Phase 4 abgeschlossen — Release 0.4.0.
