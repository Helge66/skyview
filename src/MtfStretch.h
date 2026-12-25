#pragma once

#include <QImage>

// MTF (Midtone Transfer Function) — Histogramm-Transformation aus Phase 4.
// Mathematik, Randbedingungen und Roundtrip siehe konzepte/MTF-Transformation.md.
// Parameter: s (shadows/Schwarzwert), m (midtones/Mitteltöne), h (highlights/Weißwert).
namespace MtfStretch {

struct Parameters {
    double s = 0.0; // Schwarzwert, 0..1
    double m = 0.5; // Mitteltöne, exklusiv 0..1
    double h = 1.0; // Weißwert, 0..1
};

// Prüft die Randbedingungen (konzept §2.1): 0<=s<=1, 0<m<1, 0<=h<=1, s<h.
// Rückgabe false bei ungültig.
bool isValid(const Parameters &p);

// Forward-Transformation MTF(x) für x in [0,1] (konzept §3), in double.
double apply(double x, const Parameters &p);

// Inverse MTF^-1(y) (konzept §4) — für Roundtrip-Tests.
double applyInverse(double y, const Parameters &p);

// Kanalmaske für kanalweise Anwendung (konzept §5): bit0 = R, bit1 = G, bit2 = B.
constexpr int kChannelR = 0x1;
constexpr int kChannelG = 0x2;
constexpr int kChannelB = 0x4;
constexpr int kChannelAll = kChannelR | kChannelG | kChannelB;

// Wendet die MTF auf ein Bild an (normalisiert auf Bittiefe, Rechnung in double).
// channelMask wählt bei Farbbildern die Kanäle, auf die die MTF wirkt
// (verkettet: gemeinsamer Parametersatz auf die ausgewählten Kanäle, konzept §5);
// nicht ausgewählte Kanäle bleiben unverändert. Bei Graustufen wirkt sie immer
// auf den einen Kanal. Wirft SkyviewError bei ungültigen Parametern.
// Phase 10 AG9: FPx4 bleibt FPx4 — Float-Pfad in [0,1] (kein /65535).
QImage applyToImage(const QImage &image, const Parameters &p, int channelMask = kChannelAll);

// Autostretch-Parameter, ungerkettet pro Kanal (konzept §5/§6): jeder Kanal einzeln
// sigma-/zielhelligkeits-basiert (s = Peak − 2,8σ, h = 1,0, m aus Zielhelligkeit 0,25).
struct AutoParameters {
    Parameters mono; // Graustufen
    Parameters r;
    Parameters g;
    Parameters b;
};
AutoParameters estimateAuto(const QImage &image);

// Autostretch verkettet (Linked an): ein Parametersatz aus dem kombinierten
// Histogramm aller Kanäle (Luminanz-nahe) für alle Kanäle gemeinsam (konzept §6).
Parameters estimateAutoLinked(const QImage &image);

} // namespace MtfStretch
