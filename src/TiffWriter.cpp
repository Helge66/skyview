#include "TiffWriter.h"

#include <QCoreApplication>
#include <vector>

#include <tiffio.h>

#include "ImageDocument.h"
#include "ImageIO.h"
#include "SkyviewError.h"

namespace {
constexpr const char *kFunction = "TiffWriter::save";
QString tr(const char *s) { return QCoreApplication::translate("TiffWriter", s); }
} // namespace

void TiffWriter::save(const ImageDocument &document, const QString &path)
{
    save(document, path, PixelFormat::Source);
}

void TiffWriter::save(const ImageDocument &document, const QString &path, PixelFormat pf)
{
    // Phase 10 AG11: Ziel-Pixelformat; Source = Einlese-Pixelformat (Metadaten).
    if (pf == PixelFormat::Source)
        pf = ImageIO::sourcePixelFormat(document);
    // 16-Bit-Pipeline: verlustfrei als 16 Bit pro Sample schreiben (kein 8-Bit-Crush).
    // FPx4 bleibt unverändert (Float verlustfrei bei Float32).
    QImage image = document.image();
    const bool isFloat = image.format() == QImage::Format_RGBX32FPx4
                         || image.format() == QImage::Format_RGBA32FPx4;
    if (!isFloat && !imageIsGray(image))
        image = image.convertToFormat(QImage::Format_RGBX64);

    uint16_t bps = 16;
    uint16_t sampleFormat = SAMPLEFORMAT_UINT;
    switch (pf) {
    case PixelFormat::Int8: bps = 8; break;
    case PixelFormat::Int32: bps = 32; break;
    case PixelFormat::Float32: bps = 32; sampleFormat = SAMPLEFORMAT_IEEEFP; break;
    case PixelFormat::Float64: bps = 32; sampleFormat = SAMPLEFORMAT_IEEEFP; break; // TIFF: Float64 nicht unterstützt -> Float32
    case PixelFormat::Int16:
    case PixelFormat::Source: bps = 16; break;
    }

    TIFF *tif = TIFFOpen(path.toUtf8().constData(), "w");
    if (!tif)
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("TIFF-Datei nicht zum Schreiben anlegen: %1").arg(path));

    const int width = image.width();
    const int height = image.height();
    TIFFSetField(tif, TIFFTAG_IMAGEWIDTH, width);
    TIFFSetField(tif, TIFFTAG_IMAGELENGTH, height);
    TIFFSetField(tif, TIFFTAG_SAMPLESPERPIXEL, 3);
    TIFFSetField(tif, TIFFTAG_BITSPERSAMPLE, bps);
    TIFFSetField(tif, TIFFTAG_SAMPLEFORMAT, sampleFormat);
    TIFFSetField(tif, TIFFTAG_ORIENTATION, ORIENTATION_TOPLEFT);
    TIFFSetField(tif, TIFFTAG_PLANARCONFIG, PLANARCONFIG_CONTIG);
    TIFFSetField(tif, TIFFTAG_PHOTOMETRIC, PHOTOMETRIC_RGB);
    TIFFSetField(tif, TIFFTAG_ROWSPERSTRIP, TIFFDefaultStripSize(tif, 0));

    const size_t rowSamples = static_cast<size_t>(width) * 3;
    std::vector<quint8> row8(rowSamples);
    std::vector<quint16> row16(rowSamples);
    std::vector<quint32> row32(rowSamples);
    std::vector<float> rowF(rowSamples);
    void *rowPtr = row16.data();
    if (bps == 8 && sampleFormat == SAMPLEFORMAT_UINT) rowPtr = row8.data();
    else if (bps == 32 && sampleFormat == SAMPLEFORMAT_UINT) rowPtr = row32.data();
    else if (sampleFormat == SAMPLEFORMAT_IEEEFP) rowPtr = rowF.data();

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            for (int c = 0; c < 3; ++c) {
                const double v = channel01(image, x, y, c);
                const size_t i = 3 * static_cast<size_t>(x) + c;
                if (bps == 8 && sampleFormat == SAMPLEFORMAT_UINT)
                    row8[i] = static_cast<quint8>(qRound(v * 255.0));
                else if (bps == 32 && sampleFormat == SAMPLEFORMAT_UINT)
                    row32[i] = static_cast<quint32>(qRound(v * 4294967295.0));
                else if (sampleFormat == SAMPLEFORMAT_IEEEFP)
                    rowF[i] = static_cast<float>(v); // FPx4: Float direkt, kein /65535
                else
                    row16[i] = static_cast<quint16>(qRound(v * 65535.0));
            }
        }
        if (TIFFWriteScanline(tif, rowPtr, y, 0) < 0) {
            TIFFClose(tif);
            throw SkyviewError(QString::fromLatin1(kFunction), tr("TIFF-Schreiben fehlgeschlagen"));
        }
    }
    TIFFClose(tif);
}
