# Validation — Phase 7 (Release 0.7.0): Pixelanzeige (Messen)

Datum: 2026-12-18

## Prüfpunkte

1. **Pixel-Mapping:** Maus über verschiedenen Bildpunkten (auch gezoomt und
   gescrollt) zeigt den korrekten Bildpunkt-Wert; außerhalb des Bildes leer.
2. **Format:** 3 Nachkommastellen, relativ 0,000–1,000 (z. B. 32768 → 0,500).
3. **Graustufen:** R = G = B = Mono-Wert.
4. **Anzeigeort:** Label rechts in der unteren Werkzeugleiste.
5. **An/aus:** Checkbox „Pixel“ unter Einstellungen → Overlay → „Messen“
   (Default an, User-Entscheid 2026-12-18), persistiert; Strg+P toggelt
   (User-Entscheid 2026-12-18; zuvor Strg+M, Einpassen dafür auf Strg+L);
   reine Anzeige (kein Dirty-Flag).
6. **Unit-Tests** siehe plan.md AG4; CTest grün; manuelle Endprüfung mit
   `testdata/linear-rgb-32f.fit`.
