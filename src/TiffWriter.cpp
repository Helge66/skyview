#include "TiffWriter.h"

#include <QCoreApplication>
#include <vector>

#include <tiffio.h>

#include "ImageDocument.h"
#include "SkyviewError.h"

namespace {
constexpr const char *kFunction = "TiffWriter::save";
QString tr(const char *s) { return QCoreApplication::translate("TiffWriter", s); }
} // namespace

void TiffWriter::save(const ImageDocument &document, const QString &path)
{
    // 16-Bit-Pipeline: verlustfrei als 16 Bit pro Sample schreiben (kein 8-Bit-Crush).
    const QImage image = document.image().convertToFormat(QImage::Format_RGBX64);
    TIFF *tif = TIFFOpen(path.toUtf8().constData(), "w");
    if (!tif)
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("TIFF-Datei nicht zum Schreiben anlegen: %1").arg(path));

    const int width = image.width();
    const int height = image.height();
    TIFFSetField(tif, TIFFTAG_IMAGEWIDTH, width);
    TIFFSetField(tif, TIFFTAG_IMAGELENGTH, height);
    TIFFSetField(tif, TIFFTAG_SAMPLESPERPIXEL, 3);
    TIFFSetField(tif, TIFFTAG_BITSPERSAMPLE, 16);
    TIFFSetField(tif, TIFFTAG_SAMPLEFORMAT, SAMPLEFORMAT_UINT);
    TIFFSetField(tif, TIFFTAG_ORIENTATION, ORIENTATION_TOPLEFT);
    TIFFSetField(tif, TIFFTAG_PLANARCONFIG, PLANARCONFIG_CONTIG);
    TIFFSetField(tif, TIFFTAG_PHOTOMETRIC, PHOTOMETRIC_RGB);
    TIFFSetField(tif, TIFFTAG_ROWSPERSTRIP, TIFFDefaultStripSize(tif, 0));

    std::vector<quint16> row(static_cast<size_t>(width) * 3);
    for (int y = 0; y < height; ++y) {
        const quint16 *src = reinterpret_cast<const quint16 *>(image.constScanLine(y));
        for (int x = 0; x < width; ++x) {
            row[3 * x + 0] = src[4 * x + 0];
            row[3 * x + 1] = src[4 * x + 1];
            row[3 * x + 2] = src[4 * x + 2];
        }
        if (TIFFWriteScanline(tif, row.data(), y, 0) < 0) {
            TIFFClose(tif);
            throw SkyviewError(QString::fromLatin1(kFunction), tr("TIFF-Schreiben fehlgeschlagen"));
        }
    }
    TIFFClose(tif);
}
