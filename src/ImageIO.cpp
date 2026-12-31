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

// Phase 15 AG1: Pattern-String ("RGGB" etc.) in Enum umwandeln.
BayerPattern patternFromString(const QString &s)
{
    const QString v = s.trimmed().toUpper();
    if (v == QLatin1String("RGGB")) return BayerPattern::RGGB;
    if (v == QLatin1String("BGGR")) return BayerPattern::BGGR;
    if (v == QLatin1String("GBRG")) return BayerPattern::GBRG;
    if (v == QLatin1String("GRBG")) return BayerPattern::GRBG;
    return BayerPattern::None;
}

// Phase 15 AG1: libraw filters (32-Bit-Maske) → BayerPattern.
// libraw kodiert das 2×2-Muster in den 4 Nibbles (je 2 Bit pro Farbe).
// Standard-Zuordnung (libraw-Dokumentation):
//   0x94949494 = RGGB, 0x61616161 = BGGR, 0x49494949 = GBRG, 0x16161616 = GRBG
BayerPattern patternFromLibrawFilters(quint32 filters)
{
    switch (filters) {
    case 0x94949494u: return BayerPattern::RGGB;
    case 0x61616161u: return BayerPattern::BGGR;
    case 0x49494949u: return BayerPattern::GBRG;
    case 0x16161616u: return BayerPattern::GRBG;
    default: return BayerPattern::None;
    }
}

// Phase 15 AG1: Zentrale Debayer-Erkennung aus Dateityp + Metadaten.
// Ergebnis landet im ImageDocument (debayerInfo).
DebayerInfo detectDebayerInfo(const QString &format, const QMap<QString, QString> &meta)
{
    DebayerInfo info;

    if (format == QLatin1String("fit") || format == QLatin1String("xisf")) {
        // FITS/XISF: Mono (1 Kanal) + Bayer-Keyword → debayer-fähig.
        // Kanalzahl steht in den Metadaten (NAXIS3 für FITS; für XISF als "channels"-Key
        // oder implizit — hier heuristisch: wenn BAYERPAT/CFAPATTERN gesetzt, ist es Mono-Roh).
        const QString bayerpat = meta.value(QStringLiteral("BAYERPAT"));
        const QString cfapattern = meta.value(QStringLiteral("CFAPATTERN"));
        const QString colortyp = meta.value(QStringLiteral("COLORTYP")).toUpper();
        const bool isBayer = !bayerpat.isEmpty() || !cfapattern.isEmpty()
                             || colortyp.contains(QLatin1String("BAYER"));
        if (isBayer) {
            info.possible = true;
            // Priorität: BAYERPAT > CFAPATTERN > Default RGGB
            BayerPattern p = patternFromString(bayerpat);
            if (p == BayerPattern::None)
                p = patternFromString(cfapattern);
            if (p == BayerPattern::None)
                p = BayerPattern::RGGB; // Default bei gesetztem COLORTYP=BAYER ohne Pattern
            info.pattern = p;
        }
    } else if (format == QLatin1String("arw")) {
        // ARW: echtes Bayer-Roh nur wenn libraw colors==1 (ein Kanäles CFA, raw_image)
        // UND filters!=0 (Bayer-Maske). 2026-12-29: colors==3 (bereits RGB im
        // ARW-Container, z. B. streched-rgb-16i.ARW) darf NICHT debayert werden —
        // der ArwLoader dekodiert ohnehin per dcraw_process bereits zu RGB.
        const QString filtersStr = meta.value(QStringLiteral("librawFilters"));
        bool ok = false;
        const quint32 filters = filtersStr.toUInt(&ok, 16); // hex
        const int colors = meta.value(QStringLiteral("librawColors")).toInt();
        if (ok && filters != 0 && colors == 1) {
            info.possible = true;
            info.pattern = patternFromLibrawFilters(filters);
        }
    } else if (format == QLatin1String("tiff")) {
        // TIFF: PhotometricInterpretation == 32803 (CFA) → debayer-fähig.
        const QString photometric = meta.value(QStringLiteral("PhotometricInterpretation"));
        if (photometric == QLatin1String("32803")) {
            info.possible = true;
            // Pattern aus CFAPattern-Tag (TIFF-Standard), Default RGGB.
            const QString cfa = meta.value(QStringLiteral("CFAPattern"));
            // TIFF CFAPattern ist Byte-Array kodiert als String "RGGB" o.ä. — vereinfacht:
            info.pattern = patternFromString(cfa);
            if (info.pattern == BayerPattern::None)
                info.pattern = BayerPattern::RGGB;
        }
    }
    // JPG/PNG/BMP/HEIF: Default RGB — debayerPossible bleibt false.

    return info;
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
    // Phase 15 AG1: Debayer-Erkennung zentral aus Dateityp + Metadaten.
    document->setDebayerInfo(detectDebayerInfo(format, document->metadata()));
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

void ImageIO::save(const ImageDocument &document, const QString &path, PixelFormat pixelFormat)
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
    // Phase 10 AG11: Ziel-Pixelformat durchreichen (8-Bit-Formate ignorieren es).
    writer->save(document, path, pixelFormat);
}

