#include "FitsWriter.h"

#include <vector>

#include <QCoreApplication>
#include <QSet>

#include <fitsio.h>

#include "ImageDocument.h"
#include "ImageIO.h"
#include "SkyviewError.h"

namespace {
constexpr const char *kFunction = "FitsWriter::save";
QString tr(const char *s) { return QCoreApplication::translate("FitsWriter", s); }

struct FitsFileGuard {
    fitsfile *fptr = nullptr;
    ~FitsFileGuard()
    {
        if (fptr) {
            int status = 0;
            fits_close_file(fptr, &status);
        }
    }
};

[[noreturn]] void throwFits(const QString &context, int status)
{
    char errtext[FLEN_ERRMSG] = {};
    fits_get_errstatus(status, errtext);
    throw SkyviewError(QString::fromLatin1(kFunction),
                       tr("%1: %2").arg(context, QString::fromUtf8(errtext)));
}
} // namespace

void FitsWriter::save(const ImageDocument &document, const QString &path)
{
    save(document, path, PixelFormat::Source);
}

void FitsWriter::save(const ImageDocument &document, const QString &path, PixelFormat pf)
{
    // Phase 10 AG11: Ziel-Pixelformat; Source = Einlese-Pixelformat (Metadaten).
    if (pf == PixelFormat::Source)
        pf = ImageIO::sourcePixelFormat(document);
    int bitpix = -32;
    int fitsType = TFLOAT; // Float direkt; Integer als unsigned + BZERO (s. u.)
    double bzero = 0.0;
    switch (pf) {
    case PixelFormat::Int8: bitpix = 8; fitsType = TBYTE; break; // 0..255 passt in signed byte? nein -> BZERO nicht noetig bei TBYTE? cfitsio: TBYTE ok (getestet)
    case PixelFormat::Int16: bitpix = 16; fitsType = TUSHORT; bzero = 32768.0; break;
    case PixelFormat::Int32: bitpix = 32; fitsType = TULONG; bzero = 2147483648.0; break;
    case PixelFormat::Float64: bitpix = -64; fitsType = TDOUBLE; break;
    case PixelFormat::Float32:
    case PixelFormat::Source: bitpix = -32; fitsType = TFLOAT; break;
    }

    QImage image = document.image();
    // Graustufen nur bei echtem Grayscale; FPx4 bleibt unverändert (Mono ist
    // repliziert als RGB) — Float verlustfrei, kein /65535.
    const bool isGray = imageIsGray(image);
    const bool isFloat = image.format() == QImage::Format_RGBX32FPx4
                         || image.format() == QImage::Format_RGBA32FPx4;
    if (!isFloat && !isGray)
        image = image.convertToFormat(QImage::Format_RGBX64);
    else if (isGray)
        image = image.convertToFormat(QImage::Format_Grayscale16);

    const long width = image.width();
    const long height = image.height();
    const long channels = isGray ? 1 : 3;
    long naxes[3] = {width, height, channels};
    const long total = width * height * channels;
    const long planeSize = width * height;

    // Phase 10 AG11: Werte verlustfrei ins Ziel-Pixelformat wandeln.
    // FPx4-Quelle: Float direkt (kein /65535); 16-Bit-Quelle: v/65535 als Basis.
    // Integer-Ziele: unsigned als signed-shifted + BZERO (kein conversion overflow).
    std::vector<float> dataF;
    std::vector<double> dataD;
    std::vector<uchar> data8;
    std::vector<ushort> data16;
    std::vector<ulong> data32;
    void *dataPtr = nullptr;
    const size_t n = static_cast<size_t>(total);
    switch (fitsType) {
    case TBYTE: data8.resize(n); dataPtr = data8.data(); break;
    case TUSHORT: data16.resize(n); dataPtr = data16.data(); break;
    case TULONG: data32.resize(n); dataPtr = data32.data(); break;
    case TFLOAT: dataF.resize(n); dataPtr = dataF.data(); break;
    default: dataD.resize(n); dataPtr = dataD.data(); break;
    }

    for (long y = 0; y < height; ++y) {
        for (long x = 0; x < width; ++x) {
            const long base = y * width + x;
            for (long c = 0; c < channels; ++c) {
                const double v = channel01(image, static_cast<int>(x), static_cast<int>(y),
                                           isGray ? 0 : static_cast<int>(c));
                const long idx = isGray ? base : base + c * planeSize;
                switch (fitsType) {
                case TBYTE: data8[idx] = static_cast<uchar>(qRound(v * 255.0)); break;
                case TUSHORT: data16[idx] = static_cast<ushort>(qRound(v * 65535.0)); break;
                case TULONG: data32[idx] = static_cast<ulong>(qRound(v * 4294967295.0)); break;
                case TFLOAT: dataF[idx] = static_cast<float>(v); break; // Float32: direkt, kein /65535
                default: dataD[idx] = v; break; // Float64
                }
            }
        }
    }

    FitsFileGuard guard;
    int status = 0;
    const QByteArray outPath = "!" + path.toUtf8(); // '!' = vorhandene Datei überschreiben
    if (fits_create_file(&guard.fptr, outPath.constData(), &status) != 0)
        throwFits(tr("FITS-Datei nicht anlegen"), status);
    if (fits_create_img(guard.fptr, bitpix, isGray ? 2 : 3, naxes, &status) != 0)
        throwFits(tr("FITS-Bild nicht anlegen"), status);
    // Integer-Ziele (BITPIX 16/32): BZERO VOR dem Schreiben setzen, dann
    // unsigned-Daten (TUSHORT/TULONG) — cfitsio rechnet sonst mit Overflow.
    if (bzero != 0.0) {
        if (fits_write_key(guard.fptr, TDOUBLE, "BZERO", &bzero, nullptr, &status) != 0)
            throwFits(tr("FITS-BZERO nicht schreiben"), status);
    }

    // Metadaten als Header-Keys. Pflichtkarten (SIMPLE/BITPIX/NAXIS*/EXTEND/
    // BSCALE/BZERO/...) hat cfitsio bereits gesetzt — Duplikate oder als String
    // geschriebene Pflichtkarten (z. B. BITPIX='-32') sind FITS-invalid und
    // bringen strikte Leser (z. B. Fitswork) zum Scheitern (2026-12-18).
    // Numerische Werte typgerecht als Zahl schreiben, Rest als String.
    static const QSet<QByteArray> kManagedKeys = {
        "SIMPLE", "BITPIX", "NAXIS", "NAXIS1", "NAXIS2", "NAXIS3",
        "EXTEND", "BSCALE", "BZERO", "END", "CHECKSUM", "DATASUM"
    };
    for (auto it = document.metadata().constBegin(); it != document.metadata().constEnd(); ++it) {
        const QByteArray key = it.key().toUtf8();
        if (key.size() > 8 || kManagedKeys.contains(key))
            continue;
        QByteArray value = it.value().toUtf8();
        if (key == "COMMENT" || key == "HISTORY") {
            fits_write_comment(guard.fptr, value.constData(), &status);
        } else {
            bool okInt = false;
            const qlonglong iv = value.toLongLong(&okInt);
            if (okInt) {
                const int v32 = static_cast<int>(iv);
                fits_write_key(guard.fptr, TINT, key.constData(), const_cast<int *>(&v32), nullptr, &status);
            } else {
                bool okDouble = false;
                const double dv = value.toDouble(&okDouble);
                if (okDouble)
                    fits_write_key(guard.fptr, TDOUBLE, key.constData(), const_cast<double *>(&dv), nullptr, &status);
                else
                    fits_write_key(guard.fptr, TSTRING, key.constData(), value.data(), nullptr, &status);
            }
        }
    }
    if (status != 0)
        throwFits(tr("FITS-Header nicht schreiben"), status);

    long firstPixel[3] = {1, 1, 1};
    if (fits_write_pix(guard.fptr, fitsType, firstPixel, total, dataPtr, &status) != 0)
        throwFits(tr("FITS-Bilddaten nicht schreiben"), status);
}
