#pragma once

#include <QImage>
#include <QString>

#include "ImageDocument.h" // BayerPattern

// Phase 15 AG2: Debayer (Entmosaikieren von Bayer-Rohbildern).
// Namespace-Debayer analog MtfStretch — alle Algorithmen arbeiten intern
// auf einem float-Puffer normiert [0,1], unabhängig vom Quellformat.
// Ausgabe: RGBX64 (16-Bit-Pipeline) oder RGBX32FPx4 (HQ-Float-Pfad).
namespace Debayer {

// Interpolations-Algorithmen (User-Entscheid 2026-12-29 (2.)).
enum class Algorithm {
    RCD,        // Riemannian Color Demosaicing (Default)
    VNG4,       // Variable Number of Gradients, 4 Richtungen
    AMAZE,      // edge-aware mit Laplacian-Korrektur
    AHD,        // Adaptive Homogeneity-Directed
    DCB,        // Directional Correlation-Based
    HPHD,       // Homogeneity-Preserving HD
    IGV,        // Interpolated Green Value
    LMMSE,      // Linear Minimum Mean Square Error
    FastDebayer // bilinear (schnellste, Referenz)
};

// Alle verfügbaren Algorithmen (für Dropdown-Reihenfolge).
// RCD ist Default (Index 0).
const QList<Algorithm> &algorithms();
// Anzeigename für Dropdown-Menü (lokalisiert).
QString algorithmName(Algorithm algo);

// Wendet Debayer auf ein Mono-Bild (Bayer-CFA) an.
// mono: Grayscale16 oder RGBX32FPx4 (Mono, auf 3 Kanäle repliziert).
// pattern: Bayer-Muster (aus Metadaten oder manuell gewählt).
// algo: Interpolations-Algorithmus.
// Ausgabe: RGBX64 bei 16-Bit-Eingabe, RGBX32FPx4 bei FPx4-Eingabe.
// Rand: 2 Pixel (2×2-Pattern) per Clamping aus dem Inneren interpoliert.
// Wirft SkyviewError bei leerer Eingabe oder ungültigem Pattern.
QImage apply(const QImage &mono, Algorithm algo, BayerPattern pattern);

} // namespace Debayer
