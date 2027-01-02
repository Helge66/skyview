#pragma once

#include <QImage>
#include <QMap>
#include <QObject>
#include <QString>

// Phase 15 AG1: Bayer-/CFA-Muster (2×2) für die Debayer-Erkennung.
enum class BayerPattern { None, RGGB, BGGR, GBRG, GRBG };

// Phase 15 AG1: Ergebnis der Debayer-Erkennung beim Einlesen
// (Dateityp + Metadaten, siehe specs/.../plan.md AG1).
struct DebayerInfo {
    bool possible = false;                        // debayer-fähig erkannt
    BayerPattern pattern = BayerPattern::None;    // erkanntes Pattern (None = unbekannt)
};

// Datenmodell für das temporär eingelesene Bild (AG3, plan.md).
// Die GUI arbeitet nur gegen dieses Modell — definierte Schnittstelle
// zwischen GUI und Dateizugriff/Bildmanipulation (modulares Layout,
// siehe specs/tech-stack.md "Architektur").
//
// Enthält die Dirty-Flag-Schnittstelle für spätere Manipulationen
// (Phase 4). In Phase 1 wird sie noch nicht aktiviert (plan.md AG3).
// Bittiefe pro Kanal einer QImage (Quellbild vor der Pipeline-Konvertierung) —
// Phase 10 AG5: für die Toolbar-Kurzinfo (Quell-Bittiefe der Datei, unabhängig
// von der internen 16-Bit-/Float-Pipeline).
inline int bitsPerChannelOf(const QImage &img)
{
    if (img.isNull())
        return 0;
    // Kanäle aus den Bytes pro Pixel: Graustufen 1, RGB 3, RGBX/Alpha 4.
    // (hasAlphaChannel() ist für Format_RGB32 false — X-Kanal zählt trotzdem!)
    const int bytesPerPixel = img.depth() / 8;
    const int channels = img.isGrayscale() ? 1 : (bytesPerPixel >= 4 ? 4 : 3);
    return img.depth() / channels;
}

// Phase 18 AG4: Farbmodell des Bildes aus dem QImage-Format ermitteln
// (MONO / RGB / RGBA / CMYK; LAB und YCbCr sind als Qt-Formate nicht darstellbar).
inline QString colorModelOf(const QImage &img)
{
    if (img.isNull())
        return QString();
    switch (img.format()) {
    case QImage::Format_Grayscale8:
    case QImage::Format_Grayscale16:
        return QStringLiteral("MONO");
    case QImage::Format_CMYK8888:
        return QStringLiteral("CMYK");
    default:
        break;
    }
    if (img.isGrayscale())
        return QStringLiteral("MONO");
    if (img.hasAlphaChannel())
        return QStringLiteral("RGBA");
    return QStringLiteral("RGB");
}

// 2027-01-02: QObject-Basisklasse, damit ImageView das Dokument als
// QPointer halten kann (auto-null bei Zerstörung — verhindert Use-after-free
// im paintEvent während modaler Dialoge in MainWindow::loadFileUnchecked).
class ImageDocument : public QObject
{
public:
    ImageDocument(QImage image, QMap<QString, QString> metadata, QString sourcePath,
                  QString format = QString())
        : m_image(std::move(image))
        , m_metadata(std::move(metadata))
        , m_sourcePath(std::move(sourcePath))
        , m_format(std::move(format))
    {
    }

    const QImage &image() const { return m_image; }
    // Ersetzt das Bild (Manipulationen, Phase 4+); setzt nicht das Dirty-Flag.
    void setImage(const QImage &image) { m_image = image; }
    const QMap<QString, QString> &metadata() const { return m_metadata; }
    void setMetadata(const QMap<QString, QString> &metadata) { m_metadata = metadata; } // Phase 18 AG4: sourceColorModel nachtragen
    QString sourcePath() const { return m_sourcePath; }
    // Quellformat (klein, z. B. "fit", "xisf") — ab Phase 2 (AG1).
    QString format() const { return m_format; }
    void setFormat(const QString &format) { m_format = format; }

    // Dirty-Flag-Schnittstelle (Manipulations-Tracking).
    // Aktivierung erst mit Phase 4 — siehe specs/roadmap.md Phase 2/4.
    bool isDirty() const { return m_dirty; }
    void setDirty(bool dirty) { m_dirty = dirty; }

    // Phase 15 AG1: Debayer-Erkennung (Ergebnis des Loaders/Dispatchers).
    const DebayerInfo &debayerInfo() const { return m_debayerInfo; }
    void setDebayerInfo(const DebayerInfo &info) { m_debayerInfo = info; }

private:
    QImage m_image;
    QMap<QString, QString> m_metadata;
    QString m_sourcePath;
    QString m_format;
    bool m_dirty = false;
    DebayerInfo m_debayerInfo; // Phase 15 AG1
};
