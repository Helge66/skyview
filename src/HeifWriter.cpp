#include "HeifWriter.h"

#include <cstring>

#include <QCoreApplication>

#include <libheif/heif.h>

#include "ImageDocument.h"
#include "SkyviewError.h"

namespace {
constexpr const char *kFunction = "HeifWriter::save";
QString tr(const char *s) { return QCoreApplication::translate("HeifWriter", s); }
} // namespace

void HeifWriter::save(const ImageDocument &document, const QString &path)
{
    const QImage source = document.image().convertToFormat(QImage::Format_RGB888);
    const int width = source.width();
    const int height = source.height();

    heif_image *img = nullptr;
    heif_error err = heif_image_create(width, height, heif_colorspace_RGB,
                                        heif_chroma_interleaved_RGB, &img);
    if (err.code != heif_error_Ok)
        throw SkyviewError(QString::fromLatin1(kFunction), tr("HEIF-Bild nicht anlegbar"));
    err = heif_image_add_plane(img, heif_channel_interleaved, width, height, 8);
    if (err.code != heif_error_Ok) {
        heif_image_release(img);
        throw SkyviewError(QString::fromLatin1(kFunction), tr("HEIF-Ebene nicht anlegbar"));
    }
    int stride = 0;
    uint8_t *plane = heif_image_get_plane(img, heif_channel_interleaved, &stride);
    for (int y = 0; y < height; ++y)
        memcpy(plane + static_cast<size_t>(y) * stride, source.scanLine(y), static_cast<size_t>(width) * 3);

    heif_context *ctx = heif_context_alloc();
    heif_encoder *encoder = nullptr;
    err = heif_context_get_encoder_for_format(ctx, heif_compression_HEVC, &encoder);
    if (err.code != heif_error_Ok) {
        heif_image_release(img);
        heif_context_free(ctx);
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("Kein HEVC-Encoder verfügbar: %1").arg(QString::fromUtf8(err.message)));
    }
    // Verlustfreiheit (mission.md Kernprinzip 5): verlustfreies HEVC-Encoding,
    // hilfsweise maximale Qualität 100.
    heif_encoder_set_lossless(encoder, 1);
    heif_encoder_set_lossy_quality(encoder, 100);
    heif_image_handle *handle = nullptr;
    err = heif_context_encode_image(ctx, img, encoder, nullptr, &handle);
    if (err.code != heif_error_Ok) {
        heif_encoder_release(encoder);
        heif_image_release(img);
        heif_context_free(ctx);
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("HEIF-Encoding fehlgeschlagen: %1").arg(QString::fromUtf8(err.message)));
    }
    err = heif_context_write_to_file(ctx, path.toUtf8().constData());
    heif_image_handle_release(handle);
    heif_encoder_release(encoder);
    heif_image_release(img);
    heif_context_free(ctx);
    if (err.code != heif_error_Ok)
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("HEIF-Datei nicht schreibbar: %1").arg(QString::fromUtf8(err.message)));
}
