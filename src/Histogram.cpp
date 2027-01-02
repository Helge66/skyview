#include "Histogram.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace Histogram {

namespace {
// Phase 10 AG8: FPx4-Formate (Float normiert auf [0,1]).
bool isFpx4(QImage::Format f)
{
    return f == QImage::Format_RGBX32FPx4 || f == QImage::Format_RGBA32FPx4;
}

// 256 Bins: v >> 8; 65536 Bins (2026-12-18): v direkt.
template <typename Data>
void addChannel(const QImage &src, bool gray, int c, Data &data, int shift)
{
    for (int y = 0; y < src.height(); ++y) {
        const quint16 *line = reinterpret_cast<const quint16 *>(src.constScanLine(y));
        for (int x = 0; x < src.width(); ++x) {
            const quint16 v = gray ? line[x] : line[4 * x + c];
            ++data[v >> shift];
        }
    }
}

void addChannel(const QImage &src, bool gray, int c, Data8 &data)
{
    addChannel(src, gray, c, data, 8);
}

void addChannel(const QImage &src, bool gray, int c, Data16 &data)
{
    addChannel(src, gray, c, data, 0);
}

// Phase 10 AG8: FPx4 — Float v in [0,1] landet in Bin floor(v * bins),
// geclampt auf bins-1 (v=1.0 -> letzter Bin; analog v>>8 bei 16 Bit).
template <typename Data>
void addChannelFloat(const QImage &src, int c, Data &data, int bins)
{
    const int maxBin = bins - 1;
    for (int y = 0; y < src.height(); ++y) {
        const float *line = reinterpret_cast<const float *>(src.constScanLine(y));
        for (int x = 0; x < src.width(); ++x) {
            float v = line[4 * x + c];
            v = v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
            int bin = static_cast<int>(v * bins);
            if (bin > maxBin)
                bin = maxBin;
            ++data[bin];
        }
    }
}
} // namespace

Data8 compute(const QImage &image, Channel channel)
{
    Data8 data{};
    if (image.isNull() || channel == Channel::RGB)
        return data;

    // Phase 10 AG8: FPx4-Float-Pfad, Bins über [0,1]
    if (isFpx4(image.format())) {
        switch (channel) {
        case Channel::Mono:
        case Channel::R:
            addChannelFloat(image, 0, data, kBins8);
            break;
        case Channel::G:
            addChannelFloat(image, 1, data, kBins8);
            break;
        case Channel::B:
            addChannelFloat(image, 2, data, kBins8);
            break;
        case Channel::RGB:
            break; // über computeAll
        }
        return data;
    }

    const bool gray = image.format() == QImage::Format_Grayscale16;
    const QImage src = gray ? image : image.convertToFormat(QImage::Format_RGBX64);

    switch (channel) {
    case Channel::Mono:
    case Channel::R:
        addChannel(src, gray, 0, data, 8);
        break;
    case Channel::G:
        addChannel(src, gray, gray ? 0 : 1, data, 8);
        break;
    case Channel::B:
        addChannel(src, gray, gray ? 0 : 2, data, 8);
        break;
    case Channel::RGB:
        break; // über computeAll
    }
    return data;
}

ChannelData8 computeAll(const QImage &image)
{
    ChannelData8 out{};
    if (image.isNull())
        return out;
    // Phase 10 AG8: FPx4-Float-Pfad, Bins über [0,1]; Mono (replizierter
    // Kanal) -> r == g == b == mono.
    if (isFpx4(image.format())) {
        addChannelFloat(image, 0, out.mono, kBins8);
        addChannelFloat(image, 0, out.r, kBins8);
        addChannelFloat(image, 1, out.g, kBins8);
        addChannelFloat(image, 2, out.b, kBins8);
        return out;
    }
    const bool gray = image.format() == QImage::Format_Grayscale16;
    const QImage src = gray ? image : image.convertToFormat(QImage::Format_RGBX64);
    addChannel(src, gray, 0, out.mono, 8);
    if (gray) {
        out.r = out.g = out.b = out.mono;
    } else {
        addChannel(src, false, 0, out.r, 8);
        addChannel(src, false, 1, out.g, 8);
        addChannel(src, false, 2, out.b, 8);
    }
    return out;
}

