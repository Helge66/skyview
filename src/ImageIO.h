#pragma once

#include <memory>
#include <QList>
#include <QString>
#include <QStringList>

#include "IImageWriter.h"
#include "ImageDocument.h"

// Zentraler Einstieg für Dateizugriff (AG1, Phase 2): erkennt das Format
// anhand Dateiinhalt/Endung und delegiert an den passenden Loader/Writer.
// Die GUI spricht nur ImageIO an, nie die konkreten Formate.
class ImageIO
{
public:
    // Formatkennung (klein): "fit", "xisf", "heif", "tiff", "jpg", "png", "bmp", "arw".
    static QString detectFormat(const QString &path);

    // hqMode (Phase 10): >16-Bit-Quellen verlustfrei als Float (FPx4) laden.
    static std::unique_ptr<ImageDocument> load(const QString &path, bool hqMode = false); // wirft SkyviewError
    // Phase 10 AG11: pixelFormat = Ziel-Pixelformat (Default Source = Einlese-Pixelformat).
    static void save(const ImageDocument &document, const QString &path,
                     PixelFormat pixelFormat = PixelFormat::Source); // wirft SkyviewError

    // Phase 10 AG11: vom Dateiformat unterstützte Pixelformate (für Speichern-unter-Dialog;
    // size() <= 1 -> keine Wahl, Auswahl inaktiv). Default-Quelle: Loader-Metadaten.
    static QList<PixelFormat> supportedPixelFormats(const QString &format);
    static PixelFormat sourcePixelFormat(const ImageDocument &document);
    static QString pixelFormatName(PixelFormat pf); // z. B. "16 Bit Int", "32 Bit Float"

    // Alle ladbaren Endungen (für Dateidialog-Filter, mission.md Kernprinzip 4).
    static QStringList supportedExtensions();
    // Musterliste für QFileDialog: "*.fit *.fits *.xisf …".
    static QString supportedPatterns();
    // QFileDialog-kompatible Filterliste: "Bilddateien (...);;Alle Dateien (*)".
    static QString loadFilter();
};
