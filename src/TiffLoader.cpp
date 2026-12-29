#include "TiffLoader.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <vector>

#include <tiffio.h>

#include "SkyviewError.h"

namespace {
constexpr const char *kFunction = "TiffLoader::load";
QString tr(const char *s) { return QCoreApplication::translate("TiffLoader", s); }

// Phase 15 AG1: TIFFTAG_CFAPATTERN (33422) ist nicht in allen tiffio.h-Versionen
// definiert — hier manuell deklarieren.
#ifndef TIFFTAG_CFAPATTERN
#define TIFFTAG_CFAPATTERN 33422
#endif
} // namespace

std::unique_ptr<ImageDocument> TiffLoader::load(const QString &path, bool hqMode)
{
    TIFF *tif = TIFFOpen(path.toUtf8().constData(), "r");
    if (!tif)
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("Datei nicht als TIFF öffnen: %1").arg(path));

    uint32_t width = 0, height = 0;
    TIFFGetField(tif, TIFFTAG_IMAGEWIDTH, &width);
    TIFFGetField(tif, TIFFTAG_IMAGELENGTH, &height);
    if (width == 0 || height == 0) {
        TIFFClose(tif);
        throw SkyviewError(QString::fromLatin1(kFunction), tr("Ungültige TIFF-Abmessungen"));
    }
    uint16_t bps = 8, spp = 3, sampleFormat = 1;
    TIFFGetFieldDefaulted(tif, TIFFTAG_BITSPERSAMPLE, &bps);
    TIFFGetFieldDefaulted(tif, TIFFTAG_SAMPLESPERPIXEL, &spp);
    TIFFGetFieldDefaulted(tif, TIFFTAG_SAMPLEFORMAT, &sampleFormat);
    const int channels = (spp >= 3) ? 3 : 1;

    // 16-Bit-Pipeline: volle Quell-Range linear auf [0, 65535] (kein 8-Bit-Crush).
    if (bps != 8 && bps != 16 && !(bps == 32 && sampleFormat == 3)) {
        TIFFClose(tif);
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("Nicht unterstütztes TIFF-Sampleformat (bps=%1, format=%2)")
                               .arg(bps)
                               .arg(sampleFormat));
    }
    // Phase 10 HQ Mode: 32-Bit-Float-TIFF (>16 Bit) bei HQ an verlustfrei als
    // Float halten (Format_RGBX32FPx4, normiert auf [0,1]; Mono repliziert).
    const bool hqFloat = hqMode && bps == 32 && sampleFormat == 3;
    QImage image(static_cast<int>(width), static_cast<int>(height),
                 hqFloat ? QImage::Format_RGBX32FPx4
                         : (channels == 3 ? QImage::Format_RGBX64 : QImage::Format_Grayscale16));
    const size_t rowBytes = static_cast<size_t>(width) * spp * (bps / 8);
    std::vector<uchar> row(rowBytes);

    for (uint32_t y = 0; y < height; ++y) {
        if (TIFFReadScanline(tif, row.data(), y, 0) < 0) {
            TIFFClose(tif);
            throw SkyviewError(QString::fromLatin1(kFunction), tr("TIFF-Bilddaten nicht lesbar"));
        }
        for (uint32_t x = 0; x < width; ++x) {
            if (hqFloat) {
                // 32-Bit-Float im HQ Mode: Werte in [0,1] clampen, als Float halten.
                const float *px = reinterpret_cast<const float *>(row.data()) + static_cast<size_t>(x) * spp;
                auto toF = [](float v) {
                    if (v < 0.0f)
                        return 0.0f;
                    return v > 1.0f ? 1.0f : v;
                };
                float *fdst = reinterpret_cast<float *>(image.scanLine(static_cast<int>(y)));
                if (channels == 3) {
                    fdst[4 * x + 0] = toF(px[0]);
                    fdst[4 * x + 1] = toF(px[1]);
                    fdst[4 * x + 2] = toF(px[2]);
                    fdst[4 * x + 3] = 1.0f; // X Kanal
                } else {
                    const float v = toF(px[0]); // Mono repliziert
                    fdst[4 * x + 0] = v;
                    fdst[4 * x + 1] = v;
                    fdst[4 * x + 2] = v;
                    fdst[4 * x + 3] = 1.0f;
                }
                continue;
            }
            quint16 *dst = reinterpret_cast<quint16 *>(image.scanLine(static_cast<int>(y)));
            if (bps == 8) {
                // 8-Bit-Quelle: verlustfreie Hochskalierung ×257.
                const uchar *px = row.data() + static_cast<size_t>(x) * spp;
                if (channels == 3) {
                    dst[4 * x + 0] = static_cast<quint16>(px[0] * 257);
                    dst[4 * x + 1] = static_cast<quint16>(px[1] * 257);
                    dst[4 * x + 2] = static_cast<quint16>(px[2] * 257);
                    dst[4 * x + 3] = 65535; // X Kanal
                } else {
                    dst[x] = static_cast<quint16>(px[0] * 257);
                }
            } else if (bps == 16) {
                const quint16 *px = reinterpret_cast<const quint16 *>(row.data()) + static_cast<size_t>(x) * spp;
                if (channels == 3) {
                    dst[4 * x + 0] = px[0];
                    dst[4 * x + 1] = px[1];
                    dst[4 * x + 2] = px[2];
                    dst[4 * x + 3] = 65535; // X Kanal
                } else {
                    dst[x] = px[0];
                }
            } else { // bps == 32 && sampleFormat == 3
                // 32-bit float (z. B. Siril-TIFF): Wertebereich 0..1 linear auf 16 Bit.
                const float *px = reinterpret_cast<const float *>(row.data()) + static_cast<size_t>(x) * spp;
                auto toWord = [](float v) {
                    return static_cast<quint16>(v < 0.0f ? 0 : (v > 1.0f ? 65535.0f : v * 65535.0f));
                };
                if (channels == 3) {
                    dst[4 * x + 0] = toWord(px[0]);
                    dst[4 * x + 1] = toWord(px[1]);
                    dst[4 * x + 2] = toWord(px[2]);
                    dst[4 * x + 3] = 65535; // X Kanal
                } else {
                    dst[x] = toWord(px[0]);
                }
            }
        }
    }
    QMap<QString, QString> metadata;
    metadata.insert(QStringLiteral("size"), QStringLiteral("%1x%2").arg(width).arg(height));
    // Phase 10 AG5: Quell-Bittiefe/-Typ für die Toolbar-Kurzinfo hinterlegen.
    metadata.insert(QStringLiteral("sourceBitDepth"), QString::number(bps));
    metadata.insert(QStringLiteral("sourceDataType"),
                    sampleFormat == 3 ? QStringLiteral("float") : QStringLiteral("int"));
    char *desc = nullptr;
    if (TIFFGetField(tif, TIFFTAG_IMAGEDESCRIPTION, &desc) && desc)
        metadata.insert(QStringLiteral("ImageDescription"), QString::fromUtf8(desc));
    // Phase 15 AG1: PhotometricInterpretation + CFAPattern für Debayer-Erkennung.
    uint16_t photometric = 0;
    if (TIFFGetFieldDefaulted(tif, TIFFTAG_PHOTOMETRIC, &photometric))
        metadata.insert(QStringLiteral("PhotometricInterpretation"), QString::number(photometric));
    // CFAPattern (TIFFTAG_CFAPATTERN, Byte-Array 4 Werte: 0=R,1=G,2=B) als String.
    uint16_t cfaCount = 0;
    uint8_t *cfaPattern = nullptr;
    if (TIFFGetField(tif, TIFFTAG_CFAPATTERN, &cfaCount, &cfaPattern) && cfaCount >= 4 && cfaPattern) {
        // Kodierung: 0=R, 1=G, 2=B → z.B. [0,1,1,2] = RGGB
        auto colorChar = [](uint8_t v) -> QChar {
            switch (v) {
            case 0: return QLatin1Char('R');
            case 1: return QLatin1Char('G');
            case 2: return QLatin1Char('B');
            default: return QLatin1Char('?');
            }
        };
        QString patternStr;
        patternStr += colorChar(cfaPattern[0]);
        patternStr += colorChar(cfaPattern[1]);
        patternStr += colorChar(cfaPattern[2]);
        patternStr += colorChar(cfaPattern[3]);
        metadata.insert(QStringLiteral("CFAPattern"), patternStr);
    }
    TIFFClose(tif);

    return std::make_unique<ImageDocument>(image, metadata, path);
}
