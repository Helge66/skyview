#include "Histogram.h"

#include <algorithm>
#include <cmath>

namespace Histogram {

Data compute(const QImage &image, Channel channel)
{
    Data data{};
    if (image.isNull())
        return data;

    const bool gray = image.format() == QImage::Format_Grayscale16;
    const QImage src = gray ? image : image.convertToFormat(QImage::Format_RGBX64);

    auto addChannel = [&](int c) {
        for (int y = 0; y < src.height(); ++y) {
            const quint16 *line = reinterpret_cast<const quint16 *>(src.constScanLine(y));
            for (int x = 0; x < src.width(); ++x) {
                const quint16 v = gray ? line[x] : line[4 * x + c];
                ++data[v >> 8];
            }
        }
    };

    switch (channel) {
    case Channel::Mono:
    case Channel::R:
        addChannel(0);
        break;
    case Channel::G:
        addChannel(gray ? 0 : 1);
        break;
    case Channel::B:
        addChannel(gray ? 0 : 2);
        break;
    case Channel::Luminance:
        if (gray) {
            addChannel(0);
        } else {
            addChannel(0);
            addChannel(1);
            addChannel(2);
        }
        break;
    }
    return data;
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