Data16 compute16(const QImage &image, Channel channel)
{
    // 16-Bit-Histogramm (65536 Bins, 2026-12-18): v landet in Bin v.
    Data16 data(kBins16, 0);
    if (image.isNull() || channel == Channel::RGB)
        return data;

    // Phase 10 AG8: FPx4-Float-Pfad, Bins über [0,1]
    if (isFpx4(image.format())) {
        switch (channel) {
        case Channel::Mono:
        case Channel::R:
            addChannelFloat(image, 0, data, kBins16);
            break;
        case Channel::G:
            addChannelFloat(image, 1, data, kBins16);
            break;
        case Channel::B:
            addChannelFloat(image, 2, data, kBins16);
            break;
        case Channel::RGB:
            break;
        }
        return data;
    }

    const bool gray = image.format() == QImage::Format_Grayscale16;
    const QImage src = gray ? image : image.convertToFormat(QImage::Format_RGBX64);

    switch (channel) {
    case Channel::Mono:
    case Channel::R:
        addChannel(src, gray, 0, data, 0);
        break;
    case Channel::G:
        addChannel(src, gray, gray ? 0 : 1, data, 0);
        break;
    case Channel::B:
        addChannel(src, gray, gray ? 0 : 2, data, 0);
        break;
    case Channel::RGB:
        break;
    }
    return data;
}

ChannelData16 computeAll16(const QImage &image)
{
    ChannelData16 out;
    out.mono = Data16(kBins16, 0);
    if (image.isNull()) {
        out.r = out.g = out.b = out.mono;
        return out;
    }
    // Phase 10 AG8: FPx4-Float-Pfad, Bins über [0,1]; Mono (replizierter
    // Kanal) -> r == g == b == mono.
    if (isFpx4(image.format())) {
        addChannelFloat(image, 0, out.mono, kBins16);
        out.r = Data16(kBins16, 0);
        out.g = Data16(kBins16, 0);
        out.b = Data16(kBins16, 0);
        addChannelFloat(image, 0, out.r, kBins16);
        addChannelFloat(image, 1, out.g, kBins16);
        addChannelFloat(image, 2, out.b, kBins16);
        return out;
    }
    const bool gray = image.format() == QImage::Format_Grayscale16;
    const QImage src = gray ? image : image.convertToFormat(QImage::Format_RGBX64);
    addChannel(src, gray, 0, out.mono, 0);
    if (gray) {
        out.r = out.g = out.b = out.mono;
    } else {
        out.r = Data16(kBins16, 0);
        out.g = Data16(kBins16, 0);
        out.b = Data16(kBins16, 0);
        addChannel(src, false, 0, out.r, 0);
        addChannel(src, false, 1, out.g, 0);
        addChannel(src, false, 2, out.b, 0);
    }
    return out;
}

bool isReplicatedMono(const QImage &image)
{
    // Phase 10 AG8: FPx4-Mono wird als RGBX32FPx4 mit repliziertem Kanal
    // gehalten (Qt kennt kein Grayscale-Float-Format) — R == G == B für alle
    // Pixel bedeutet Mono.
    if (!isFpx4(image.format()))
        return false;
    for (int y = 0; y < image.height(); ++y) {
        const float *line = reinterpret_cast<const float *>(image.constScanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            if (line[4 * x + 0] != line[4 * x + 1] || line[4 * x + 0] != line[4 * x + 2])
                return false;
        }
    }
    return true;
}

QVector<quint32> medianFilter(const QVector<quint32> &in, int window)
{
    // D-Medianfilter, Fenster = window (ungerade, Phase 18 AG1: 3 oder 7);
    // Ränder bleiben. Nur Anzeige-Glättung (Kammschutz), Rohdaten bleiben erhalten.
    const int n = in.size();
    QVector<quint32> out(n);
    if (window < 1)
        window = 1;
    if (window % 2 == 0)
        ++window; // ungerade erzwingen
    const int half = window / 2;
    std::vector<quint32> w(window);
    for (int i = 0; i < n; ++i) {
        if (i < half || i >= n - half) {
            out[i] = in[i];
            continue;
        }
        // Median aus Fenster
        for (int k = 0; k < window; ++k)
            w[k] = in[i - half + k];
        std::sort(w.begin(), w.end());
        out[i] = w[half];
    }
    return out;
}

double logScale(quint32 count, quint32 maxCount)
{
    if (maxCount == 0)
        return 0.0;
    const double c = count == 0 ? kLogFloor : static_cast<double>(count);
    const double m = static_cast<double>(maxCount);
    const double y = std::log10(c) / std::log10(m);
    return y < 0.0 ? 0.0 : (y > 1.0 ? 1.0 : y);
}

} // namespace Histogram
