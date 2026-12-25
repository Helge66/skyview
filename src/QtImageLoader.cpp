#include "QtImageLoader.h"

#include <QCoreApplication>
#include <QImageReader>

#include "SkyviewError.h"

namespace {
constexpr const char *kFunction = "QtImageLoader::load";
QString tr(const char *s) { return QCoreApplication::translate("QtImageLoader", s); }
} // namespace

std::unique_ptr<ImageDocument> QtImageLoader::load(const QString &path, bool hqMode)
{
    Q_UNUSED(hqMode); // nur FITS/XISF/TIFF haben >16-Bit-Quellen (Phase 10)

    QImageReader reader(path);
    if (!reader.canRead())
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("Datei nicht lesbar: %1").arg(reader.errorString()));
    QImage image = reader.read();
    if (image.isNull())
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("Bilddaten nicht decodierbar: %1").arg(reader.errorString()));

    // Metadaten: verfügbare Text-Schlüssel (EXIF/XMP-Kommentare je nach Format).
    QMap<QString, QString> metadata;
    for (const QString &key : reader.textKeys())
        metadata.insert(key, reader.text(key));
    metadata.insert(QStringLiteral("size"), QStringLiteral("%1x%2").arg(image.width()).arg(image.height()));
    // Phase 10 AG5: Quell-Bittiefe für die Toolbar-Kurzinfo (Quellbild vor Pipeline).
    metadata.insert(QStringLiteral("sourceBitDepth"), QString::number(bitsPerChannelOf(image)));
    metadata.insert(QStringLiteral("sourceDataType"), QStringLiteral("int"));

    return std::make_unique<ImageDocument>(image, metadata, path);
}
