#include "TiffLoader.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <vector>

#include <tiffio.h>

#include "SkyviewError.h"

namespace {
constexpr const char *kFunction = "TiffLoader::load";
QString tr(const char *s) { return QCoreApplication::translate("TiffLoader", s); }
} // namespace

std::unique_ptr<ImageDocument> TiffLoader::load(const QString &path)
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
    QImage image(static_cast<int>(width), static_cast<int>(height),
                 channels == 3 ? QImage::Format_RGBX64 : QImage::Format_Grayscale16);
    const size_t rowBytes = static_cast<size_t>(width) * spp * (bps / 8);
    std::vector<uchar> row(rowBytes);

    for (uint32_t y = 0; y < height; ++y) {
        if (TIFFReadScanline(tif, row.data(), y, 0) < 0) {
            TIFFClose(tif);
            throw SkyviewError(QString::fromLatin1(kFunction), tr("TIFF-Bilddaten nicht lesbar"));
        }
        quint16 *dst = reinterpret_cast<quint16 *>(image.scanLine(static_cast<int>(y)));
        for (uint32_t x = 0; x < width; ++x) {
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
    char *desc = nullptr;
    if (TIFFGetField(tif, TIFFTAG_IMAGEDESCRIPTION, &desc) && desc)
        metadata.insert(QStringLiteral("ImageDescription"), QString::fromUtf8(desc));
    TIFFClose(tif);

    return std::make_unique<ImageDocument>(image, metadata, path);
}
