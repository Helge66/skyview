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

// 16-Bit-Pipeline: voller BITPIX-Bereich linear auf [0, 65535] (kein min-max-Crush,
// dunkler Hintergrund bleibt > 0 — Siril-kompatibel).
quint16 toWord(float value, double scale, bool clamp01 = false)
{
    if (std::isnan(value))
        return 0;
    double v = value;
    if (clamp01 && (v < 0.0 || v > 1.0))
        v = v < 0.0 ? 0.0 : 1.0; // float-Daten außerhalb [0,1] clampen
    v *= scale;
    return static_cast<quint16>(v < 0.0 ? 0 : (v > 65535.0 ? 65535.0 : v));
}

} // namespace

std::unique_ptr<ImageDocument> FitsLoader::load(const QString &path, bool hqMode)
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
    // Phase 10 AG5: Quell-Bittiefe/-Typ für die Toolbar-Kurzinfo hinterlegen
    // (Bittiefe der Datei, unabhängig von der internen Pipeline).
    metadata.insert(QStringLiteral("sourceBitDepth"), QString::number(qAbs(bitpix)));
    metadata.insert(QStringLiteral("sourceDataType"),
                    bitpix < 0 ? QStringLiteral("float") : QStringLiteral("int"));

    // FITS-Standard: erste Zeile unten (BOTTOM-UP); Siril schreibt optional
    // ROWORDER=TOP-DOWN — dann entfällt das Spiegeln.
    const bool topDown =
        metadata.value(QStringLiteral("ROWORDER")).compare(QStringLiteral("TOP-DOWN"), Qt::CaseInsensitive) == 0;

    // Phase 10 HQ Mode: >16-Bit-Quellen (BITPIX 32/64/-32/-64) bei HQ an
    // verlustfrei als Float halten (Format_RGBX32FPx4, normiert auf [0,1];
    // Mono wird auf 3 Kanäle repliziert — Qt kennt kein Grayscale-Float-Format).
    const bool hqFloat = hqMode && (bitpix == 32 || bitpix == 64 || bitpix == -32 || bitpix == -64);

    const long long planeSize = width * height;
    const long long total = planeSize * channels;

    if (hqFloat) {
        // HQ: als double lesen (volle Präzision für BITPIX 64/-64).
        std::vector<double> data(static_cast<size_t>(total));
        double nullValue = std::numeric_limits<double>::quiet_NaN();
        int anyNull = 0;
        LONGLONG firstPixel[3] = {1, 1, 1};
        if (fits_read_pixll(guard.fptr, TDOUBLE, firstPixel, total, &nullValue, data.data(), &anyNull, &status) != 0)
            throwFits(tr("Bilddaten lesen fehlgeschlagen"), status);

        // Normierung auf [0,1]: Float-Quellen (BITPIX < 0) wie bisher clampen;
        // Integer-Quellen linear auf ihren Maximalwert skalieren.
        auto toFloat01 = [&](double v) -> float {
            if (std::isnan(v))
                return 0.0f;
            if (bitpix < 0) { // -32/-64 float: Werte in [0,1]
                if (v < 0.0)
                    v = 0.0;
                else if (v > 1.0)
                    v = 1.0;
            } else if (bitpix == 32) {
                v /= 2147483647.0;
            } else { // 64
                v /= 9223372036854775807.0;
            }
            return static_cast<float>(v);
        };

        QImage image(static_cast<int>(width), static_cast<int>(height), QImage::Format_RGBX32FPx4);
        for (long long y = 0; y < height; ++y) {
            const long long srcY = topDown ? y : height - 1 - y;
            float *dst = reinterpret_cast<float *>(image.scanLine(static_cast<int>(y)));
            for (long long x = 0; x < width; ++x) {
                const long long base = srcY * width + x;
                if (channels == 3) {
                    dst[4 * x + 0] = toFloat01(data[base]);
                    dst[4 * x + 1] = toFloat01(data[base + planeSize]);
                    dst[4 * x + 2] = toFloat01(data[base + 2 * planeSize]);
                    dst[4 * x + 3] = 1.0f; // X Kanal
                } else {
                    // Mono: Grauwert auf alle drei Kanäle replizieren.
                    const float v = toFloat01(data[base]);
                    dst[4 * x + 0] = v;
                    dst[4 * x + 1] = v;
                    dst[4 * x + 2] = v;
                    dst[4 * x + 3] = 1.0f;
                }
            }
        }
        return std::make_unique<ImageDocument>(image, metadata, path);
    }

    // Bilddaten als float lesen (cfitsio konvertiert BITPIX transparent).
    std::vector<float> data(static_cast<size_t>(total));
    float nullValue = std::numeric_limits<float>::quiet_NaN();
    int anyNull = 0;
    LONGLONG firstPixel[3] = {1, 1, 1}; // ein Startindex pro Achse
    if (fits_read_pixll(guard.fptr, TFLOAT, firstPixel, total, &nullValue, data.data(), &anyNull, &status) != 0)
        throwFits(tr("Bilddaten lesen fehlgeschlagen"), status);

    // Lineare (rohe) Darstellung ohne Stretch: volle BITPIX-Range linear auf
    // [0, 65535] (16-Bit-Pipeline, kein min-max-Crush).
    double scale = 1.0;
    bool clamp01 = false;
    switch (bitpix) {
    case 8: scale = 65535.0 / 255.0; break;
    case 16: scale = 1.0; break;
    case 32: scale = 65535.0 / 2147483647.0; break;
    default: scale = 65535.0; clamp01 = true; break; // -32/-64 float: Werte in [0,1]
    }

    QImage image;
    if (channels == 3)
        image = QImage(static_cast<int>(width), static_cast<int>(height), QImage::Format_RGBX64);
    else
        image = QImage(static_cast<int>(width), static_cast<int>(height), QImage::Format_Grayscale16);

    for (long long y = 0; y < height; ++y) {
        // FITS-Standard: erste Zeile unten — für QImage spiegeln (außer TOP-DOWN).
        const long long srcY = topDown ? y : height - 1 - y;
        quint16 *dst = reinterpret_cast<quint16 *>(image.scanLine(static_cast<int>(y)));
        for (long long x = 0; x < width; ++x) {
            const long long base = srcY * width + x;
            if (channels == 3) {
                // FITS-Ebenen liegen getrennt (R, G, B), nicht pro Pixel verschachtelt.
                dst[4 * x + 0] = toWord(data[base], scale, clamp01);
                dst[4 * x + 1] = toWord(data[base + planeSize], scale, clamp01);
                dst[4 * x + 2] = toWord(data[base + 2 * planeSize], scale, clamp01);
                dst[4 * x + 3] = 65535; // X Kanal
            } else {
                dst[x] = toWord(data[base], scale, clamp01);
            }
        }
    }

    return std::make_unique<ImageDocument>(image, metadata, path);
}
