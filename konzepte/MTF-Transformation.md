# MTF-Transformation: Mathematik und Randbedingungen

## 1. Definitionsbereich und Normalisierung

Alle Operationen erfolgen auf normalisierten Pixelwerten

$$x \in [0,1], \qquad x = \frac{\text{pixel}}{\text{Maximalwert der Bittiefe}}$$

mit den Transformationsparametern

$$s \,(\text{shadows}), \quad m \,(\text{midtones}), \quad h \,(\text{highlights})$$

## 2. Randbedingungen

### 2.1 Parameterbereiche (Zulässigkeit)

| Bedingung | Bereich | Verletzung |
| --- | --- | --- |
| $0 \le s \le 1$ | shadows | ungültig |
| $0 < m < 1$ | midtones | ungültig ($m = 0$ und $m = 1$: Grenzwerte, siehe 2.3) |
| $0 \le h \le 1$ | highlights | ungültig |
| $s < h$ | Schatten vor Lichtern | ungültig, abzuweisen |


### 2.2 Wertebereich der Pixel

$$y = \mathrm{MTF}(x) \in [0,1] \quad \text{für alle } x \in [0,1]$$

Eingabewerte außerhalb $[0,1]$ (nur möglich bei Float-Quellen) werden vor der Transformation auf $[0,1]$ geclampt.

### 2.3 Sonderfälle und Grenzwerte

| Konstellation | Verhalten |
| --- | --- |
| $m = 0{,}5$ (beliebige $s<h$) | Identität auf $[s,h]$: $y = t$; außerhalb $[s,h]$ Clip auf 0/1 |
| $m \to 0$ | extreme Aufhellung; Nenner $\to 0$, Grenzwert nicht definiert — Parameter abweisen (siehe 2.1) |
| $m \to 1$ | extreme Abdunkelung; analog — Parameter abweisen (siehe 2.1) |
| $m = 0$ oder $m = 1$ exakt | nicht definiert; als ungültig abweisen (einzige zulässige Reaktion — kein Grenzwert-Ersatz, da der Grenzwert nicht existiert) |
| $s = h$ | degeneriert, ungültig |

### 2.4 Verlustfreiheitsbedingungen

Die Transformation ist auf $[s,h]$ exakt reversibel, wenn gilt:

1. **Bijektivität auf $[s,h]$:** $0 < m < 1$ und $s < h$ garantieren strenge Monotonie des
   mittleren Zweigs, damit Existenz der Inversen auf $[s,h]$. Außerhalb von
   $[s,h]$ wird auf 0 bzw. 1 geclippt (Shadow-/Highlight-Clip, gewollt).
