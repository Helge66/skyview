#include "XisfWriter.h"

#include <QCoreApplication>
#include <QFile>
#include <QXmlStreamWriter>

#include "ImageDocument.h"
#include "SkyviewError.h"

namespace {
constexpr const char *kFunction = "XisfWriter::save";
QString tr(const char *s) { return QCoreApplication::translate("XisfWriter", s); }
constexpr qint64 kHeaderSize = 1024 * 1024; // XML-Header wird auf 1 MiB gepolstert
// Daten beginnen nach Magic (8) + Größenfeld (8) + Header-Block:
constexpr qint64 kDataOffset = 16 + kHeaderSize;
} // namespace

void XisfWriter::save(const ImageDocument &document, const QString &path)
{
    const QImage image = document.image().convertToFormat(QImage::Format_RGB888);
    const int w = image.width();
    const int h = image.height();
    const qint64 dataSize = static_cast<qint64>(w) * h * 3;

    QString xml;
    {
        QXmlStreamWriter xw(&xml);
        xw.writeStartDocument();
        xw.writeComment(QStringLiteral("skyview XISF writer"));
        xw.writeStartElement(QStringLiteral("xisf"));
        xw.writeAttribute(QStringLiteral("version"), QStringLiteral("1.0"));
        xw.writeAttribute(QStringLiteral("xmlns"), QStringLiteral("http://www.pixinsight.com/xisf"));
        xw.writeStartElement(QStringLiteral("Image"));
        xw.writeAttribute(QStringLiteral("geometry"), QStringLiteral("%1:%2:3").arg(w).arg(h));
        xw.writeAttribute(QStringLiteral("sampleFormat"), QStringLiteral("UInt8"));
        xw.writeAttribute(QStringLiteral("bounds"), QStringLiteral("0:255"));
        xw.writeAttribute(QStringLiteral("colorSpace"), QStringLiteral("RGB"));
        xw.writeAttribute(QStringLiteral("location"),
                          QStringLiteral("attachment:%1:%2").arg(kDataOffset).arg(dataSize));
        for (auto it = document.metadata().constBegin(); it != document.metadata().constEnd(); ++it) {
            xw.writeStartElement(QStringLiteral("FITSKeyword"));
            xw.writeAttribute(QStringLiteral("name"), it.key());
            xw.writeAttribute(QStringLiteral("value"), it.value());
            xw.writeEndElement();
        }
        xw.writeEndElement(); // Image
        xw.writeEndElement(); // xisf
        xw.writeEndDocument();
    }

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("Datei nicht zum Schreiben öffnen: %1").arg(path));
    file.write("XISF0100", 8);
    // 8 Byte uint64 LE: Größe des XML-Headerblocks (wie im XISF-Standard).
    const qint64 blockSize = kHeaderSize;
    QByteArray sizeField(8, '\0');
    for (int i = 0; i < 8; ++i)
        sizeField[i] = static_cast<char>((blockSize >> (8 * i)) & 0xFF);
    file.write(sizeField);
    const QByteArray xmlBytes = xml.toUtf8();
    file.write(xmlBytes);
    if (xmlBytes.size() < kHeaderSize)
        file.write(QByteArray(static_cast<int>(kHeaderSize - xmlBytes.size()), '\0'));

    // Ebenen getrennt (R, G, B), wie im XISF-Standard.
    QByteArray data(static_cast<int>(dataSize), '\0');
    const qint64 planeSize = static_cast<qint64>(w) * h;
    for (int y = 0; y < h; ++y) {
        const uchar *src = image.scanLine(y);
        for (int x = 0; x < w; ++x) {
            const qint64 base = static_cast<qint64>(y) * w + x;
            data[base] = src[3 * x + 0];
            data[base + planeSize] = src[3 * x + 1];
            data[base + 2 * planeSize] = src[3 * x + 2];
        }
    }
    if (file.write(data) != dataSize) {
        throw SkyviewError(QString::fromLatin1(kFunction), tr("XISF-Daten nicht schreibbar"));
    }
    file.close();
}
