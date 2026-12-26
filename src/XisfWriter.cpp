#include "XisfWriter.h"

#include <cstring>

#include <QCoreApplication>
#include <QFile>
#include <QXmlStreamWriter>

#include "ImageDocument.h"
#include "ImageIO.h"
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
    save(document, path, PixelFormat::Source);
}

void XisfWriter::save(const ImageDocument &document, const QString &path, PixelFormat pf)
{
    // Phase 10 AG11: Ziel-Pixelformat; Source = Einlese-Pixelformat (Metadaten).
    if (pf == PixelFormat::Source)
        pf = ImageIO::sourcePixelFormat(document);
    QString sampleFormat;
    QString bounds;
    int bytesPerSample = 2;
    switch (pf) {
    case PixelFormat::Int8: sampleFormat = QStringLiteral("UInt8"); bounds = QStringLiteral("0:255"); bytesPerSample = 1; break;
    case PixelFormat::Int32: sampleFormat = QStringLiteral("UInt32"); bounds = QStringLiteral("0:4294967295"); bytesPerSample = 4; break;
    case PixelFormat::Float32: sampleFormat = QStringLiteral("Float32"); bounds = QStringLiteral("0:1"); bytesPerSample = 4; break;
    case PixelFormat::Float64: sampleFormat = QStringLiteral("Float64"); bounds = QStringLiteral("0:1"); bytesPerSample = 8; break;
    case PixelFormat::Int16:
    case PixelFormat::Source: sampleFormat = QStringLiteral("UInt16"); bounds = QStringLiteral("0:65535"); bytesPerSample = 2; break;
    }
    // 16-Bit-Pipeline: verlustfrei als UInt16 schreiben (kein 8-Bit-Crush).
    // FPx4 bleibt unverändert (Float verlustfrei bei Float32/Float64).
    QImage image = document.image();
    const bool isFloat = image.format() == QImage::Format_RGBX32FPx4
                         || image.format() == QImage::Format_RGBA32FPx4;
    if (!isFloat && !imageIsGray(image))
        image = image.convertToFormat(QImage::Format_RGBX64);
    const int w = image.width();
    const int h = image.height();
    const qint64 dataSize = static_cast<qint64>(w) * h * 3 * bytesPerSample;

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
        xw.writeAttribute(QStringLiteral("sampleFormat"), sampleFormat);
        xw.writeAttribute(QStringLiteral("bounds"), bounds);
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

    // Ebenen getrennt (R, G, B), little-endian, bytesPerSample je Pixelformat (XISF-Standard).
    QByteArray data(static_cast<int>(dataSize), '\0');
    const qint64 planeSize = static_cast<qint64>(w) * h;
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const qint64 base = static_cast<qint64>(y) * w + x;
            for (int c = 0; c < 3; ++c) {
                const double v = channel01(image, x, y, c);
                const qint64 idx = base + c * planeSize;
                qint64 off = bytesPerSample * idx;
                switch (pf) {
                case PixelFormat::Int8: {
                    const quint8 b = static_cast<quint8>(qRound(v * 255.0));
                    data[off] = static_cast<char>(b);
                    break;
                }
                case PixelFormat::Int32: {
                    const quint32 u = static_cast<quint32>(qRound(v * 4294967295.0));
                    for (int k = 0; k < 4; ++k)
                        data[off + k] = static_cast<char>((u >> (8 * k)) & 0xFF);
                    break;
                }
                case PixelFormat::Float32: {
                    const float f = static_cast<float>(v);
                    quint32 u;
                    memcpy(&u, &f, 4);
                    for (int k = 0; k < 4; ++k)
                        data[off + k] = static_cast<char>((u >> (8 * k)) & 0xFF);
                    break;
                }
                case PixelFormat::Float64: {
                    const double d = v;
                    quint64 u;
                    memcpy(&u, &d, 8);
                    for (int k = 0; k < 8; ++k)
                        data[off + k] = static_cast<char>((u >> (8 * k)) & 0xFF);
                    break;
                }
                default: { // UInt16
                    const quint16 u = static_cast<quint16>(qRound(v * 65535.0));
                    data[2 * idx] = static_cast<char>(u & 0xFF);
                    data[2 * idx + 1] = static_cast<char>((u >> 8) & 0xFF);
                    break;
                }
                }
            }
        }
    }
    if (file.write(data) != dataSize) {
        throw SkyviewError(QString::fromLatin1(kFunction), tr("XISF-Daten nicht schreibbar"));
    }
    file.close();
}
