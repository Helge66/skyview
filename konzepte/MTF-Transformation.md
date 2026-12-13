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
| $m = 0{,}5$, $s = 0$, $h = 1$ | Identität: $y = x$ |
| $m \to 0$ | extreme Aufhellung; Nenner $\to 0$, Grenzwert nicht definiert — Parameter abweisen (siehe 2.1) |
| $m \to 1$ | extreme Abdunkelung; analog — Parameter abweisen (siehe 2.1) |
| $m = 0$ oder $m = 1$ exakt | nicht definiert; als ungültig abweisen (einzige zulässige Reaktion — kein Grenzwert-Ersatz, da der Grenzwert nicht existiert) |
| $s = h$ | degeneriert, ungültig |

### 2.4 Verlustfreiheitsbedingungen

Die Transformation ist exakt reversibel, wenn gilt:

1. **Bijektivität:** $0 < m < 1$ und $s < h$ garantieren strenge Monotonie, damit Existenz der Inversen.
2. **Gleitkommaarithmetik:** Rechnung in `double`; die MTF selbst ist damit
   exakt reversibel (Roundtrip-Bedingung in §4). Die Ausgabe erfolgt in Float
   (BITPIX -32), solange das Zielformat Gleitkomma unterstützt.
   **Formatbedingte Quantisierung:** Speichert das Zielformat nur
   Ganzzahl-Bittiefen (z. B. 8-Bit-PNG/JPG), entsteht ein formatinhärenter
   Quantisierungsverlust. Dieser liegt in der Verantwortung des Formats, nicht
   der MTF, und ist — wie die Monitor-Anzeige — von Kernprinzip 5
   (mission.md „Verlustfreiheit", siehe auch specs/roadmap.md Querschnitt)
   ausgenommen. Innerhalb der Verarbeitungskette (Einlesen → Bearbeiten →
   Ausgeben) bleibt die MTF bei Gleitkomma-Zwischenstufen verlustfrei.
3. **Stetigkeit:** Die Teilfunktionen sind an den Übergängen $x = s$ und $x = h$ stetig; es existieren keine Sprünge.

## 3. Forward-Transformation

$$y = \begin{cases}
\dfrac{(m-1)\,x \cdot s}{(2m-1)\,s - m}, & 0 \le x < s \\[2.5ex]
\dfrac{m\,(x-s)}{m + (1-2m)\,(x-s)}, & s \le x < h \\[2.5ex]
\dfrac{m\,(h-1)\,(x-1)}{(h-1)\,(2m-1) - m\,(h-2)} + 1, & x \ge h
\end{cases}$$

Eigenschaften:

- **Strenge Monotonie** (steigend) auf $[0,1]$ unter den Randbedingungen aus 2.4.
- **Fixpunkt-Vorschrift:** $\mathrm{MTF}(m) = 0{,}5$; außerdem $\mathrm{MTF}(0) = 0$ und $\mathrm{MTF}(1) = 1$ bei $s=0$, $h=1$.
- **Nichtlinearität:** Der mittlere Zweig ist eine gebrochenrationale Funktion, keine Potenz- und keine Exponentialtransformation.

## 4. Inverse Transformation

Der mittlere Zweig, umgestellt nach $x$:

$$x = s + \frac{y \cdot m}{m - y\,(1-2m)}, \qquad y \in [\mathrm{MTF}(s),\, \mathrm{MTF}(h))$$

Der untere Zweig ($0 \le x < s$) lautet umgestellt:

$$x = y \cdot \frac{(2m-1)\,s - m}{(m-1)\,s}$$

Der obere Zweig ($x \ge h$) ergibt sich analog aus

$$x = 1 + \frac{(y-1)\left((h-1)(2m-1) - m(h-2)\right)}{m\,(h-1)}$$

**Roundtrip-Bedingung (Verlustfreiheitsnachweis):**

$$x = \mathrm{MTF}^{-1}(\mathrm{MTF}(x)) \quad \forall x \in [0,1], \quad \lvert \Delta \rvert \le 10^{-6} \;(\text{bei double})$$
