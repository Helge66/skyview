#include "XisfLoader.h"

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

std::unique_ptr<ImageDocument> XisfLoader::load(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("Datei nicht lesbar: %1").arg(path));
    if (file.read(8) != QByteArrayLiteral("XISF0100"))
        throw SkyviewError(QString::fromLatin1(kFunction), tr("Keine XISF-Magic"));

    const XisfHeader header = parseHeader(file);
    if (!file.seek(header.dataOffset))
        throw SkyviewError(QString::fromLatin1(kFunction), tr("XISF-Daten nicht erreichbar"));
    const QByteArray data = file.read(header.dataSize);
    if (data.isEmpty())
        throw SkyviewError(QString::fromLatin1(kFunction), tr("XISF-Daten nicht lesbar"));

    const int w = header.width;
    const int h = header.height;
    const int channels = (header.channels == 3) ? 3 : 1;
    const qint64 planeSize = static_cast<qint64>(w) * h;

    QImage image(w, h, channels == 3 ? QImage::Format_RGB888 : QImage::Format_Grayscale8);
    if (header.sampleFormat == QLatin1String("Float32")) {
        const float *px = reinterpret_cast<const float *>(data.constData());
        for (int y = 0; y < h; ++y) {
            uchar *dst = image.scanLine(y);
            for (int x = 0; x < w; ++x) {
                const qint64 base = static_cast<qint64>(y) * w + x;
                auto toByte = [&](qint64 idx) {
                    const float v = px[idx];
                    return static_cast<uchar>(v < 0.0f ? 0 : (v > 1.0f ? 255.0f : v * 255.0f));
                };
                if (channels == 3) {
                    dst[3 * x + 0] = toByte(base);
                    dst[3 * x + 1] = toByte(base + planeSize);
                    dst[3 * x + 2] = toByte(base + 2 * planeSize);
                } else {
                    dst[x] = toByte(base);
                }
            }
        }
    } else if (header.sampleFormat == QLatin1String("UInt16")) {
        const quint16 *px = reinterpret_cast<const quint16 *>(data.constData());
        for (int y = 0; y < h; ++y) {
            uchar *dst = image.scanLine(y);
            for (int x = 0; x < w; ++x) {
                const qint64 base = static_cast<qint64>(y) * w + x;
                auto toByte = [&](qint64 idx) { return static_cast<uchar>(px[idx] >> 8); };
                if (channels == 3) {
                    dst[3 * x + 0] = toByte(base);
                    dst[3 * x + 1] = toByte(base + planeSize);
                    dst[3 * x + 2] = toByte(base + 2 * planeSize);
                } else {
                    dst[x] = toByte(base);
                }
            }
        }
    } else { // UInt8
        const uchar *px = reinterpret_cast<const uchar *>(data.constData());
        for (int y = 0; y < h; ++y) {
            uchar *dst = image.scanLine(y);
            for (int x = 0; x < w; ++x) {
                const qint64 base = static_cast<qint64>(y) * w + x;
                if (channels == 3) {
                    dst[3 * x + 0] = px[base];
                    dst[3 * x + 1] = px[base + planeSize];
                    dst[3 * x + 2] = px[base + 2 * planeSize];
                } else {
                    dst[x] = px[base];
                }
            }
        }
    }

    return std::make_unique<ImageDocument>(image, header.keywords, path);
}
