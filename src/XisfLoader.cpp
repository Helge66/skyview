#include "XisfLoader.h"

#include <cmath>

#include <QCoreApplication>
#include <QFile>
#include <QXmlStreamReader>

#include "SkyviewError.h"

namespace {
constexpr const char *kFunction = "XisfLoader::load";
QString tr(const char *s) { return QCoreApplication::translate("XisfLoader", s); }

struct XisfHeader {
    int width = 0;
    int height = 0;
    int channels = 0;
    QString sampleFormat;
    qint64 dataOffset = 0;
    qint64 dataSize = 0;
    QMap<QString, QString> keywords;
};

XisfHeader parseHeader(QIODevice &dev)
{
    XisfHeader h;
    // Aufbau: 8 Byte Magic "XISF0100", 8 Byte uint64 LE (Größe XML-Headerblock),
    // dann der XML-Header.
    dev.seek(8);
    const QByteArray sizeBytes = dev.read(8);
    if (sizeBytes.size() != 8)
        throw SkyviewError(QString::fromLatin1(kFunction), tr("XISF-Header nicht lesbar"));
    qint64 headerBlockSize = 0;
    for (int i = 0; i < 8; ++i)
        headerBlockSize |= static_cast<qint64>(static_cast<uchar>(sizeBytes[i])) << (8 * i);
    QByteArray xmlData = dev.read(static_cast<int>(qMin<qint64>(headerBlockSize, 64 * 1024 * 1024)));
    const int xmlEnd = xmlData.indexOf("</xisf>");
    if (xmlEnd >= 0)
        xmlData = xmlData.left(xmlEnd + 7);

    QXmlStreamReader xml(xmlData);
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.tokenType() != QXmlStreamReader::StartElement)
            continue;
        if (xml.name() == QLatin1String("Image")) {
            const QXmlStreamAttributes attrs = xml.attributes();
            const QString geometry = attrs.value(QStringLiteral("geometry")).toString();
            const QList<QString> parts = geometry.split(QLatin1Char(':'));
            if (parts.size() == 3) {
                h.width = parts[0].toInt();
                h.height = parts[1].toInt();
                h.channels = parts[2].toInt();
            }
            h.sampleFormat = attrs.value(QStringLiteral("sampleFormat")).toString();
            const QString location = attrs.value(QStringLiteral("location")).toString();
            // location="attachment:<offset>:<size>"
            const QList<QString> loc = location.split(QLatin1Char(':'));
            if (loc.size() == 3 && loc[0] == QLatin1String("attachment")) {
                h.dataOffset = loc[1].toLongLong();
                h.dataSize = loc[2].toLongLong();
            }
        } else if (xml.name() == QLatin1String("FITSKeyword")) {
            const QXmlStreamAttributes attrs = xml.attributes();
            h.keywords.insert(attrs.value(QStringLiteral("name")).toString(),
                              attrs.value(QStringLiteral("value")).toString());
        }
    }
    if (xml.hasError() && h.width == 0)
        throw SkyviewError(QString::fromLatin1(kFunction), tr("XISF-Header nicht parsebar"));
    if (h.width <= 0 || h.height <= 0 || h.dataOffset <= 0)
        throw SkyviewError(QString::fromLatin1(kFunction), tr("XISF-Header unvollständig"));
    return h;
}
} // namespace

