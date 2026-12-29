# Requirements — Phase 12: Bilddateifenster: Markieren, Löschen, Verschieben

**Kontext:** roadmap.md „Phase 12 — Bilddateifenster: Markieren, Löschen,
Verschieben" (User-Entscheid 2026-12-28). Architektur-Entscheid: mission.md
**Kernprinzip 9** (Bilddatei-Fenster) und **Kernprinzip 10** (Markieren, Löschen,
Verschieben). Technische Rahmenbedingungen: tech-stack.md (Architektur,
`FilePanelWidget`, interne Schnittstellen, Test/Validierung).

## Scope

Das bestehende Bilddatei-Fenster (rechts, `FilePanelWidget`, Kernprinzip 9)
wird um folgende Funktionen erweitert:

1. **Eigene Menüleiste** mit zwei Icon-Buttons: **Löschen** (Lösch-Icon) und
   **Verschieben** (Verschiebe-Icon).
2. **Markieren (Toggle-Funktion):**
   - **Strg + linke Maustaste** auf einen Dateinamen in der Bilddateiliste
     toggelt die Markierung dieser Bilddatei (markiert ↔ nicht markiert).
     Markierte Einträge sind in der Liste sichtbar hervorgehoben.
   - **Strg+M** toggelt die Markierung des **aktuell angezeigten Bildes**
     (das auch in der Bilddateiliste mitgeführt wird).
   - Die Markierung bleibt über Bildwechsel hinaus erhalten.
3. **Löschen:** **Löschtaste (Entf)** im Bilddateifenster (oder der Lösch-Button
   in dessen Menüleiste) → **Rückfrage** auf das Löschen der markierten
   Bilddateien (Anzahl/Namen); bei positiver Bestätigung werden die markierten
   Bilddateien gelöscht und die Liste aktualisiert. Sind **keine** Dateien
   markiert: nichts tun, kurzer Hinweis „Keine Datei markiert"
   (User-Entscheid 2026-12-28).
4. **Verschieben:** **Strg+V** (Verschiebetaste; User-Entscheid 2026-12-28,
   Zustimmung gemäß globaler Shortcut-Regel, Belegung in der Shortcut-Tabelle
   `README.md`) oder der Verschiebe-Button in der Menüleiste des
   Bilddateifensters → **Dialogfenster zur Wahl des Zielordners** für die zum
   Verschieben markierten Bilddateien; im Dialog kann per **rechter Maustaste**
   ein **neues Verzeichnis angelegt** werden. Nach Auswahl des Zielverzeichnisses
   werden die markierten Bilder dorthin **verschoben** (nicht kopiert) und die
   Liste aktualisiert. Sind **keine** Dateien markiert: nichts tun, kurzer
   Hinweis (User-Entscheid 2026-12-28).

## Out of Scope

- Keine Implementierung ohne Freigabe (reiner Spec-Eintrag, User-Entscheid
  2026-12-28).
- Keine Vorschau/Thumbnails der Bilddateien (Backlog).
- Keine Drag-and-Drop-Operationen zwischen Verzeichnissen.

## User-Entscheide 2026-12-28 (Features/AGs)

- **Menüleiste des Bilddateifensters** mit Lösch- und Verschiebe-Icon-Buttons.
- **Strg + linke Maustaste** toggelt Markierung in der Liste.
- **Strg+M** toggelt Markierung des aktuell angezeigten Bildes.
- **Entf** löscht markierte Dateien nach Rückfrage.
- **Strg+V** verschiebt markierte Dateien in gewählten Zielordner.
- **Rechte Maustaste** im Zielordner-Dialog legt neues Verzeichnis an.
- Markierung bleibt über Bildwechsel erhalten.
