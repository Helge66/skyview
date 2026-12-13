# Validation — Phase 4: Stretch-Funktionen: Histogramm-Transformation (MTF)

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
   §3 korrekt; Randbedingungen §2.1–2.3: ungültige Parameter (s/m/h außerhalb
   der Grenzen, s ≥ h, m = 0/1) werden abgewiesen; Identität bei s=0, m=0,5,
   h=1; strenge Monotonie auf [0,1].
3. **Roundtrip (Verlustfreiheit):** MTF⁻¹(MTF(x)) = x für alle x ∈ [0,1] mit
   |Δ| ≤ 1e-6 (double) — per Unit-Test (Kernprinzip 5, `../mission.md`).
4. **Manueller Stretch:** Menü Funktionen → Transformation →
   Histogrammtransformation öffnet das Funktionsfenster; Parameter
   Schwarzwert/Mitteltöne/Weißwert (s/m/h) werden live auf das aktuelle Bild
   angewendet; „OK" übernimmt (Dirty-Flag gesetzt), „Abbrechen" verwirft
   (Original wiederhergestellt); Fenster schließt nach OK/Abbrechen.
5. **Autostretch:** automatische Histogramm-Transformation, Parameter manuell
   änderbar; setzt **kein** Dirty-Flag, wird nicht mitgespeichert, löst keine
   Rückfrage aus (mission.md Kernprinzip 2) — per Unit-Test.
6. **Rückfrage ungespeicherte Manipulationen:** nach einer übernommenen
   Manipulation (Dirty-Flag) erscheint vor dem Laden eines neuen Bildes die
   Rückfrage (Phase 2); nicht bei Autostretch.
7. **Speichern:** Manipulationen werden vor dem Speichern destruktiv
   angewendet, außer Autostretch; gespeicherte Datei ist wieder einlesbar.
8. **Testbild:** Stretch-Tests und manuelle Endprüfung mit dem realen
   Testbild `testdata/test-stretch-rgb.fit` (`../roadmap.md` Phase 4).
9. **Fehlerbehandlung/Sprache:** Fehler (z. B. ungültige MTF-Parameter)
    erscheinen als bestätigungspflichtiger Klartext-Fehlerdialog mit
    Funktionsangabe in der gewählten UI-Sprache (Querschnitt).
10. **Doku aktuell:** `README.md` Kurzanleitung und `CLASS-DIAGRAM.md` sind
    aktualisiert (Querschnitt).
