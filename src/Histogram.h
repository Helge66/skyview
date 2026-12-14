#pragma once

#include <array>

#include <QImage>

// Histogramm-Berechnung (Phase 5, AG1) — reines Modul ohne GUI, unit-testbar.
// 256 Bins; 16-Bit-Werte werden per >>8 aggregiert (specs/tech-stack.md
// § Architektur, specs/2026-12-13-phase5-histogram/requirements.md).
namespace Histogram {

constexpr int kBins = 256;

using Data = std::array<quint32, kBins>;

enum class Channel {
    Mono, // Graustufenbild: einzelner Kanal
    RGB,  // Farbbild: alle drei Kanäle (jede Farbe eigener Graph)
    R,
    G,
    B
};

// Histogramme aller Kanäle (für RGB-Darstellung mit drei Linien).
// Bei Graustufenbild sind r/g/b == mono.
struct ChannelData {
    Data mono;
    Data r;
    Data g;
    Data b;
};

// Histogramm des Bildes (Format_RGBX64 oder Format_Grayscale16, 16-Bit-Pipeline).
// 16-Bit-Wert v landet in Bin (v >> 8). Bei Graustufenbild sind R/G/B == Mono.
// Channel::RGB ist hier nicht zulässig (dafür computeAll).
Data compute(const QImage &image, Channel channel);

// Histogramme aller Kanäle auf einmal (Basis der RGB-Liniendarstellung).
ChannelData computeAll(const QImage &image);

// Nichtlineare Skalierung (log10) für die Y-Achse: liefert y in [0,1].
// count=0 wird auf den kleinsten darstellbaren Wert (kLogFloor) abgebildet,
// maxCount auf 1.
constexpr double kLogFloor = 1e-6;
double logScale(quint32 count, quint32 maxCount);

} // namespace Histogram
