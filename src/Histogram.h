#pragma once

#include <array>

#include <QImage>
#include <QVector>

// Histogramm-Berechnung (Phase 5, AG1 ) — reines Modul ohne GUI, unit-testbar.
// 256 Bins (Default); 16-Bit-Werte werden per >>8 aggregiert
// (specs/tech-stack.md § Architektur, specs/2026-12-13-phase5-histogram/requirements.md).
// Ergänzung 2026-12-18 (Phase 5 wiedereröffnet): kBins16 = 65536 Bins
// (16-Bit-Histogramm, 1 Bin pro 16-Bit-Wert) als wählbare Option.
namespace Histogram {

constexpr int kBins8 = 256;
constexpr int kBins16 = 65536; // 16-Bit-Histogramm (2026-12-18)

using Data8 = std::array<quint32, kBins8>;
using Data16 = QVector<quint32>;

enum class Channel {
    Mono, // Graustufenbild: einzelner Kanal
    RGB,  // Farbbild: alle drei Kanäle (jede Farbe eigener Graph)
    R,
    G,
    B
};

// Histogramme aller Kanäle (für RGB-Darstellung mit drei Linien).
// Bei Graustufenbild sind r/g/b == mono.
struct ChannelData8 {
    Data8 mono;
    Data8 r;
    Data8 g;
    Data8 b;
};

// 16-Bit-Variante (65536 Bins, 2026-12-18).
struct ChannelData16 {
    Data16 mono = Data16(kBins16, 0);
    Data16 r = Data16(kBins16, 0);
    Data16 g = Data16(kBins16, 0);
    Data16 b = Data16(kBins16, 0);
};

// Histogramm des Bildes (Format_RGBX64 oder Format_Grayscale16, 16-Bit-Pipeline).
// 16-Bit-Wert v landet in Bin (v >> 8). Bei Graustufenbild sind R/G/B == Mono.
// Phase 10 AG8 (HQ Mode): FPx4 (Float normiert auf [0,1]) — v landet in
// Bin floor(v * 256) (geclampt auf 255). Channel::RGB ist hier nicht
// zulässig (dafür computeAll).
Data8 compute(const QImage &image, Channel channel);

// Histogramme aller Kanäle auf einmal (Basis der RGB-Liniendarstellung).
// Phase 10 AG8: FPx4 — Bins über [0,1]; Mono (replizierter Kanal) ergibt
// r == g == b == mono (eine Linie wie bei Grayscale).
ChannelData8 computeAll(const QImage &image);

// 16-Bit-Varianten (65536 Bins): 16-Bit-Wert v landet in Bin v (kein >>8).
// 2026-12-18, Phase 5 wiedereröffnet. Phase 10 AG8: FPx4 — v in [0,1] landet
// in Bin floor(v * 65536) (geclampt auf 65535).
Data16 compute16(const QImage &image, Channel channel);
ChannelData16 computeAll16(const QImage &image);

// Phase 10 AG8: true, wenn das FPx4-Bild replizierte Kanäle hat (Mono als
// RGBX32FPx4 mit repliziertem Kanal — User-Entscheid 2026-12-23).
bool isReplicatedMono(const QImage &image);

// Kammfilter (2026-12-18): D-Medianfilter zur Glättung der Anzeige gegen den
// Kammefekt. Fenstergröße als Parameter (Phase 18 AG1: 3 oder 7, ungerade);
// Ränder unverändert. Nur für die Darstellung — Rohdaten (Tooltip) bleiben
// ungefiltert.
constexpr int kCombFilterWindowDefault = 3;
QVector<quint32> medianFilter(const QVector<quint32> &in, int window = kCombFilterWindowDefault);

// Nichtlineare Skalierung (log10) für die Y-Achse: liefert y in [0,1].
// count=0 wird auf den kleinsten darstellbaren Wert (kLogFloor) abgebildet,
// maxCount auf 1.
constexpr double kLogFloor = 1e-6;
double logScale(quint32 count, quint32 maxCount);

} // namespace Histogram
