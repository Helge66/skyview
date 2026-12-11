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

    QImage image(static_cast<int>(width), static_cast<int>(height),
                 channels == 3 ? QImage::Format_RGB888 : QImage::Format_Grayscale8);
    const size_t rowBytes = static_cast<size_t>(width) * spp * (bps / 8);
    std::vector<uchar> row(rowBytes);

    for (uint32_t y = 0; y < height; ++y) {
        if (TIFFReadScanline(tif, row.data(), y, 0) < 0) {
            TIFFClose(tif);
            throw SkyviewError(QString::fromLatin1(kFunction), tr("TIFF-Bilddaten nicht lesbar"));
        }
        uchar *dst = image.scanLine(static_cast<int>(y));
        for (uint32_t x = 0; x < width; ++x) {
            if (bps == 8) {
                const uchar *px = row.data() + static_cast<size_t>(x) * spp;
                if (channels == 3) {
                    dst[3 * x + 0] = px[0];
                    dst[3 * x + 1] = px[1];
                    dst[3 * x + 2] = px[2];
                } else {
                    dst[x] = px[0];
                }
            } else if (bps == 32 && sampleFormat == 3) {
                // 32-bit float (z. B. Siril-TIFF): Wertebereich 0..1 linear auf 8 Bit.
                const float *px = reinterpret_cast<const float *>(row.data()) + static_cast<size_t>(x) * spp;
                auto toByte = [](float v) {
                    return static_cast<uchar>(v < 0.0f ? 0.0f : (v > 1.0f ? 255.0f : v * 255.0f));
                };
                if (channels == 3) {
                    dst[3 * x + 0] = toByte(px[0]);
                    dst[3 * x + 1] = toByte(px[1]);
                    dst[3 * x + 2] = toByte(px[2]);
                } else {
                    dst[x] = toByte(px[0]);
                }
            } else {
                TIFFClose(tif);
                throw SkyviewError(QString::fromLatin1(kFunction),
                                   tr("Nicht unterstütztes TIFF-Sampleformat (bps=%1, format=%2)")
                                       .arg(bps)
                                       .arg(sampleFormat));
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
