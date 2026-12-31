# Plan — Phase 4 (Release 0.4.0): Stretch-Funktionen: Histogramm-Transformation (MTF)

Datum: 2026-12-13
Branch: `feature/2026-12-13-phase4-stretch-mtf`

Aufgabengruppen in Umsetzungsreihenfolge. Referenzen: `../mission.md`,
`../roadmap.md` (Phase 4 + Querschnitt), `../tech-stack.md` (inkl. §
Architektur), `../../konzepte/MTF-Transformation.md` (MTF-Mathematik), sowie
`requirements.md` und `validation.md` in diesem Verzeichnis. Baut auf
Phase 3 auf (`../2026-12-12-phase3-display/`).

## Voraussetzung

Phase 3 ist abgeschlossen (Release 0.3.0, Branch
`feature/2026-12-12-phase3-display`): skalierende Anzeige, Zoom, Kanäle,
Scrollbalken. `ImageDocument` besitzt die Dirty-Flag-Schnittstelle (inaktiv).

## AG1 — MTF-Kernmodul

- Modul `src/MtfStretch.*`: MTF(x; s, m, h) nach `konzepte/MTF-Transformation.md`
  §3 (Siril-kompatibel, `src/filters/mtf.c`) in `double` auf `x ∈ [0,1]`;
  Randbedingungen §2.1–2.3 prüfen (0≤s<h≤1, 0<m<1), ungültige Parameter als
  `SkyviewError` abweisen; Inverse §4 für Tests.
- Anwendung auf `ImageDocument` (alle Pixel, normalisiert auf Bittiefe).

## AG2 — Manueller Stretch (Funktionsfenster)

- Menü **Funktionen → Transformation → Histogrammtransformation** verdrahten
  (provisorisch direkt in Phase 4; Phase 9 verdrahtet die Menüs final).
- Funktionsfenster (`QDialog`, **nicht-modal**) mit Parametern Schwarzpunkt (s),
  Mitteltöne (m), Weißpunkt (h); Änderungen live auf das aktuelle Bild anwenden
  (Vorschau). Währenddessen bleibt das Anzeigefenster bedienbar (Zoom,
  Shortcutkeys).
- **OK übernimmt, Abbrechen verwirft** (Originalbild wiederherstellen);
  Fenster schließt nach OK/Abbrechen. Übernommene Änderung setzt Dirty-Flag.
- **Reset-Button** im Funktionsfenster: Parameter auf Default (s=0, m=0,5,
  h=1 — Identität) zurücksetzen.
- Parametereingabe mit **mindestens 6 Nachkommastellen** als **Schieberegler +
  Editierfeld** kombiniert (synchronisiert: QSlider 0..1e6 + QDoubleSpinBox
  mit 6 Dezimalstellen).
- Debounce gemäß Querschnitt (`../roadmap.md`): QTimer ~300 ms, Busy-Cursor
  (setOverrideCursor) auch im Funktionsfenster.
- MTF-Fensterbreite: 2,5 × minimumSizeHint des Dialog-Inhalts.
- **„Anwenden"-Button:** MTF mit aktuellen Parametern kumulativ auf das
  Arbeitsbild anwenden, Parameter danach auf Default (0 / 0,5 / 1) resetten.
  „Abbrechen" verwirft alle iterativen Streckungen nach Rückfrage (Original);
  „OK" übernimmt alle iterativen Streckungen kumulativ (Dirty-Flag).

## AG3 — Autostretch

- Automatische Bestimmung der MTF-Parameter aus dem Bildhistogramm;
  Parameter manuell änderbar.
- Autostretch ist **keine Manipulation**: kein Dirty-Flag, wird nie
  mitgespeichert, löst keine Rückfrage aus (mission.md Kernprinzip 2).

## AG4 — Dirty-Flag-Tracking und Speicherlogik

- Manipulation (AG2) setzt `ImageDocument::setDirty(true)` → Rückfrage
  bei ungespeicherten Manipulationen vor dem Laden eines neuen Bildes
  aktiviert sich (Phase 2, vorhanden).
- Speichern wendet Manipulationen destruktiv an, außer Autostretch
  (mission.md Kernprinzipien 1–2).

## AG5 — Tests und Doku

- Unit-Tests (Qt Test, `tests/`, CTest): MTF-Randbedingungen, Identität
  (s=0, m=0.5, h=1), Monotonie, Roundtrip MTF⁻¹(MTF(x)) ≤ 1e-6 (double),
  ungültige Parameter abgewiesen; Stretch auf Testbild
  `testdata/linear-rgb-32f.fit`; Dirty-Flag-Verhalten; Autostretch setzt
  kein Dirty-Flag.
- Doku: Kurzanleitung `README.md` und `CLASS-DIAGRAM.md` aktualisieren
  (Querschnitt, `../roadmap.md`).
- Manuelle Endprüfung gemäß `validation.md`.