2. **Gleitkommaarithmetik:** Rechnung in `double` auf der 16-Bit-Pipeline
   (Bilddaten als RGBX64/Grayscale16, FITS float); die MTF ist damit auf
   $[s,h]$ exakt reversibel (Roundtrip-Bedingung in §4). Die Monitor-Ausgabe
   quantisiert auf die Display-Bittiefe (erlaubte Ausnahme).
   **Formatbedingte Quantisierung:** Speichert das Zielformat nur
   Ganzzahl-Bittiefen (z. B. 8-Bit-PNG/JPG), entsteht ein formatinhärenter
   Quantisierungsverlust. Dieser liegt in der Verantwortung des Formats, nicht
   der MTF, und ist — wie die Monitor-Anzeige — von Kernprinzip 5
   (mission.md „Verlustfreiheit", siehe auch specs/roadmap.md Querschnitt)
   ausgenommen. Innerhalb der Verarbeitungskette (Einlesen → Bearbeiten →
   Ausgeben) bleibt die MTF bei Gleitkomma-Zwischenstufen verlustfrei.
3. **Stetigkeit:** Die Teilfunktionen sind an den Übergängen $x = s$ und $x = h$ stetig; es existieren keine Sprünge.

## 3. Forward-Transformation

Referenz: Siril `src/filters/mtf.c` (`MTF(x, m, lo, hi)`), 2026-12-13 übernommen.
Mit $t = \dfrac{x-s}{h-s}$ (erfordert $s < h$, siehe 2.1):

$$y = \begin{cases}
0, & 0 \le x \le s \\[1.5ex]
\dfrac{(1-m)\,t}{m + (1-2m)\,t} \;=\; \dfrac{(m-1)\,t}{(2m-1)\,t - m}, & s < x < h \\[2.5ex]
1, & h \le x \le 1
\end{cases}$$

Eigenschaften (identisch zu Siril):

- **Stetigkeit und monotone Steigerung** auf $[0,1]$; Wertebereich $[0,1]$ (§2.2).
- **Fixpunkt:** $t=m$ liefert $y=0{,}5$, d. h. $\mathrm{MTF}(s + m\,(h-s)) = 0{,}5$.
- **Identität:** $m=0{,}5$ ergibt $y=t$ auf $[s,h]$ (unabhängig von $s,h$); außerhalb $[s,h]$ Clip.
- $s$ (Schwarzpunkt/shadows/lo), $h$ (Weißpunkt/highlights/hi), $m$ (Mitteltöne) absolut in $[0,1]$ wie in Siril. UI-Beschriftung im MTF-Fenster: „Schwarzpunkt", „Mitteltöne", „Weißpunkt".
- Der mittlere Zweig ist eine gebrochenrationale Funktion (Möbius-Transformation in $t$).
- Außerhalb $[s,h]$ wird geclippt (Shadow-/Highlight-Clip).

## 4. Inverse Transformation

Umkehrung des mittleren Zweigs (auf $[s,h]$ bijektiv, $0<m<1$): mit
$t = \dfrac{m\,y}{(1-m) - (1-2m)\,y}$ und $x = s + t\,(h-s)$,

$$x = \begin{cases}
\le s, & y = 0 \\[1.5ex]
s + \dfrac{m\,y\,(h-s)}{(1-m) - (1-2m)\,y}, & 0 < y < 1 \\[2.5ex]
\ge h, & y = 1
\end{cases}$$

**Roundtrip-Bedingung (Verlustfreiheitsnachweis auf $[s,h]$):**

$$x = \mathrm{MTF}^{-1}(\mathrm{MTF}(x)) \quad \forall x \in [s,h], \quad \lvert \Delta \rvert \le 10^{-6} \;(\text{bei double})$$

Außerhalb $[s,h]$ ist die MTF gewollt nicht reversibel (Clip auf 0 bzw. 1).

## 5. Kanalweise Anwendung bei Farbbildern (2026-12-13)

Die MTF ist eine **skalare Funktion** (§1–§4, kanal-agnostisch). Bei Farbbildern
(RGBX64) wird sie **kanalweise** angewendet: Für jeden ausgewählten Kanal
$c \in \{R, G, B\}$ gilt $y_c = \mathrm{MTF}(x_c; s, m, h)$ mit **einem
gemeinsamen Parametersatz** $(s, m, h)$ — die Parameter werden nicht pro Kanal
getrennt geführt. Welche Kanäle die aktuelle Transformation erhalten, wird im
MTF-Funktionsfenster über die **Farb-Checkboxen R/G/B** ausgewählt
(unbeschriftet, in Kanal-Farbe eingefärbt; mehrere Kanäle
 können gleichzeitig ausgewählt sein; Voreinstellung: alle drei, d. h.
 bisheriges RGB-Verhalten). Nicht ausgewählte Kanäle bleiben unverändert.

- **Mathematik:** identisch zu §3, angewendet auf den jeweiligen Kanal;
  Randbedingungen (§2) gelten unverändert für den gemeinsamen Parametersatz.
- **Autostretch: ungerkettet** (User-Entscheid 2026-12-13): jeder Kanal wird
  **einzeln** gestreckt — pro Kanal $c$ eigene Parameter $(s_c, m_c, h_c)$,
  bestimmt nach §6 (sigma-/zielhelligkeits-basiert, Siril-kompatibel; der
  frühere perzentil-basierte Ansatz 1 %/99 % mit $m=0{,}5$ ist damit abgelöst).
  *Verkettet* (alle Kanäle gemeinsam mit einem Parametersatz) ist dagegen die
  manuelle MTF im Funktionsfenster.

## 6. Autostretch: Bestimmung der Parameter (2026-12-13)

Rein **histogrammbasiert** — es werden keine Pixelinhalte analysiert, sondern
statistische Kennzahlen des Histogramms (Quelle: Siril Docs, Image Stretching;
Anhang „auto-stretch-bei-mtf-bestimmung-der-parameter.md"). Ablösung des
bisherigen perzentil-basierten Ansatzes (1 %/99 %, $m=0{,}5$).

- **Schwarzpunkt $s$ (Shadows):** Sigma-Clipping am Hintergrundpeak — Hauptpeak
  des Histogramms (Himmelshintergrund) finden, $\sigma$ des Peaks schätzen,
  $s = \text{Peak} - 2{,}8\,\sigma$ (Siril-Standard). Pixel darunter werden auf 0
  geclippt (entfernt den Rauschfuß).
- **Weißpunkt $h$ (Highlights):** fix $h = 1{,}0$ (Sättigung — ein Verschieben
  brennt Sterne aus); nur bei signifikant unterbelichteten Bildern echtes
  Maximum bzw. hohes Perzentil (z. B. 99,9 %).
- **Mittelton $m$:** so gewählt, dass der Hintergrund-Median $x_p$ auf die
  Zielhelligkeit $y = 0{,}25$ abgebildet wird, d. h. $\mathrm{MTF}(x_p) = 0{,}25$.
  Aus der MTF-Gleichung (§3) nach $m$ aufgelöst, mit $t = \frac{x_p - s}{h - s}$:
  $$m = \frac{t\,(1-y)}{t + y\,(1-2t)}, \qquad y = 0{,}25 \text{ (fix, Siril-Default)}$$
  (Korrektur 2026-12-13: die ursprüngliche Anhang-Formel
  $m = \frac{x_p(1-2y)}{y(1-2x_p)+x_p-y}$ liefert fälschlich $m=1$; die korrekte
  Inversion steht oben und ist per Unit-Test gegen $\mathrm{MTF}(x_p)=0{,}25$ geprüft.)
- **Farbbilder:** über die Einstellung **„Linked"** im Menü Einstellungen
  (**Default aus = ungerkettet**): abgewählt = jeder Kanal $c$ einzeln mit eigenen
  Parametern $(s_c, m_c, h_c)$ aus dem jeweiligen Kanalhistogramm; an =
  **verkettet** (ein gemeinsamer Parametersatz aus der Luminanz für alle Kanäle).
  User-Entscheid 2026-12-13 (Default bleibt ungerkettet, per Linked-Checkbox
  auf verkettet umschaltbar). Gilt nur für Autostretch — die manuelle MTF bleibt
  verkettet (§5).
- **Graustufen:** ein Parametersatz aus dem Mono-Histogramm.

**Ablauf pro Kanal:** Histogramm berechnen → Peak finden → $\sigma$ schätzen →
$s$ setzen (Peak − 2,8σ) → Hintergrund-Median $x_p$ ermitteln → $m$ aus der
Zielhelligkeitsbedingung lösen → $h = 1{,}0$. Randbedingungen aus §2.1 gelten
unverändert; bei degeneriertem Histogramm Identität ($s=0$, $m=0{,}5$, $h=1$).
