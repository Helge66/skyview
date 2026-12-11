#include "ArwLoader.h"

#include <QCoreApplication>

#include <libraw/libraw.h>

#include "SkyviewError.h"

namespace {
constexpr const char *kFunction = "ArwLoader::load";
QString tr(const char *s) { return QCoreApplication::translate("ArwLoader", s); }
} // namespace

std::unique_ptr<ImageDocument> ArwLoader::load(const QString &path)
{
    LibRaw raw;
    if (raw.open_file(path.toUtf8().constData()) != LIBRAW_SUCCESS)
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("ARW-Datei nicht öffnen: %1").arg(path));
    if (raw.unpack() != LIBRAW_SUCCESS) {
        throw SkyviewError(QString::fromLatin1(kFunction), tr("ARW-Rohdaten nicht entpacken"));
    }
    raw.imgdata.params.use_camera_wb = 1;
    raw.imgdata.params.output_bps = 8;
    if (raw.dcraw_process() != LIBRAW_SUCCESS)
        throw SkyviewError(QString::fromLatin1(kFunction), tr("ARW-Entwicklung (dcraw) fehlgeschlagen"));

    int err = 0;
    libraw_processed_image_t *processed = raw.dcraw_make_mem_image(&err);
    if (!processed)
        throw SkyviewError(QString::fromLatin1(kFunction), tr("ARW-Bild nicht erzeugbar"));

    QImage image(processed->data, processed->width, processed->height,
                 processed->colors == 3 ? QImage::Format_RGB888 : QImage::Format_Grayscale8);
    image = image.copy(); // eigenen Speicher (unabhängig vom LibRaw-Puffer)
    LibRaw::dcraw_clear_mem(processed);

    QMap<QString, QString> metadata;
    metadata.insert(QStringLiteral("size"),
                    QStringLiteral("%1x%2").arg(raw.imgdata.sizes.width).arg(raw.imgdata.sizes.height));
    metadata.insert(QStringLiteral("camera"),
                    QString::fromUtf8(raw.imgdata.idata.make) + QLatin1Char(' ')
                        + QString::fromUtf8(raw.imgdata.idata.model));
    metadata.insert(QStringLiteral("iso"), QString::number(raw.imgdata.other.iso_speed));

    return std::make_unique<ImageDocument>(image, metadata, path);
}
