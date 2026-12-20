#include "FitsWriter.h"

#include <vector>

#include <QCoreApplication>
#include <QSet>

#include <fitsio.h>

#include "ImageDocument.h"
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
    // 16-Bit-Pipeline: Dokument hält RGBX64/Grayscale16; FITS schreibt float (BITPIX -32).
    QImage image = document.image();
    const bool rgb = image.format() != QImage::Format_Grayscale8 && image.format() != QImage::Format_Grayscale16;
    image = image.convertToFormat(rgb ? QImage::Format_RGBX64 : QImage::Format_Grayscale16);

    const long width = image.width();
    const long height = image.height();
    const long channels = rgb ? 3 : 1;
    long naxes[3] = {width, height, channels};
    const long total = width * height * channels;
    std::vector<float> data(static_cast<size_t>(total));
    const long planeSize = width * height;

    for (long y = 0; y < height; ++y) {
        const quint16 *src = reinterpret_cast<const quint16 *>(image.constScanLine(static_cast<int>(y)));
        for (long x = 0; x < width; ++x) {
            const long base = y * width + x;
            if (rgb) {
                data[base] = src[4 * x + 0] / 65535.0f;
                data[base + planeSize] = src[4 * x + 1] / 65535.0f;
                data[base + 2 * planeSize] = src[4 * x + 2] / 65535.0f;
            } else {
                data[base] = src[x] / 65535.0f;
            }
        }
    }

    FitsFileGuard guard;
    int status = 0;
    const QByteArray outPath = "!" + path.toUtf8(); // '!' = vorhandene Datei überschreiben
    if (fits_create_file(&guard.fptr, outPath.constData(), &status) != 0)
        throwFits(tr("FITS-Datei nicht anlegen"), status);
    if (fits_create_img(guard.fptr, -32, rgb ? 3 : 2, naxes, &status) != 0)
        throwFits(tr("FITS-Bild nicht anlegen"), status);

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

    LONGLONG firstPixel[3] = {1, 1, 1};
    if (fits_write_pixll(guard.fptr, TFLOAT, firstPixel, total, data.data(), &status) != 0)
        throwFits(tr("FITS-Bilddaten nicht schreiben"), status);
}
