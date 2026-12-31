# Requirements — Phase 4 (Release 0.4.0): Stretch-Funktionen: Histogramm-Transformation (MTF)

Datum: 2026-12-13
Branch: `feature/2026-12-13-phase4-stretch-mtf`

## 16-Bit-Pipeline (2026-12-13)

Damit die MTF wie Siril arbeitet (dunkler Hintergrund bleibt anhebbar, kein
8-Bit-Crush), arbeitet die Pipeline ab Phase 4 in 16 Bit: `ImageDocument`
hält `Format_RGBX64`/`Format_Grayscale16`, MTF rechnet in `double` auf 16 Bit.
Gilt verbindlich für **FIT, XISF (UInt16/Float32), TIFF (16/32 Bit), ARW**
(volle Quell-Range linear); reine 8-Bit-Formate (JPG/PNG/BMP/HEIF) werden
verlustfrei ×257 hochskaliert. Nur Monitor-Ausgabe und 8-Bit-Zielformate
quantisieren (Kernprinzip 5, Ausnahme — siehe
`../../konzepte/MTF-Transformation.md` §2.4.2, `../tech-stack.md`).
**Wichtig (2026-12-17):** Iteratives Strecken auf Basis der 16-Bit-Ganzzahlen
führt zu Qualitätsverlusten durch die Auflösungsbegrenzung — jede Anwendung
quantisiert erneut auf 16 Bit, der Verlust kumuliert (Kernprinzip 5,
Präzisierung). Autostretch wendet die MTF daher immer auf das unveränderte
Original (`m_pristine`) an, nie auf ein bereits gestrecktes Bild.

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
   `s` (Schwarzpunkt/shadows/lo), `m` (Mitteltöne/midtones), `h` (Weißpunkt/
   highlights/hi) — absolute Werte in [0,1], Parametersemantik wie in Siril
   (`src/filters/mtf.c`), Randbedingungen aus §2.1–2.3 (u. a. `0 ≤ s < h ≤ 1`,
   `0 < m < 1`; ungültige Parameter abweisen). Identität bei m=0,5 auf [s,h],
   Fixpunkt MTF(s+m(h−s))=0,5.
2. **Manueller Stretch:** Funktionsfenster über das Menü **Funktionen →
   Transformation → Histogrammtransformation** mit Einstellung der Parameter
   Schwarzpunkt/Mitteltöne/Weißpunkt (s/m/h). Parameteränderungen werden live
   auf das aktuelle Bild angewendet; **„OK" übernimmt, „Abbrechen" verwirft**
   die Änderung; das Fenster schließt nach OK/Abbrechen.
   - Das Funktionsfenster ist **nicht-modal**: Während der Bearbeitung muss
     das Anzeigefenster weiterhin bedienbar sein (Zoom, Shortcutkeys etc.).
   - **Reset-Button** im MTF-Funktionsfenster setzt die Parameter auf Default
     (Identität: s=0, m=0,5, h=1) zurück.
   - Die Parametereinstellung (s/m/h) muss **mindestens 6 Nachkommastellen**
     erlauben und als **Schieberegler und Editierfeld** kombiniert erfolgen
     (synchronisiert, z. B. QSlider + QDoubleSpinBox mit 6 Dezimalstellen).
   - **Feinabstimmung pro Regler (ergänzt 2026-12-13, Phase 5; Semantik korrigiert
     2026-12-13):** Checkbox links neben jedem Schieberegler. Angehakt: Schieberegler
     bleibt an seiner Position, wird aber auf Basis eines festen Fensters
     interpretiert — **s: 0–0,1, m: 0,4–0,6, h: 0,9–1,0**; abgehakt: Basis **0–1**.
     Der ermittelte Wert erscheint wie gehabt im Editierfeld. Umschaltbar während der
     aktuellen Stretch-Sitzung (solange nicht angewendet); beim Anwenden gilt
     die aktuelle Schieberegler-Einstellung.
   - Der während der Histogrammtransformation gewählte **Zoom bleibt erhalten**
     (Vorschau/Bildwechsel setzt Zoom nicht zurück).
   - **Kanalweise Anwendung (ergänzt 2026-12-13, Phase 5):** Drei Farb-Checkboxen
     R/G/B wählen, auf welchen Kanal die aktuelle MTF angewendet wird (mehrere
     gleichzeitig, Voreinstellung alle drei); gemeinsamer Parametersatz s/m/h —
     siehe `../../../konzepte/MTF-Transformation.md` §5 und
     `../2026-12-13-phase5-histogram/requirements.md`.
   - Das MTF-Funktionsfenster hat die **2,5-fache Breite, die minimal durch die
     enthaltenen Komponenten vorgegeben ist** (2,5 × minimumSizeHint des
     Dialog-Inhalts).
   - Startwerte des Funktionsfensters: **s=0, h=1 (voller Bereich, kein Clip),
     m=0,5** — wie Siril; erst der Anwender setzt Schwarz-/Weißpunkt. Der
     Autostretch nutzt sigma-/zielhelligkeits-basierte Defaults nach Konzept §6
     (2026-12-13).
   - Debounce der Schieberegler gemäß Querschnitt (`../roadmap.md`): ~300 ms
     Stillstand, Busy-Cursor auch im Funktionsfenster.
   - **„Anwenden"-Button:** wendet die eingestellte Streckung temporär
     (iterativ, kumulativ) auf das Bild an und setzt die Parameter auf Default
     (s=0, m=0,5, h=1) zurück. „Abbrechen" verwirft alle iterativen Streckungen
     nach Rückfrage (Originalbild); „OK" übernimmt alle iterativen Streckungen
     kumulativ (Dirty-Flag).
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

