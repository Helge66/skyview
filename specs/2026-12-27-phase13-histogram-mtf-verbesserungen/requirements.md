# Requirements — Phase 12: Histogramm-/MTF-Verbesserungen

**Kontext:** roadmap.md „Phase 12 — Histogramm-/MTF-Verbesserungen"
(User-Entscheid 2026-12-27 (2.)); Punkte aus dem Backlog überführt.
Referenzen: mission.md Kernprinzipien 8 (Histogramm-Anzeigequalität) und 9
(Bilddatei-Fenster), tech-stack.md (Shortcuts, Test/Validierung, Architektur).

## Scope (aus roadmap Phase 12)

1. **Histogramm-Kammfilter-Fehler beheben (2026-12-19):** Der D-Medianfilter
   (Fenster 3, wirkt nach dem Pooling auf die Pixelspalten) verhält sich nicht
   wie gewünscht. Ursache analysieren, bessere Variante umsetzen. **Nur
   Anzeige** — Rohdaten (Hover-Tooltip) bleiben ungefiltert (Kernprinzip 8).
2. **MTF-Fenster: Rückfrage bei OK ohne „Anwenden" (User-Entscheid 2026-12-19):**
   Wurde per „Anwenden" gestreckt, das Fenster aber mit OK verlassen, ohne dass
   die Änderung angewendet wurde → Rückfrage „Änderung anwenden?".
3. **MTF-Fenster: Kanalwahl als Toggle-Button** zusätzlich zu den Farb-Checkboxen
   R/G/B — *(User-Entscheid 2026-12-27: nicht gewollt, umgesetzt und wieder
   entfernt; Kanalwahl nur über die Farb-Checkboxen R/G/B).*
4. **MTF-Fenster: gesetzte Checkbox deutlicher hervorheben** (kräftigere
   schwarze Umrandung; User-Entscheid 2026-12-19).
5. **Sprachauswahl unter Einstellungen als Dropdown** (statt zweier Actions).
6. **Bilddatei-Fenster (optional, rechts)** — Kernprinzip 9: Liste der
   Bilddateien des Arbeitsverzeichnisses (Filter auf anzeigbare Formate),
   sortierbar nach Name/Dateityp, Laufbalken rechts, Markierung synchron zu
   `<`/`>`, Klick lädt Datei; Sichtbarkeit persistiert (Einstellungen →
   Allgemein, Checkbox) + Toolbar-Toggle (Bilddatei-Icon) + **Strg+F**.

## Out of Scope

- Thumbnails/Preview (bleibt Backlog).
- *(„Anwenden"-Button direkt links neben OK — 2026-12-27 in Phase 12 umgesetzt:
  Button-Reihenfolge Reset | … | Anwenden | OK/Abbrechen, Test
  `applyButtonDirectlyLeftOfOk`.)*

## User-Entscheide 2026-12-27 (Features/AGs)

- **Umfang: komplette Phase 12, alle AG1–AG7** (Kammfilter-Fix, MTF-Rückfrage,
  Kanal-Toggle, Checkbox-Hervorhebung, Sprach-Dropdown, Bilddatei-Fenster rechts
  mit Strg+F, Tests/Doku).
- **Kammfilter (AG1):** Ursache analysieren, dann beliebige bessere Variante
  umsetzen (kein festes Verfahren vorgegeben); nur Anzeige, Rohdaten
  (Tooltip) ungefiltert (Kernprinzip 8).
