# Validation — Phase 8: Oberfläche und Werkzeugleiste

Datum: 2026-12-19
Branch: `feature/2026-12-19-phase8-toolbar`

Legt fest, wie die Implementierung dieser Phase erfolgreich geprüft wird.
Referenzen: `../mission.md`, `../roadmap.md` (Phase 8 + Querschnitt),
`../tech-stack.md`, sowie `requirements.md` und `plan.md` in diesem
Verzeichnis.

## Muss-Kriterien (alle müssen erfüllt sein)

1. **Build und Tests:** Projekt kompiliert per CMake fehlerfrei; alle
   Unit-Tests (CTest) bestanden, lokal und in der CI grün auf allen drei
   Plattformen.
2. **Werkzeugleiste:** Enthält von links nach rechts — Toggle-Buttons
   (A/H/Clipping/Sterne), zentriert `<` `>`, Werkzeugmenü-Button,
   Pixelanzeige rechts.
3. **Persistierung (User-Entscheid 2026-12-19):** Startwert der Toggles aus
   persistierten Menü-Einstellungen; Änderung über Toolbar-Button wird nicht
   persistiert (Neustart → Menü-Wert); Änderung über Menü oder Shortcut
   persistiert. Per QSettings-Vergleich nach Neustart prüfbar.
4. **Toggle-Buttons:** Verknüpft mit Strg+A / Strg+H / Strg+C / Strg+Shift+S;
   Button- und Shortcut-Zustand synchron.
5. **Bildwechsel:** `<` / `>` laden vorheriges/nächstes lesbares Bild im
   Arbeitsverzeichnis; Dirty-Flag-Rückfrage vor dem Laden (Phase 2);
   Busy-Cursor während Laden.
6. **Pixelanzeige:** Unverändert aus Phase 7 (rechtes Label, 3 Zeilen RGB,
   8 pt).
7. **Sprache:** Alle neuen Texte/Tooltips de/en via QTranslator.
8. **Manuelle Endprüfung** mit `testdata/linear-rgb-32f.fit` + Verzeichnis mit
   mehreren Bildern.
