# Requirements — Phase 8: Oberfläche und Werkzeugleiste

Datum: 2026-12-19
Branch: `feature/2026-12-19-phase8-toolbar`

## Scope

Umsetzung der **Phase 8** aus `../roadmap.md`: Konfigurierte Werkzeugleiste
(unten) mit Toggle-Buttons, Bildwechsel, Werkzeugmenü und Pixelanzeige.

Referenzen: `../mission.md` (Kernprinzipien), `../roadmap.md` (Phase 8 +
Querschnitt), `../tech-stack.md` (Architektur, GUI, Shortcuts).

## Kontext

- Phasen 1–7 sind abgeschlossen (Releases 0.1.0–0.7.0); die Werkzeugleiste
  enthält bisher nur Platzhalter + Pixelanzeige (Phase 7).
- Querschnitt (`../roadmap.md`): Busy-Cursor, Debounce, de/en-Sprachdateien,
  Fehler als Klartext-Dialog, QSettings-Persistenz, globale Shortcut-Regel.
- 16-Bit-Pipeline (`../tech-stack.md`): `ImageDocument` hält
  `Format_RGBX64`/`Format_Grayscale16`.

## Anforderungen (aus roadmap.md Phase 8)

### Werkzeugleiste (unten), von links nach rechts:

1. **Toggle-Buttons (ohne Persistierung — Zustand nicht via QSettings;
   Default beim Start aus den jeweiligen Overlay-Einstellungen):**
   - **Autostretch** — Taste/Label `A`, An/Aus (verknüpft mit Strg+A, Phase 6)
   - **Histogramm** — Taste/Label `H`, An/Aus (verknüpft mit Strg+H, Phase 6;
     Parameter ausschließlich in Einstellungen → Overlay → Histogramm)
   - **Clipping** — Icon roter Punkt, An/Aus, Shortcut **Strg+C**
   - **Sterne-Detection** — Icon Stern, An/Aus, Shortcut **Strg+Shift+S**
     (Funktion folgt in Phase 10; Button erst als Toggle ohne Funktion)
2. **Zentriert: Bildwechsel** — zwei Buttons `<` `>`; laden
   vorheriges/nächstes Bild im Arbeitsverzeichnis (nur lesbare Formate:
   FIT, XISF, HEIF, TIFF, JPG, PNG, BMP, ARW; Arbeitsverzeichnis-Logik Phase 2).
   **Etwas größer und fett hervorgehoben** (User-Entscheid 2026-12-24,
   siehe Grid-Layout im Querschnitt von `../roadmap.md`)
3. **Rechts (Grid-Layout, User-Entscheid 2026-12-24, siehe Querschnitt in
   `../roadmap.md`):** kleiner Button **Werkzeugmenü** (Icon Pinsel,
   vorläufig ohne Funktion; User-Entscheid 2026-12-19: Pinsel statt
   Schraubenschlüssel), dann **fester Abstand (8 px)** (User-Entscheid
   2026-12-24) und direkt rechts daneben die **Anzeige-Kurzinfo**
   (Phase 10: HQ-Status-Badge über Bildformat-Label)
4. **Ganz rechts:** Pixelanzeige (Phase 7) — rechtes Label, 3 Zeilen RGB, 8 pt;
   dahinter **fester Abstand (16 px) zum rechten Fensterrand** (Korrektur
   User-Entscheid 2026-12-24: Abstand zwischen Pixelanzeige und Fensterrand,
   nicht zur Kurzinfo)

## Entscheidungen (User-Entscheid 2026-12-19)

- **Persistierung:** Toggle-Buttons übernehmen beim Start den persistierten
  Menü-Wert (Overlay/Stretch). Änderung über **Toolbar-Button wird nicht
  persistiert und ändert nicht die Menü-Checkbox** (Button und Menü nach dem
  Start entkoppelt); Änderung über **Menü oder Shortcut persistiert** und
  spiegelt sich im Button (Querschnitt). Sterne-Detection bis Phase 10 immer
  aus beim Start, nicht persistiert. Ab Phase 10 gleiche Regel wie andere Toggles.
- **Bildwechsel:** Wrap-Around — am letzten Bild springt `>` zum ersten, am
  ersten `<` zum letzten.
- **Sterne-Detection-Button:** Nur Toggle-UI ohne Funktion (Phase 10 folgt);
  kein Placeholder-Dialog.
- **Werkzeugmenü-Button:** Reiner Platzhalter, kein Popup in Phase 8.

## Offene Feature-Fragen (Rückfrage an User)

- siehe Plan und Rückfrage
