#pragma once

#include <QImage>
#include <QString>

class ImageDocument;

// Ziel-Pixelformat beim Speichern (Phase 10 AG11, User-Entscheid 2026-12-24).
// Source = Einlese-Pixelformat der Quelldatei (aus Loader-Metadaten).
enum class PixelFormat { Source, Int8, Int16, Int32, Float32, Float64 };

// Schnittstelle Speichern (AG1, Phase 2): Gegenstück zu IImageLoader.
// Schreibt Bilddaten und Metadaten; wirft SkyviewError bei Fehlern.
class IImageWriter
{
public:
    virtual ~IImageWriter() = default;
    virtual void save(const ImageDocument &document, const QString &path) = 0;
    // Phase 10 AG11: Speichern mit Ziel-Pixelformat. Default-Implementierung
    // ignoriert pf (8-Bit-Formate wie JPG/BMP/HEIF/ARW haben keine Wahl).
    virtual void save(const ImageDocument &document, const QString &path, PixelFormat pf)
    {
        Q_UNUSED(pf);
        save(document, path);
    }
};

// Normalisierter Kanalwert [0,1] des Bildes an (x, y); c = 0..2 (bei Graustufen c=0).
// Interne Formate: RGBX64/Grayscale16 (16-Bit-Pipeline) oder FPx4 (HQ Mode).
inline double channel01(const QImage &img, int x, int y, int c)
{
    const QImage::Format f = img.format();
    if (f == QImage::Format_RGBX32FPx4 || f == QImage::Format_RGBA32FPx4) {
        const float *line = reinterpret_cast<const float *>(img.constScanLine(y));
        return line[4 * x + c];
    }
    if (f == QImage::Format_Grayscale8)
        return reinterpret_cast<const uchar *>(img.constScanLine(y))[x] / 255.0;
    if (f == QImage::Format_Grayscale16)
        return reinterpret_cast<const quint16 *>(img.constScanLine(y))[x] / 65535.0;
    const quint16 *line = reinterpret_cast<const quint16 *>(img.constScanLine(y));
    return line[4 * x + c] / 65535.0;
}

inline bool imageIsGray(const QImage &img)
{
    return img.format() == QImage::Format_Grayscale8 || img.format() == QImage::Format_Grayscale16;
}
