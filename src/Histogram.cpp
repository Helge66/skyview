#include "Histogram.h"

#include <algorithm>
#include <cmath>

namespace Histogram {

namespace {
// 256 Bins: v >> 8; 65536 Bins (2026-12-18): v direkt.
<<<<<<< HEAD
template <std::size_t Bins, typename Data>
void addChannelImpl(const QImage &src, bool gray, int c, Data &data)
=======
template <typename Data>
void addChannel(const QImage &src, bool gray, int c, Data &data, int shift)
>>>>>>> af9355968ec4b588bc2405b1a5e6434d81501643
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
    addChannelImpl<kBins8>(src, gray, c, data);
}

void addChannel(const QImage &src, bool gray, int c, Data16 &data)
{
    addChannelImpl<kBins16>(src, gray, c, data);
}
} // namespace

Data8 compute(const QImage &image, Channel channel)
{
    Data8 data{};
    if (image.isNull() || channel == Channel::RGB)
        return data;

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

    const bool gray = image.format() == QImage::Format_Grayscale16;
    const QImage src = gray ? image : image.convertToFormat(QImage::Format_RGBX64);

    switch (channel) {
    case Channel::Mono:
    case Channel::R:
<<<<<<< HEAD
        addChannel(src, gray, 0, data);
        break;
    case Channel::G:
        addChannel(src, gray, gray ? 0 : 1, data);
        break;
    case Channel::B:
        addChannel(src, gray, gray ? 0 : 2, data);
=======
        addChannel(src, gray, 0, data, 0);
        break;
    case Channel::G:
        addChannel(src, gray, gray ? 0 : 1, data, 0);
        break;
    case Channel::B:
        addChannel(src, gray, gray ? 0 : 2, data, 0);
>>>>>>> af9355968ec4b588bc2405b1a5e6434d81501643
        break;
    case Channel::RGB:
        break;
    }
    return data;
}

ChannelData16 computeAll16(const QImage &image)
{
    ChannelData16 out;
<<<<<<< HEAD
    if (image.isNull())
=======
    out.mono = Data16(kBins16, 0);
    if (image.isNull()) {
        out.r = out.g = out.b = out.mono;
>>>>>>> af9355968ec4b588bc2405b1a5e6434d81501643
        return out;
    }
    const bool gray = image.format() == QImage::Format_Grayscale16;
    const QImage src = gray ? image : image.convertToFormat(QImage::Format_RGBX64);
<<<<<<< HEAD
    addChannel(src, gray, 0, out.mono);
    if (gray) {
        out.r = out.g = out.b = out.mono;
    } else {
        addChannel(src, false, 0, out.r);
        addChannel(src, false, 1, out.g);
        addChannel(src, false, 2, out.b);
=======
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
>>>>>>> af9355968ec4b588bc2405b1a5e6434d81501643
    }
    return out;
}

QVector<quint32> medianFilter(const QVector<quint32> &in)
{
    // D-Medianfilter, Fenster kCombFilterWindow (fix, ungerade); Ränder bleiben.
    // Nur Anzeige-Glättung (Kammschutz), Rohdaten bleiben erhalten.
    const int n = in.size();
    QVector<quint32> out(n);
    const int half = kCombFilterWindow / 2;
    for (int i = 0; i < n; ++i) {
        if (i < half || i >= n - half) {
            out[i] = in[i];
            continue;
        }
        // Median aus Fenster (klein, sortiertes Array reicht)
        std::array<quint32, kCombFilterWindow> w;
        for (int k = 0; k < kCombFilterWindow; ++k)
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
