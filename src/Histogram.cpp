#include "Histogram.h"

#include <algorithm>
#include <cmath>

namespace Histogram {

namespace {
void addChannel(const QImage &src, bool gray, int c, Data &data)
{
    for (int y = 0; y < src.height(); ++y) {
        const quint16 *line = reinterpret_cast<const quint16 *>(src.constScanLine(y));
        for (int x = 0; x < src.width(); ++x) {
            const quint16 v = gray ? line[x] : line[4 * x + c];
            ++data[v >> 8];
        }
    }
}
} // namespace

Data compute(const QImage &image, Channel channel)
{
    Data data{};
    if (image.isNull() || channel == Channel::RGB)
        return data;

    const bool gray = image.format() == QImage::Format_Grayscale16;
    const QImage src = gray ? image : image.convertToFormat(QImage::Format_RGBX64);

    switch (channel) {
    case Channel::Mono:
    case Channel::R:
        addChannel(src, gray, 0, data);
        break;
    case Channel::G:
        addChannel(src, gray, gray ? 0 : 1, data);
        break;
    case Channel::B:
        addChannel(src, gray, gray ? 0 : 2, data);
        break;
    case Channel::RGB:
        break; // über computeAll
    }
    return data;
}

ChannelData computeAll(const QImage &image)
{
    ChannelData out{};
    if (image.isNull())
        return out;
    const bool gray = image.format() == QImage::Format_Grayscale16;
    const QImage src = gray ? image : image.convertToFormat(QImage::Format_RGBX64);
    addChannel(src, gray, 0, out.mono);
    if (gray) {
        out.r = out.g = out.b = out.mono;
    } else {
        addChannel(src, false, 0, out.r);
        addChannel(src, false, 1, out.g);
        addChannel(src, false, 2, out.b);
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
