#include "TiffWriter.h"

#include <QCoreApplication>

#include <tiffio.h>

#include "ImageDocument.h"
#include "SkyviewError.h"

namespace {
constexpr const char *kFunction = "TiffWriter::save";
QString tr(const char *s) { return QCoreApplication::translate("TiffWriter", s); }
} // namespace

void TiffWriter::save(const ImageDocument &document, const QString &path)
{
    QImage image = document.image().convertToFormat(QImage::Format_RGB888);
    TIFF *tif = TIFFOpen(path.toUtf8().constData(), "w");
    if (!tif)
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("TIFF-Datei nicht zum Schreiben anlegen: %1").arg(path));

    const int width = image.width();
    const int height = image.height();
    TIFFSetField(tif, TIFFTAG_IMAGEWIDTH, width);
    TIFFSetField(tif, TIFFTAG_IMAGELENGTH, height);
    TIFFSetField(tif, TIFFTAG_SAMPLESPERPIXEL, 3);
    TIFFSetField(tif, TIFFTAG_BITSPERSAMPLE, 8);
    TIFFSetField(tif, TIFFTAG_ORIENTATION, ORIENTATION_TOPLEFT);
    TIFFSetField(tif, TIFFTAG_PLANARCONFIG, PLANARCONFIG_CONTIG);
    TIFFSetField(tif, TIFFTAG_PHOTOMETRIC, PHOTOMETRIC_RGB);
    TIFFSetField(tif, TIFFTAG_ROWSPERSTRIP, TIFFDefaultStripSize(tif, 0));

    for (int y = 0; y < height; ++y) {
        if (TIFFWriteScanline(tif, image.scanLine(y), y, 0) < 0) {
            TIFFClose(tif);
            throw SkyviewError(QString::fromLatin1(kFunction), tr("TIFF-Schreiben fehlgeschlagen"));
        }
    }
    TIFFClose(tif);
}
