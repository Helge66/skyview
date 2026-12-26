#include "MtfStretch.h"

#include <algorithm>
#include <vector>

#include <QCoreApplication>

#include "SkyviewError.h"

namespace {
constexpr const char *kFunction = "MtfStretch";
QString tr(const char *s) { return QCoreApplication::translate("MtfStretch", s); }



double clamp01(double v)
{
    return v < 0.0 ? 0.0 : (v > 1.0 ? 1.0 : v);
}

// Phase 10 AG9: FPx4-Formate (Float normiert auf [0,1]).
bool isFpx4(QImage::Format f)
{
    return f == QImage::Format_RGBX32FPx4 || f == QImage::Format_RGBA32FPx4;
}

// Phase 10 AG9: Float v in [0,1] landet im 65536-Bin-Histogramm in Bin
// floor(v * 65536), geclampt auf 65535 (v=1.0 -> letzter Bin).
int floatToBin(float v)
{
    const double c = clamp01(v);
    int bin = static_cast<int>(c * 65536.0);
    if (bin > 65535)
        bin = 65535;
    return bin;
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

    // Phase 10 AG9: FPx4-Float-Pfad — Werte in [0,1], Rechnung in double,
    // Ausgabe bleibt FPx4 (Float verlustfrei, kein /65535).
    if (isFpx4(image.format())) {
        QImage out(image.size(), image.format());
        const bool useC[3] = {(channelMask & kChannelR) != 0, (channelMask & kChannelG) != 0,
                              (channelMask & kChannelB) != 0};
        for (int y = 0; y < image.height(); ++y) {
            const float *inLine = reinterpret_cast<const float *>(image.constScanLine(y));
            float *outLine = reinterpret_cast<float *>(out.scanLine(y));
            for (int x = 0; x < image.width(); ++x) {
                for (int c = 0; c < 3; ++c) {
                    if (!useC[c]) {
                        outLine[x * 4 + c] = inLine[x * 4 + c]; // Kanal nicht ausgewählt
                        continue;
                    }
                    const double v = apply(clamp01(inLine[x * 4 + c]), p);
                    outLine[x * 4 + c] = static_cast<float>(clamp01(v));
                }
                outLine[x * 4 + 3] = inLine[x * 4 + 3]; // X/Alpha-Kanal unverändert
            }
        }
        return out;
    }

    // 16-Bit-Pipeline: RGBX64 (4x quint16) oder Grayscale16; 8-Bit-Eingaben
    // werden auf 16 Bit hochskaliert. Rechnung in double, Ausgabe 16 Bit.
    const bool gray = image.format() == QImage::Format_Grayscale8
                        || image.format() == QImage::Format_Grayscale16;
    const QImage src = image.convertToFormat(gray ? QImage::Format_Grayscale16
                                                 : QImage::Format_RGBX64);
    QImage out(src.size(), src.format());
    const double maxVal = 65535.0;
    // Kanalmaske (konzept §5): nicht ausgewählte Kanäle bleiben unverändert.
    const bool useC[3] = {(channelMask & kChannelR) != 0, (channelMask & kChannelG) != 0,
                          (channelMask & kChannelB) != 0};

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
constexpr double kAutoSigma = 2.8;   // Siril-Standard: s = Peak - 2,8 sigma (konzept §6)
constexpr double kAutoTargetBg = 0.25; // Zielhelligkeit des Hintergrund-Medians (konzept §6)

// Autostretch-Parameter eines Kanals aus seinem 16-Bit-Histogramm (65536 Bins),
// nach konzept §6 (Siril-kompatibel, filters/mtf.c find_midtones_balance):
//   s = max(0, Median - 2,8*MADn), MADn = 1,4826*MAD (robuste Sigma am Median,
//       unempfindlich gegen helle Auslaeufer/Sterne)
//   h = 1,0 fix (Sättigung)
//   m so geloest, dass MTF(x_p) = 0,25 mit x_p = Median
// Degeneriertes Histogramm -> Identitaet.
MtfStretch::Parameters autoFromHistogram(const std::vector<quint32> &hist, qint64 total)
{
    MtfStretch::Parameters p; // Default: Identität
    if (total <= 0)
        return p;

    // 1. Median des Kanalhistogramms (Siril: median der usable pixels)
    const qint64 half = total / 2;
    qint64 cum = 0;
    int median = 0;
    for (int i = 0; i < 65536; ++i) {
        cum += hist[i];
        if (cum > half) {
            median = i;
            break;
        }
    }

    // 2. MAD (Median der absoluten Abweichungen vom Median), MADn = 1,4826*MAD
    //    Robust gegen Ausreisser (Sterne): im Gegensatz zur Stdabweichung des
    //    Gesamthistogramms dominiert der helle Auslaeufer nicht.
    double mad = 0.0;
    if (total > 1) {
        // kumulativ: acc enthaelt stets die Bins mit |i - median| <= d
        qint64 acc = hist[median];
        for (int d = 1; d < 65536 && acc <= half; ++d) {
            if (median - d >= 0)
                acc += hist[median - d];
            if (median + d <= 65535)
                acc += hist[median + d];
            if (acc > half)
                mad = d;
        }
    }
    const double madn = 1.4826 * mad;

    // 3. Schwarzpunkt: Median - 2,8*MADn, auf [0,1] klammern (Siril: max(0, ...))
    p.s = qBound(0.0, (median - kAutoSigma * madn) / 65535.0, 1.0);

    // 4. Weißpunkt fix 1,0 (Sättigung)
    p.h = 1.0;

    // 5. Hintergrund-Median x_p
    const double xp = median / 65535.0;

    // 6. Mittelton m aus der Zielhelligkeitsbedingung MTF(x_p) = y loesen (y = 0,25).
    //    Mit t = (x_p - s)/(h - s) und y = (1-m)t/(m+(1-2m)t) nach m aufgeloest:
    //    m = t*(1-y) / (t + y*(1-2t))
    const double y = kAutoTargetBg;
    const double t = qBound(0.0, (xp - p.s) / (p.h - p.s), 1.0);
    const double denom = t + y * (1.0 - 2.0 * t);
    double m = 0.5;
    if (std::fabs(denom) > 1e-12)
        m = t * (1.0 - y) / denom;
    p.m = qBound(1e-6, m, 1.0 - 1e-6); // §2.1: 0 < m < 1 exklusiv

    if (!(p.s < p.h)) { // degeneriert -> Identität
        p.s = 0.0;
        p.m = 0.5;
        p.h = 1.0;
    }
    return p;
}
} // namespace

MtfStretch::Parameters MtfStretch::estimateAutoLinked(const QImage &image)
{
    // Verkettet: gemeinsames Histogramm aller Kanäle (Luminanz-nahe), ein Satz Parameter.
    if (image.isNull())
        return Parameters{};
    // Phase 10 AG9: FPx4 — Float-Perzentilen (Bins über [0,1] in 65536 Bins).
    if (isFpx4(image.format())) {
        const qint64 total = qint64(image.width()) * image.height() * 3;
        std::vector<quint32> hist(65536, 0);
        for (int y = 0; y < image.height(); ++y) {
            const float *line = reinterpret_cast<const float *>(image.constScanLine(y));
            for (int x = 0; x < image.width(); ++x) {
                ++hist[floatToBin(line[x * 4])];
                ++hist[floatToBin(line[x * 4 + 1])];
                ++hist[floatToBin(line[x * 4 + 2])];
            }
        }
        return autoFromHistogram(hist, total);
    }
    const QImage src = image.convertToFormat(
        (image.format() == QImage::Format_Grayscale8 || image.format() == QImage::Format_Grayscale16)
            ? QImage::Format_Grayscale16
            : QImage::Format_RGBX64);
    const bool gray = src.format() == QImage::Format_Grayscale16;
    const qint64 total = qint64(src.width()) * src.height() * (gray ? 1 : 3);
    std::vector<quint32> hist(65536, 0);
    for (int y = 0; y < src.height(); ++y) {
        const quint16 *line = reinterpret_cast<const quint16 *>(src.constScanLine(y));
        for (int x = 0; x < src.width(); ++x) {
            if (gray) {
                ++hist[line[x]];
            } else {
                ++hist[line[x * 4]];
                ++hist[line[x * 4 + 1]];
                ++hist[line[x * 4 + 2]];
            }
        }
    }
    return autoFromHistogram(hist, total);
}

MtfStretch::AutoParameters MtfStretch::estimateAuto(const QImage &image)
{
    AutoParameters out; // Default: Identität
    if (image.isNull())
        return out;

    // Phase 10 AG9: FPx4 — Float-Perzentilen pro Kanal (Bins über [0,1]).
    if (isFpx4(image.format())) {
        const qint64 total = qint64(image.width()) * image.height();
        std::vector<quint32> histMono(65536, 0), histR(65536, 0), histG(65536, 0), histB(65536, 0);
        for (int y = 0; y < image.height(); ++y) {
            const float *line = reinterpret_cast<const float *>(image.constScanLine(y));
            for (int x = 0; x < image.width(); ++x) {
                ++histMono[floatToBin(line[x * 4])];
                ++histR[floatToBin(line[x * 4])];
                ++histG[floatToBin(line[x * 4 + 1])];
                ++histB[floatToBin(line[x * 4 + 2])];
            }
        }
        out.mono = autoFromHistogram(histMono, total);
        out.r = autoFromHistogram(histR, total);
        out.g = autoFromHistogram(histG, total);
        out.b = autoFromHistogram(histB, total);
        return out;
    }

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
