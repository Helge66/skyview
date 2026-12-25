#include "HeifLoader.h"

#include <cstring>
#include <vector>

#include <QCoreApplication>

#include <libheif/heif.h>

#include "SkyviewError.h"

namespace {
constexpr const char *kFunction = "HeifLoader::load";
QString tr(const char *s) { return QCoreApplication::translate("HeifLoader", s); }
} // namespace

std::unique_ptr<ImageDocument> HeifLoader::load(const QString &path, bool hqMode)
{
    Q_UNUSED(hqMode); // nur FITS/XISF/TIFF haben >16-Bit-Quellen (Phase 10)

    heif_context *ctx = heif_context_alloc();
    heif_error err = heif_context_read_from_file(ctx, path.toUtf8().constData(), nullptr);
    if (err.code != heif_error_Ok) {
        heif_context_free(ctx);
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("HEIF nicht lesbar: %1").arg(QString::fromUtf8(err.message)));
    }

    heif_image_handle *handle = nullptr;
    err = heif_context_get_primary_image_handle(ctx, &handle);
    if (err.code != heif_error_Ok) {
        heif_context_free(ctx);
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("Kein primäres HEIF-Bild: %1").arg(QString::fromUtf8(err.message)));
    }

    heif_image *img = nullptr;
    // Schnellen Decoder bevorzugen: ffmpeg-Plugin (falls vorhanden) vor libde265.
    heif_decoding_options *options = heif_decoding_options_alloc();
    const char *preferred[] = {"ffmpeg", "libde265"};
    const int count = heif_get_decoder_descriptors(heif_compression_HEVC, nullptr, 0);
    std::vector<const heif_decoder_descriptor *> decoders(static_cast<size_t>(count > 0 ? count : 0));
    if (count > 0)
        heif_get_decoder_descriptors(heif_compression_HEVC, decoders.data(), count);
    for (const char *pref : preferred) {
        for (const heif_decoder_descriptor *d : decoders) {
            const char *id = heif_decoder_descriptor_get_id_name(d);
            if (id && strstr(id, pref)) {
                options->decoder_id = id;
                break;
            }
        }
        if (options->decoder_id)
            break;
    }
    err = heif_decode_image(handle, &img, heif_colorspace_RGB, heif_chroma_interleaved_RGB, options);
    heif_decoding_options_free(options);
    if (err.code != heif_error_Ok) {
        heif_image_handle_release(handle);
        heif_context_free(ctx);
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("HEIF nicht decodierbar: %1").arg(QString::fromUtf8(err.message)));
    }

    const int width = heif_image_get_width(img, heif_channel_interleaved);
    const int height = heif_image_get_height(img, heif_channel_interleaved);
    int stride = 0;
    const uint8_t *plane = heif_image_get_plane_readonly(img, heif_channel_interleaved, &stride);

    QImage image(width, height, QImage::Format_RGB888);
    for (int y = 0; y < height; ++y) {
        memcpy(image.scanLine(y), plane + static_cast<size_t>(y) * stride, static_cast<size_t>(width) * 3);
    }

    QMap<QString, QString> metadata;
    metadata.insert(QStringLiteral("size"), QStringLiteral("%1x%2").arg(width).arg(height));
    metadata.insert(QStringLiteral("format"), QStringLiteral("heif"));
    // Phase 10 AG5: Quell-Bittiefe für die Toolbar-Kurzinfo (Quellbild vor Pipeline).
    metadata.insert(QStringLiteral("sourceBitDepth"), QString::number(bitsPerChannelOf(image)));
    metadata.insert(QStringLiteral("sourceDataType"), QStringLiteral("int"));

    heif_image_release(img);
    heif_image_handle_release(handle);
    heif_context_free(ctx);
    return std::make_unique<ImageDocument>(image, metadata, path);
}
