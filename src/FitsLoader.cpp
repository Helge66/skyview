#include "FitsLoader.h"

#include <cmath>
#include <limits>
#include <vector>

#include <QCoreApplication>
#include <QFileInfo>

#include <fitsio.h>

#include "SkyviewError.h"

namespace {

constexpr const char *kFunction = "FitsLoader::load";

QString tr(const char *sourceText)
{
    return QCoreApplication::translate("FitsLoader", sourceText);
}

// RAII: FITS-Datei wird auch im Fehlerfall geschlossen.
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

// Header-Karte "KEY     = 'value' / comment" in Schlüssel/Wert zerlegen.
QString parseCardValue(const QString &card)
{
    QString value = card.mid(8); // ab Spalte 9 (0-basiert 8)
    if (value.startsWith(QLatin1String("= ")))
        value = value.mid(2);
    else
        return value.trimmed();

    if (value.startsWith(QLatin1Char('\''))) {
        const int end = value.indexOf(QLatin1Char('\''), 1);
        return end > 0 ? value.mid(1, end - 1).trimmed() : value.mid(1).trimmed();
    }
    const int comment = value.indexOf(QLatin1Char('/'));
    return (comment >= 0 ? value.left(comment) : value).trimmed();
}

QMap<QString, QString> readHeader(fitsfile *fptr, int &status)
{
    QMap<QString, QString> metadata;
    int nkeys = 0;
    if (fits_get_hdrspace(fptr, &nkeys, nullptr, &status) != 0)
        return metadata;

    char card[FLEN_CARD] = {};
    for (int i = 1; i <= nkeys && status == 0; ++i) {
        card[0] = '\0';
        fits_read_record(fptr, i, card, &status);
        if (status != 0)
            break;
        const QString line = QString::fromUtf8(card);
        const QString key = line.left(8).trimmed();
        if (key.isEmpty())
            continue;
        if (key == QLatin1String("COMMENT") || key == QLatin1String("HISTORY")) {
            metadata[key] = metadata.value(key) + line.mid(8) + QLatin1Char('\n');
        } else {
            metadata.insert(key, parseCardValue(line));
        }
    }
    return metadata;
}

uchar toByte(float value, float minValue, double scale)
{
    if (std::isnan(value))
        return 0;
    const double v = (value - minValue) * scale;
    return static_cast<uchar>(v < 0.0 ? 0 : (v > 255.0 ? 255.0 : v));
}

} // namespace

std::unique_ptr<ImageDocument> FitsLoader::load(const QString &path)
{
    if (!QFileInfo::exists(path))
        throw SkyviewError(QString::fromLatin1(kFunction), tr("Datei existiert nicht: %1").arg(path));

    FitsFileGuard guard;
    int status = 0;

    if (fits_open_file(&guard.fptr, path.toUtf8().constData(), READONLY, &status) != 0)
        throwFits(tr("Datei öffnen fehlgeschlagen"), status);

    int bitpix = 0;
    int naxis = 0;
    long naxes[3] = {0, 0, 0};
    if (fits_get_img_param(guard.fptr, 3, &bitpix, &naxis, naxes, &status) != 0)
        throwFits(tr("Bildparameter lesen fehlgeschlagen"), status);

    if (naxis < 2 || naxis > 3)
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("Nicht unterstützte Achsenanzahl (NAXIS=%1)").arg(naxis));

    const long long width = naxes[0];
    const long long height = naxes[1];
    const int channels = (naxis == 3) ? static_cast<int>(naxes[2]) : 1;
    if (width <= 0 || height <= 0)
        throw SkyviewError(QString::fromLatin1(kFunction), tr("Ungültige Bildabmessungen"));
    if (channels != 1 && channels != 3)
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("Nicht unterstützter Farbraum (NAXIS3=%1): nur Graustufen und RGB")
                               .arg(channels));

    QMap<QString, QString> metadata = readHeader(guard.fptr, status);
    if (status != 0)
        throwFits(tr("Header lesen fehlgeschlagen"), status);

    // FITS-Standard: erste Zeile unten (BOTTOM-UP); Siril schreibt optional
    // ROWORDER=TOP-DOWN — dann entfällt das Spiegeln.
    const bool topDown =
        metadata.value(QStringLiteral("ROWORDER")).compare(QStringLiteral("TOP-DOWN"), Qt::CaseInsensitive) == 0;

    // Bilddaten als float lesen (cfitsio konvertiert BITPIX transparent).
    const long long planeSize = width * height;
    const long long total = planeSize * channels;
    std::vector<float> data(static_cast<size_t>(total));
    float nullValue = std::numeric_limits<float>::quiet_NaN();
    int anyNull = 0;
    LONGLONG firstPixel[3] = {1, 1, 1}; // ein Startindex pro Achse
    if (fits_read_pixll(guard.fptr, TFLOAT, firstPixel, total, &nullValue, data.data(), &anyNull, &status) != 0)
        throwFits(tr("Bilddaten lesen fehlgeschlagen"), status);

    // Lineare (rohe) Darstellung ohne Stretch: affine Abbildung des
    // Datenbereichs [min, max] auf [0, 255].
    float minValue = std::numeric_limits<float>::infinity();
    float maxValue = -std::numeric_limits<float>::infinity();
    for (float v : data) {
        if (!std::isnan(v)) {
            if (v < minValue)
                minValue = v;
            if (v > maxValue)
                maxValue = v;
        }
    }
    if (!std::isfinite(minValue) || !std::isfinite(maxValue) || maxValue <= minValue) {
        minValue = 0.0f;
        maxValue = 1.0f;
    }
    const double scale = 255.0 / static_cast<double>(maxValue - minValue);

    QImage image;
    if (channels == 3)
        image = QImage(static_cast<int>(width), static_cast<int>(height), QImage::Format_RGB888);
    else
        image = QImage(static_cast<int>(width), static_cast<int>(height), QImage::Format_Grayscale8);

    for (long long y = 0; y < height; ++y) {
        // FITS-Standard: erste Zeile unten — für QImage spiegeln (außer TOP-DOWN).
        const long long srcY = topDown ? y : height - 1 - y;
        uchar *dst = image.scanLine(static_cast<int>(y));
        for (long long x = 0; x < width; ++x) {
            const long long base = srcY * width + x;
            if (channels == 3) {
                // FITS-Ebenen liegen getrennt (R, G, B), nicht pro Pixel verschachtelt.
                dst[3 * x + 0] = toByte(data[base], minValue, scale);
                dst[3 * x + 1] = toByte(data[base + planeSize], minValue, scale);
                dst[3 * x + 2] = toByte(data[base + 2 * planeSize], minValue, scale);
            } else {
                dst[x] = toByte(data[base], minValue, scale);
            }
        }
    }

    return std::make_unique<ImageDocument>(image, metadata, path);
}