QList<PixelFormat> ImageIO::supportedPixelFormats(const QString &format)
{
    // Phase 10 AG11 (User-Entscheid 2026-12-24): nur Formate mit echter Wahl
    // liefern mehr als ein Pixelformat; sonst ist die Auswahl inaktiv.
    if (format == QLatin1String("fit"))
        return {PixelFormat::Int8, PixelFormat::Int16, PixelFormat::Int32,
                PixelFormat::Float32, PixelFormat::Float64};
    if (format == QLatin1String("tiff"))
        return {PixelFormat::Int8, PixelFormat::Int16, PixelFormat::Int32, PixelFormat::Float32};
    if (format == QLatin1String("xisf"))
        return {PixelFormat::Int8, PixelFormat::Int16, PixelFormat::Int32,
                PixelFormat::Float32, PixelFormat::Float64};
    if (format == QLatin1String("png"))
        return {PixelFormat::Int8, PixelFormat::Int16};
    // jpg, bmp, heif, arw: nur 8 Bit — keine Pixelformat-Wahl (inaktiv)
    return {PixelFormat::Int8};
}

PixelFormat ImageIO::sourcePixelFormat(const ImageDocument &document)
{
    // Phase 10 AG11: Einlese-Pixelformat aus den Loader-Metadaten; Fallback:
    // FITS-BITPIX aus den Header-Metadaten.
    const QMap<QString, QString> meta = document.metadata();
    const int bits = meta.value(QStringLiteral("sourceBitDepth")).toInt();
    const bool isFloat = meta.value(QStringLiteral("sourceDataType")) == QLatin1String("float");
    if (bits > 0) {
        if (isFloat)
            return bits == 64 ? PixelFormat::Float64 : PixelFormat::Float32;
        switch (bits) {
        case 8: return PixelFormat::Int8;
        case 32: return PixelFormat::Int32;
        default: return PixelFormat::Int16;
        }
    }
    const QString bitpix = meta.value(QStringLiteral("BITPIX"));
    if (bitpix == QLatin1String("-64"))
        return PixelFormat::Float64;
    if (bitpix == QLatin1String("-32"))
        return PixelFormat::Float32;
    if (bitpix == QLatin1String("8"))
        return PixelFormat::Int8;
    if (bitpix == QLatin1String("32") || bitpix == QLatin1String("64"))
        return PixelFormat::Int32;
    return PixelFormat::Int16;
}

QString ImageIO::pixelFormatName(PixelFormat pf)
{
    switch (pf) {
    case PixelFormat::Int8: return QStringLiteral("8 Bit Int");
    case PixelFormat::Int16: return QStringLiteral("16 Bit Int");
    case PixelFormat::Int32: return QStringLiteral("32 Bit Int");
    case PixelFormat::Float32: return QStringLiteral("32 Bit Float");
    case PixelFormat::Float64: return QStringLiteral("64 Bit Float");
    case PixelFormat::Source: return QStringLiteral("Wie eingelesen");
    }
    return QString();
}