std::unique_ptr<ImageDocument> XisfLoader::load(const QString &path, bool hqMode)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("Datei nicht lesbar: %1").arg(path));
    if (file.read(8) != QByteArrayLiteral("XISF0100"))
        throw SkyviewError(QString::fromLatin1(kFunction), tr("Keine XISF-Magic"));

    const XisfHeader header = parseHeader(file);
    // Phase 10 AG5: Quell-Bittiefe/-Typ für die Toolbar-Kurzinfo hinterlegen.
    QMap<QString, QString> metadata = header.keywords;
    {
        const QString sf = header.sampleFormat;
        int srcBits = 16;
        bool srcFloat = false;
        if (sf == QLatin1String("UInt8"))
            srcBits = 8;
        else if (sf == QLatin1String("UInt16") || sf == QLatin1String("Int16"))
            srcBits = 16;
        else if (sf == QLatin1String("UInt32") || sf == QLatin1String("Int32"))
            srcBits = 32;
        else if (sf == QLatin1String("Float32")) { srcBits = 32; srcFloat = true; }
        else if (sf == QLatin1String("Float64")) { srcBits = 64; srcFloat = true; }
        metadata.insert(QStringLiteral("sourceBitDepth"), QString::number(srcBits));
        metadata.insert(QStringLiteral("sourceDataType"),
                        srcFloat ? QStringLiteral("float") : QStringLiteral("int"));
    }
    if (!file.seek(header.dataOffset))
        throw SkyviewError(QString::fromLatin1(kFunction), tr("XISF-Daten nicht erreichbar"));
    const QByteArray data = file.read(header.dataSize);
    if (data.isEmpty())
        throw SkyviewError(QString::fromLatin1(kFunction), tr("XISF-Daten nicht lesbar"));

    const int w = header.width;
    const int h = header.height;
    const int channels = (header.channels == 3) ? 3 : 1;
    const qint64 planeSize = static_cast<qint64>(w) * h;

    // Phase 10 HQ Mode: >16-Bit-Quellen (Float32/Float64/UInt32) bei HQ an
    // verlustfrei als Float halten (Format_RGBX32FPx4, normiert auf [0,1];
    // Mono wird auf 3 Kanäle repliziert — Qt kennt kein Grayscale-Float-Format).
    const bool hqFloat = hqMode && (header.sampleFormat == QLatin1String("Float32")
                                     || header.sampleFormat == QLatin1String("Float64")
                                     || header.sampleFormat == QLatin1String("UInt32"));

    // 16-Bit-Pipeline: volle Quell-Range linear auf [0, 65535] (kein 8-Bit-Crush).
    QImage image;
    if (hqFloat)
        image = QImage(w, h, QImage::Format_RGBX32FPx4);
    else
        image = QImage(w, h, channels == 3 ? QImage::Format_RGBX64 : QImage::Format_Grayscale16);

    if (hqFloat) {
        auto toFloat01 = [&](qint64 idx) -> float {
            double v = 0.0;
            if (header.sampleFormat == QLatin1String("Float32"))
                v = reinterpret_cast<const float *>(data.constData())[idx];
            else if (header.sampleFormat == QLatin1String("Float64"))
                v = reinterpret_cast<const double *>(data.constData())[idx];
            else // UInt32: linear auf Maximalwert skalieren
                v = reinterpret_cast<const quint32 *>(data.constData())[idx] / 4294967295.0;
            if (std::isnan(v))
                return 0.0f;
            if (header.sampleFormat != QLatin1String("UInt32")) { // Float-Quellen: [0,1] clampen wie bisher
                if (v < 0.0)
                    v = 0.0;
                else if (v > 1.0)
                    v = 1.0;
            }
            return static_cast<float>(v);
        };
        for (int y = 0; y < h; ++y) {
            float *dst = reinterpret_cast<float *>(image.scanLine(y));
            for (int x = 0; x < w; ++x) {
                const qint64 base = static_cast<qint64>(y) * w + x;
                if (channels == 3) {
                    dst[4 * x + 0] = toFloat01(base);
                    dst[4 * x + 1] = toFloat01(base + planeSize);
                    dst[4 * x + 2] = toFloat01(base + 2 * planeSize);
                    dst[4 * x + 3] = 1.0f; // X Kanal
                } else {
                    const float v = toFloat01(base); // Mono repliziert
                    dst[4 * x + 0] = v;
                    dst[4 * x + 1] = v;
                    dst[4 * x + 2] = v;
                    dst[4 * x + 3] = 1.0f;
                }
            }
        }
        return std::make_unique<ImageDocument>(image, metadata, path);
    }

    if (header.sampleFormat == QLatin1String("Float32")
        || header.sampleFormat == QLatin1String("Float64")) {
        for (int y = 0; y < h; ++y) {
            quint16 *dst = reinterpret_cast<quint16 *>(image.scanLine(y));
            for (int x = 0; x < w; ++x) {
                const qint64 base = static_cast<qint64>(y) * w + x;
                auto toWord = [&](qint64 idx) {
                    const double v = header.sampleFormat == QLatin1String("Float32")
                                         ? double(reinterpret_cast<const float *>(data.constData())[idx])
                                         : reinterpret_cast<const double *>(data.constData())[idx];
                    if (std::isnan(v))
                        return quint16(0);
                    return static_cast<quint16>(v < 0.0 ? 0 : (v > 1.0 ? 65535.0 : v * 65535.0));
                };
                if (channels == 3) {
                    dst[4 * x + 0] = toWord(base);
                    dst[4 * x + 1] = toWord(base + planeSize);
                    dst[4 * x + 2] = toWord(base + 2 * planeSize);
                    dst[4 * x + 3] = 65535; // X Kanal
                } else {
                    dst[x] = toWord(base);
                }
            }
        }
    } else if (header.sampleFormat == QLatin1String("UInt32")) {
        const quint32 *px = reinterpret_cast<const quint32 *>(data.constData());
        for (int y = 0; y < h; ++y) {
            quint16 *dst = reinterpret_cast<quint16 *>(image.scanLine(y));
            for (int x = 0; x < w; ++x) {
                const qint64 base = static_cast<qint64>(y) * w + x;
                auto toWord = [&](qint64 idx) {
                    return static_cast<quint16>(px[idx] / 4294967295.0 * 65535.0);
                };
                if (channels == 3) {
                    dst[4 * x + 0] = toWord(base);
                    dst[4 * x + 1] = toWord(base + planeSize);
                    dst[4 * x + 2] = toWord(base + 2 * planeSize);
                    dst[4 * x + 3] = 65535; // X Kanal
                } else {
                    dst[x] = toWord(base);
                }
            }
        }
    } else if (header.sampleFormat == QLatin1String("UInt16")) {
        const quint16 *px = reinterpret_cast<const quint16 *>(data.constData());
        for (int y = 0; y < h; ++y) {
            quint16 *dst = reinterpret_cast<quint16 *>(image.scanLine(y));
            for (int x = 0; x < w; ++x) {
                const qint64 base = static_cast<qint64>(y) * w + x;
                if (channels == 3) {
                    dst[4 * x + 0] = px[base];
                    dst[4 * x + 1] = px[base + planeSize];
                    dst[4 * x + 2] = px[base + 2 * planeSize];
                    dst[4 * x + 3] = 65535; // X Kanal
                } else {
                    dst[x] = px[base];
                }
            }
        }
    } else { // UInt8: verlustfreie Hochskalierung ×257
        const uchar *px = reinterpret_cast<const uchar *>(data.constData());
        for (int y = 0; y < h; ++y) {
            quint16 *dst = reinterpret_cast<quint16 *>(image.scanLine(y));
            for (int x = 0; x < w; ++x) {
                const qint64 base = static_cast<qint64>(y) * w + x;
                auto toWord = [&](qint64 idx) { return static_cast<quint16>(px[idx] * 257); };
                if (channels == 3) {
                    dst[4 * x + 0] = toWord(base);
                    dst[4 * x + 1] = toWord(base + planeSize);
                    dst[4 * x + 2] = toWord(base + 2 * planeSize);
                    dst[4 * x + 3] = 65535; // X Kanal
                } else {
                    dst[x] = toWord(base);
                }
            }
        }
    }

    return std::make_unique<ImageDocument>(image, metadata, path);
}