- Sättigung (Phase 12), Curves Transformation (Phase 14), GHS (Phase 15),
  Arc-Sinus-Transformation (Phase 16) — eigene Phasen am Ende.
- Analyse-Overlays (Phase 6), Synchronbetrieb (Phase 13), finale
  Oberflächen-Verdrahtung (Phase 9 — das Menü Funktionen → Transformation
  wird in Phase 4 provisorisch direkt verdrahtet).

## Entscheidungen

- MTF-Rechnung in `double` auf normalisierten Werten; Abbildung auf das
  Bild in einem eigenen Modul (z. B. `src/MtfStretch.*`), das `ImageDocument`
  manipuliert und das Dirty-Flag setzt (Autostretch: ohne Dirty-Flag).
- Manuelles Funktionsfenster als `QDialog` mit drei Reglern/Eingaben für
  s/m/h; Live-Vorschau auf das aktuelle Bild; OK/Abbrechen steuern
  Übernehmen/Verwerfen (Roadmap Phase 4, abgestimmt 2026-12-12).
- Autostretch-Parameterbestimmung **histogrammbasiert** nach
  `../../../konzepte/MTF-Transformation.md` §6 (s = max(0, Median − 2,8·MADn),
  MADn = 1,4826·MAD wie Siril `filters/mtf.c`; h = 1,0, m aus Zielhelligkeit
  0,25; abgelöst: Perzentil-Ansatz). **Verkettet/
  ungerkettet** über „Linked" im Menü Einstellungen (Default **aus = ungerkettet**;
  gilt nur für Autostretch), Parameter manuell änderbar.
- Live-Vorschau des manuellen Stretch direkt am Hauptbild; „Abbrechen"
  stellt das Original wieder her (User-Entscheid 2026-12-13).
- Sättigung (Skalierungsfaktor 0–200 %) ist **Phase 12** (User-Entscheid
  2026-12-13: aus Phase 4 in eigene Phase verschoben).
- Testbild für Stretch-Tests und manuelle Endprüfung:
  `testdata/linear-rgb-32f.fit` (siehe `../roadmap.md` Phase 4,
  `../tech-stack.md` „Test und Validierung").

## Mit dem User abgestimmt (2026-12-13)

- Phase-4-Umfang exakt wie Roadmap (MTF manuell + Autostretch +
  Dirty-Flag, keine Zusatz-Features).
- Autostretch: histogrammbasierte Parameterbestimmung (sigma-clip + Zielhelligkeit,
  Konzept §6), ungerkettet pro Kanal (Korrektur 2026-12-13, siehe Konzept §5/§6).
- Manueller Stretch: Live-Vorschau am Hauptbild, „Abbrechen" stellt das
  Original wieder her.
- Sättigung: Skalierungsfaktor 0–200 %, als eigene Phase 12 ausgelagert
  (2026-12-13).
