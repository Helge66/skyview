#include "ArwLoader.h"

#include <QCoreApplication>

#include <libraw/libraw.h>

#include "SkyviewError.h"

namespace {
constexpr const char *kFunction = "ArwLoader::load";
QString tr(const char *s) { return QCoreApplication::translate("ArwLoader", s); }
} // namespace

std::unique_ptr<ImageDocument> ArwLoader::load(const QString &path, bool hqMode)
{
    Q_UNUSED(hqMode); // nur FITS/XISF/TIFF haben >16-Bit-Quellen (Phase 10)

    LibRaw raw;
    if (raw.open_file(path.toUtf8().constData()) != LIBRAW_SUCCESS)
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("ARW-Datei nicht öffnen: %1").arg(path));
    if (raw.unpack() != LIBRAW_SUCCESS) {
        throw SkyviewError(QString::fromLatin1(kFunction), tr("ARW-Rohdaten nicht entpacken"));
    }
    raw.imgdata.params.use_camera_wb = 1;
    raw.imgdata.params.output_bps = 16; // 16-Bit-Pipeline: volle Sensor-Range, kein 8-Bit-Crush
    if (raw.dcraw_process() != LIBRAW_SUCCESS)
        throw SkyviewError(QString::fromLatin1(kFunction), tr("ARW-Entwicklung (dcraw) fehlgeschlagen"));

    int err = 0;
    libraw_processed_image_t *processed = raw.dcraw_make_mem_image(&err);
    if (!processed)
        throw SkyviewError(QString::fromLatin1(kFunction), tr("ARW-Bild nicht erzeugbar"));

    // 16-Bit-Pipeline: LibRaw liefert 16 Bit pro Kanal (2 Byte, Host-Byte-Order).
    const bool color = processed->colors == 3;
    const int w = processed->width;
    const int h = processed->height;
    QImage image(w, h, color ? QImage::Format_RGBX64 : QImage::Format_Grayscale16);
    const quint16 *src = reinterpret_cast<const quint16 *>(processed->data);
    for (int y = 0; y < h; ++y) {
        quint16 *dst = reinterpret_cast<quint16 *>(image.scanLine(y));
        const quint16 *srcLine = src + static_cast<qint64>(y) * w * processed->colors;
        for (int x = 0; x < w; ++x) {
            if (color) {
                dst[4 * x + 0] = srcLine[3 * x + 0];
                dst[4 * x + 1] = srcLine[3 * x + 1];
                dst[4 * x + 2] = srcLine[3 * x + 2];
                dst[4 * x + 3] = 65535; // X Kanal
            } else {
                dst[x] = srcLine[x];
            }
        }
    }
    LibRaw::dcraw_clear_mem(processed);

    QMap<QString, QString> metadata;
    metadata.insert(QStringLiteral("size"),
                    QStringLiteral("%1x%2").arg(raw.imgdata.sizes.width).arg(raw.imgdata.sizes.height));
    metadata.insert(QStringLiteral("camera"),
                    QString::fromUtf8(raw.imgdata.idata.make) + QLatin1Char(' ')
                        + QString::fromUtf8(raw.imgdata.idata.model));
    metadata.insert(QStringLiteral("iso"), QString::number(raw.imgdata.other.iso_speed));
    // Phase 15 AG1: libraw filters (Bayer-Filter-Maske) für Debayer-Erkennung.
    // 0 = keine Bayer-Filter (bereits RGB), sonst 2×2-Muster kodiert.
    metadata.insert(QStringLiteral("librawFilters"),
                    QString::number(raw.imgdata.idata.filters, 16));
    // 2026-12-29: libraw colors — 1 = ein Kanäles CFA-Roh (raw_image), 3 = bereits
    // vollfarbig (color3_image). Nur colors==1 + filters!=0 ist echtes Bayer-Roh;
    // sonst (z. B. streched-rgb-16i.ARW mit RGB-Inhalt im ARW-Container) nicht debayern.
    metadata.insert(QStringLiteral("librawColors"),
                    QString::number(raw.imgdata.idata.colors));
    // Phase 10 AG5: Quell-Bittiefe für die Toolbar-Kurzinfo (ARW-Container: 16 Bit).
    metadata.insert(QStringLiteral("sourceBitDepth"), QString::number(bitsPerChannelOf(image)));
    metadata.insert(QStringLiteral("sourceDataType"), QStringLiteral("int"));

    return std::make_unique<ImageDocument>(image, metadata, path);
}
