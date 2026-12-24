#pragma once

#include <memory>
#include <QString>
#include <QStringList>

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
    static void save(const ImageDocument &document, const QString &path); // wirft SkyviewError

    // Alle ladbaren Endungen (für Dateidialog-Filter, mission.md Kernprinzip 4).
    static QStringList supportedExtensions();
    // Musterliste für QFileDialog: "*.fit *.fits *.xisf …".
    static QString supportedPatterns();
    // QFileDialog-kompatible Filterliste: "Bilddateien (...);;Alle Dateien (*)".
    static QString loadFilter();
};
