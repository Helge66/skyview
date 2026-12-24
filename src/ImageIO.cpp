#include "ImageIO.h"

#include <QFile>
#include <QFileInfo>

#include "SkyviewError.h"
#include "FitsLoader.h"
#include "FitsWriter.h"
#include "QtImageLoader.h"
#include "QtImageWriter.h"
#include "TiffLoader.h"
#include "TiffWriter.h"
#include "HeifLoader.h"
#include "HeifWriter.h"
#include "ArwLoader.h"
#include "ArwWriter.h"
#include "XisfLoader.h"
#include "XisfWriter.h"

namespace {

constexpr const char *kFunction = "ImageIO";

QString extensionOf(const QString &path)
{
    return QFileInfo(path).suffix().toLower();
}

} // namespace

QString ImageIO::detectFormat(const QString &path)
{
    QFile file(path);
    if (file.open(QIODevice::ReadOnly)) {
        const QByteArray head = file.read(16);
        file.close();
        if (head.startsWith("SIMPLE  ="))
            return QStringLiteral("fit");
        if (head.startsWith("XISF"))
            return QStringLiteral("xisf");
        if (head.startsWith("\x89PNG"))
            return QStringLiteral("png");
        if (head.startsWith("\xFF\xD8"))
            return QStringLiteral("jpg");
        if (head.startsWith("BM"))
            return QStringLiteral("bmp");
        if (head.mid(4, 4) == "ftyp")
            return QStringLiteral("heif"); // ISO-BMFF: ftyp-Box (heic/heif/hevc/…)
        if (head.startsWith("II*\0") || head.startsWith("MM\0*"))
            return extensionOf(path) == QLatin1String("arw") ? QStringLiteral("arw")
                                                           : QStringLiteral("tiff");
    }
    // Fallback: nur Endung (mission.md Kernprinzip 4 — Einlesen unabhängig von Endung
    // wo der Inhalt es hergibt; hier umgekehrt: Inhalt nicht erkannt → Endung).
    const QString ext = extensionOf(path);
    static const QMap<QString, QString> extToFormat = {
        {QStringLiteral("fit"), QStringLiteral("fit")},
        {QStringLiteral("fits"), QStringLiteral("fit")},
        {QStringLiteral("xisf"), QStringLiteral("xisf")},
        {QStringLiteral("heif"), QStringLiteral("heif")},
        {QStringLiteral("heic"), QStringLiteral("heif")},
        {QStringLiteral("tif"), QStringLiteral("tiff")},
        {QStringLiteral("tiff"), QStringLiteral("tiff")},
        {QStringLiteral("jpg"), QStringLiteral("jpg")},
        {QStringLiteral("jpeg"), QStringLiteral("jpg")},
        {QStringLiteral("png"), QStringLiteral("png")},
        {QStringLiteral("bmp"), QStringLiteral("bmp")},
        {QStringLiteral("arw"), QStringLiteral("arw")},
    };
    return extToFormat.value(ext);
}

QStringList ImageIO::supportedExtensions()
{
    return {QStringLiteral("fit"), QStringLiteral("fits"), QStringLiteral("xisf"),
            QStringLiteral("heif"), QStringLiteral("heic"), QStringLiteral("tif"),
            QStringLiteral("tiff"), QStringLiteral("jpg"), QStringLiteral("jpeg"),
            QStringLiteral("png"), QStringLiteral("bmp"), QStringLiteral("arw")};
}

QString ImageIO::supportedPatterns()
{
    QString patterns;
    for (const QString &ext : supportedExtensions())
        patterns += QStringLiteral("*.") + ext + QLatin1Char(' ');
    return patterns.trimmed();
}

QString ImageIO::loadFilter()
{
    return QStringLiteral("Bilddateien (%1);;Alle Dateien (*)").arg(supportedPatterns());
}

std::unique_ptr<ImageDocument> ImageIO::load(const QString &path, bool hqMode)
{
    const QString format = detectFormat(path);
    std::unique_ptr<IImageLoader> loader;
    if (format == QLatin1String("fit"))
        loader = std::make_unique<FitsLoader>();
    else if (format == QLatin1String("xisf"))
        loader = std::make_unique<XisfLoader>();
    else if (format == QLatin1String("heif"))
        loader = std::make_unique<HeifLoader>();
    else if (format == QLatin1String("tiff"))
        loader = std::make_unique<TiffLoader>();
    else if (format == QLatin1String("arw"))
        loader = std::make_unique<ArwLoader>();
    else if (format == QLatin1String("jpg") || format == QLatin1String("png")
             || format == QLatin1String("bmp"))
        loader = std::make_unique<QtImageLoader>();
    else
        throw SkyviewError(QString::fromLatin1(kFunction),
                           QStringLiteral("Nicht unterstütztes oder unerkanntes Bildformat: %1")
                               .arg(path));
    auto document = loader->load(path, hqMode);
    document->setFormat(format); // Formatkennung am Dokument hinterlegen
    // 16-Bit-Pipeline: Dokument hält 16 Bit pro Kanal (RGBX64/Grayscale16);
    // 8-Bit-Quellen werden verlustfrei hochskaliert (x*257).
    // Phase 10 HQ Mode: FPx4 (Float, >16-Bit-Quelle mit HQ an) bleibt verlustfrei erhalten.
    QImage img = document->image();
    const bool floatHq = img.format() == QImage::Format_RGBX32FPx4
                         || img.format() == QImage::Format_RGBA32FPx4;
    if (!floatHq && img.format() != QImage::Format_RGBX64 && img.format() != QImage::Format_Grayscale16) {
        const bool gray = img.format() == QImage::Format_Grayscale8
                          || img.format() == QImage::Format_Grayscale16;
        img = img.convertToFormat(gray ? QImage::Format_Grayscale16 : QImage::Format_RGBX64);
        document->setImage(img);
    }
    return document;
}

void ImageIO::save(const ImageDocument &document, const QString &path)
{
    const QString format = detectFormat(path);
    if (format.isEmpty())
        throw SkyviewError(QString::fromLatin1(kFunction),
                           QStringLiteral("Speichern ohne erkanntes Format nicht möglich: %1")
                               .arg(path));
    std::unique_ptr<IImageWriter> writer;
    if (format == QLatin1String("fit"))
        writer = std::make_unique<FitsWriter>();
    else if (format == QLatin1String("xisf"))
        writer = std::make_unique<XisfWriter>();
    else if (format == QLatin1String("heif"))
        writer = std::make_unique<HeifWriter>();
    else if (format == QLatin1String("tiff"))
        writer = std::make_unique<TiffWriter>();
    else if (format == QLatin1String("arw"))
        writer = std::make_unique<ArwWriter>();
    else if (format == QLatin1String("jpg") || format == QLatin1String("png")
             || format == QLatin1String("bmp"))
        writer = std::make_unique<QtImageWriter>();
    else
        throw SkyviewError(QString::fromLatin1(kFunction),
                           QStringLiteral("Speichern in Format '%1' nicht unterstützt").arg(format));
    writer->save(document, path);
}
