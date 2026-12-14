#include "MtfStretch.h"

#include <algorithm>
#include <vector>

#include <QCoreApplication>

#include "SkyviewError.h"

namespace {
constexpr const char *kFunction = "MtfStretch";
QString tr(const char *s) { return QCoreApplication::translate("MtfStretch", s); }

constexpr double kAutoLowPercentile = 0.01;  // s: 1 %-Perzentil (Autostretch)
constexpr double kAutoHighPercentile = 0.99; // h: 99 %-Perzentil (Autostretch)

double clamp01(double v)
{
    return v < 0.0 ? 0.0 : (v > 1.0 ? 1.0 : v);
}
} // namespace

bool MtfStretch::isValid(const Parameters &p)
{
    // konzept §2.1 (Siril-kompatibel 2026-12-13): 0<=s<h<=1, 0<m<1
    return p.s >= 0.0 && p.h <= 1.0 && p.s < p.h && p.m > 0.0 && p.m < 1.0;
}

double MtfStretch::apply(double x, const Parameters &p)
{
    if (!isValid(p))
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("Ungültige MTF-Parameter (erwartet 0<=s<h<=1, 0<m<1)"));
    x = clamp01(x);
    const double s = p.s;
    const double h = p.h;
    if (x <= s)
        return 0.0; // Shadow-Clip (konzept §3, Siril-kompatibel)
    if (x >= h)
        return 1.0; // Highlight-Clip
    const double t = (x - s) / (h - s);
    const double m = p.m; // Siril: m absolut auf dem normalisierten Intervall
    const double denom = m + (1.0 - 2.0 * m) * t;
    if (denom == 0.0)
        return x;
    return (1.0 - m) * t / denom; // = (m-1)*t / ((2m-1)*t - m), identisch zu Siril
}

double MtfStretch::applyInverse(double y, const Parameters &p)
{
    if (!isValid(p))
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("Ungültige MTF-Parameter (erwartet 0<=s<h<=1, 0<m<1)"));
    y = clamp01(y);
    const double s = p.s;
    const double h = p.h;
    if (y <= 0.0)
        return s;
    if (y >= 1.0)
        return h;
    const double m = p.m;
    const double denom = (1.0 - m) - (1.0 - 2.0 * m) * y;
    if (denom == 0.0)
        return y;
    const double t = m * y / denom;
    return s + t * (h - s);
}

QImage MtfStretch::applyToImage(const QImage &image, const Parameters &p, int channelMask)
{
    if (!isValid(p))
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("Ungültige MTF-Parameter (erwartet 0<=s<h<=1, 0<m<1)"));
    if (image.isNull())
        return image;

    // 16-Bit-Pipeline: RGBX64 (4x quint16) oder Grayscale16; 8-Bit-Eingaben
    // werden auf 16 Bit hochskaliert. Rechnung in double, Ausgabe 16 Bit.
    const bool gray = image.format() == QImage::Format_Grayscale8
                        || image.format() == QImage::Format_Grayscale16;
    const QImage src = image.convertToFormat(gray ? QImage::Format_Grayscale16
                                                 : QImage::Format_RGBX64);
    QImage out(src.size(), src.format());
    const double maxVal = 65535.0;
    // Kanalmaske (konzept §5): nicht ausgewählte Kanäle bleiben unverändert.
    const bool useC[3] = {channelMask & kChannelR, channelMask & kChannelG, channelMask & kChannelB};

    for (int y = 0; y < src.height(); ++y) {
        const quint16 *inLine = reinterpret_cast<const quint16 *>(src.constScanLine(y));
        quint16 *outLine = reinterpret_cast<quint16 *>(out.scanLine(y));
        const int step = gray ? 1 : 4;
        for (int x = 0; x < src.width(); ++x) {
            for (int c = 0; c < (gray ? 1 : 3); ++c) {
                if (!gray && !useC[c]) {
                    outLine[x * step + c] = inLine[x * step + c]; // Kanal nicht ausgewählt
                    continue;
                }
                const double v = apply(inLine[x * step + c] / maxVal, p);
                outLine[x * step + c] = static_cast<quint16>(qRound(clamp01(v) * maxVal));
            }
            if (!gray)
                outLine[x * 4 + 3] = 65535; // X Kanal
        }
    }
    return out;
}

namespace {
// Ein Kanal perzentil-basiert bestimmen (16 Bit, 65536 Bins): s = 1 %-Perzentil,
// h = 99 %-Perzentil, m = 0,5; degeneriertes Histogramm -> Identität.
MtfStretch::Parameters autoFromHistogram(const std::vector<quint32> &hist, qint64 total)
{
    MtfStretch::Parameters p;
    auto percentileValue = [&](double fraction) {
        const qint64 target = qint64(total * fraction);
        qint64 cum = 0;
        for (int i = 0; i < 65536; ++i) {
            cum += hist[i];
            if (cum >= target && target > 0)
                return i / 65535.0;
        }
        return 1.0;
    };
    p.s = percentileValue(kAutoLowPercentile);
    p.h = percentileValue(kAutoHighPercentile);
    p.m = 0.5;
    if (!(p.s < p.h)) { // degeneriertes Histogramm -> Identität
        p.s = 0.0;
        p.m = 0.5;
        p.h = 1.0;
    }
    return p;
}
} // namespace

MtfStretch::AutoParameters MtfStretch::estimateAuto(const QImage &image)
{
    AutoParameters out; // Default: Identität
    if (image.isNull())
        return out;

    // Autostretch ungerkettet (konzept §5): jeder Kanal einzeln aus seinem Kanalhistogramm.
    const QImage src = image.convertToFormat(
        (image.format() == QImage::Format_Grayscale8 || image.format() == QImage::Format_Grayscale16)
            ? QImage::Format_Grayscale16
            : QImage::Format_RGBX64);
    const bool gray = src.format() == QImage::Format_Grayscale16;
    const qint64 total = qint64(src.width()) * src.height();
    std::vector<quint32> histMono(65536, 0), histR(65536, 0), histG(65536, 0), histB(65536, 0);
    for (int y = 0; y < src.height(); ++y) {
        const quint16 *line = reinterpret_cast<const quint16 *>(src.constScanLine(y));
        for (int x = 0; x < src.width(); ++x) {
            if (gray) {
                ++histMono[line[x]];
            } else {
                ++histR[line[x * 4]];
                ++histG[line[x * 4 + 1]];
                ++histB[line[x * 4 + 2]];
            }
        }
    }
    out.mono = autoFromHistogram(histMono, total);
    if (gray) {
        out.r = out.g = out.b = out.mono;
    } else {
        out.r = autoFromHistogram(histR, total);
        out.g = autoFromHistogram(histG, total);
        out.b = autoFromHistogram(histB, total);
    }
    return out;
}
