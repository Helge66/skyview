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

// Wendet die MTF auf ein Bild an (normalisiert auf Bittiefe, Rechnung in double,
// Rückgabe 8 Bit — formatbedingte Quantisierung siehe konzepte §2.4.2).
// Wirft SkyviewError bei ungültigen Parametern.
QImage applyToImage(const QImage &image, const Parameters &p);

// Autostretch: perzentil-basierte Bestimmung von s/m/h aus dem Bildhistogramm
// (User-Entscheid 2026-12-13). s = 1 %-Perzentil, h = 99 %-Perzentil, m = 0,5.
Parameters estimateAuto(const QImage &image);

} // namespace MtfStretch
