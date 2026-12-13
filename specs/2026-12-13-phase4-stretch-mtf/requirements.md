# Requirements — Phase 4: Stretch-Funktionen: Histogramm-Transformation (MTF)

Datum: 2026-12-13
Branch: `feature/2026-12-13-phase4-stretch-mtf`

## Kontext

Dieses Feature setzt **Phase 4** aus `../roadmap.md` um und baut auf
**Phase 3** (`../2026-12-12-phase3-display/`) auf: skalierende Anzeige mit
Zoom, Kanalwahl und Scrollbalken ist vorhanden; die Schnittstellen
`IImageLoader`/`IImageWriter`/`ImageDocument` inkl. Dirty-Flag-Schnittstelle
(siehe `../tech-stack.md` § Architektur) sind vorbereitet.

Die Histogramm-Transformation wird als **MTF (Midtone Transfer Function)**
umgesetzt — Mathematik, Randbedingungen und Roundtrip-Bedingung siehe
`../../konzepte/MTF-Transformation.md` (alle mathematischen Konzeptänderungen
werden dort gepflegt). Übergeordnete Ziele und Kernprinzipien siehe
`../mission.md` (insb. Kernprinzip 1 „temporär und destruktiv", Kernprinzip 2
„Autostretch ist keine Manipulation", Kernprinzip 3 „User behält die
Kontrolle", Kernprinzip 5 „Verlustfreiheit"); technische Rahmenbedingungen
(C/C++, native Qt-GUI, Qt Test/CTest) siehe `../tech-stack.md`.

## Scope (Umfang)

**In Scope:**

1. **MTF-Kern:** Implementierung der MTF-Transformation
   (`konzepte/MTF-Transformation.md` §3 Forward, §4 Inverse) auf
   normalisierten Pixelwerten `x ∈ [0,1]` in `double`, Parameter
   `s` (Schwarzwert/shadows), `m` (Mitteltöne/midtones), `h` (Weißwert/
   highlights) mit den Randbedingungen aus §2.1–2.3 (u. a. `0 ≤ s ≤ 1`,
   `0 < m < 1`, `0 ≤ h ≤ 1`, `s < h`; ungültige Parameter abweisen).
2. **Manueller Stretch:** Funktionsfenster über das Menü **Funktionen →
   Transformation → Histogrammtransformation** mit Einstellung der Parameter
   Schwarzwert/Mitteltöne/Weißwert (s/m/h). Parameteränderungen werden live
   auf das aktuelle Bild angewendet; **„OK" übernimmt, „Abbrechen" verwirft**
   die Änderung; das Fenster schließt nach OK/Abbrechen.
3. **Autostretch:** automatische Histogramm-Transformation (MTF-Parameter
   automatisch aus dem Histogramm bestimmt), **nicht als Manipulation
   gewertet** (kein Dirty-Flag, wird nie mitgespeichert, löst keine
   Speicher-Rückfrage aus — mission.md Kernprinzip 2); Parameter manuell
   änderbar.
4. **Dirty-Flag-Tracking aktivieren:** Manipulationen (manueller Stretch)
   setzen das Dirty-Flag in `ImageDocument`; dadurch aktiviert sich
   die vorhandene Rückfrage bei ungespeicherten Manipulationen vor dem Laden
   eines neuen Bildes (Phase 2, `../roadmap.md`).
5. **Speichern:** Manipulationen werden vor dem Speichern destruktiv
   angewendet, außer Autostretch (mission.md Kernprinzipien 1–2, Phase 2).

**Out of Scope:**

- Sättigung (Phase 8), Curves Transformation (Phase 9), GHS (Phase 10),
  Arc-Sinus-Transformation (Phase 11) — eigene Phasen am Ende.
- Analyse-Overlays (Phase 5), Synchronbetrieb (Phase 6), finale
  Oberflächen-Verdrahtung (Phase 7 — das Menü Funktionen → Transformation
  wird in Phase 4 provisorisch direkt verdrahtet).

## Entscheidungen

- MTF-Rechnung in `double` auf normalisierten Werten; Abbildung auf das
  Bild in einem eigenen Modul (z. B. `src/MtfStretch.*`), das `ImageDocument`
  manipuliert und das Dirty-Flag setzt (Autostretch: ohne Dirty-Flag).
- Manuelles Funktionsfenster als `QDialog` mit drei Reglern/Eingaben für
  s/m/h; Live-Vorschau auf das aktuelle Bild; OK/Abbrechen steuern
  Übernehmen/Verwerfen (Roadmap Phase 4, abgestimmt 2026-12-12).
- Autostretch-Parameterbestimmung **perzentil-basiert** aus dem
  Bildhistogramm (User-Entscheid 2026-12-13), Parameter manuell änderbar.
- Live-Vorschau des manuellen Stretch direkt am Hauptbild; „Abbrechen"
  stellt das Original wieder her (User-Entscheid 2026-12-13).
- Sättigung (Skalierungsfaktor 0–200 %) ist **Phase 8** (User-Entscheid
  2026-12-13: aus Phase 4 in eigene Phase verschoben).
- Testbild für Stretch-Tests und manuelle Endprüfung:
  `testdata/test-stretch-rgb.fit` (siehe `../roadmap.md` Phase 4,
  `../tech-stack.md` „Test und Validierung").

## Mit dem User abgestimmt (2026-12-13)

- Phase-4-Umfang exakt wie Roadmap (MTF manuell + Autostretch +
  Dirty-Flag, keine Zusatz-Features).
- Autostretch: perzentil-basierte Parameterbestimmung aus dem Histogramm.
- Manueller Stretch: Live-Vorschau am Hauptbild, „Abbrechen" stellt das
  Original wieder her.
- Sättigung: Skalierungsfaktor 0–200 %, als eigene Phase 8 ausgelagert
  (2026-12-13).
