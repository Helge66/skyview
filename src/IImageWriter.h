#pragma once

#include <QString>

class ImageDocument;

// Schnittstelle Speichern (AG1, Phase 2): Gegenstück zu IImageLoader.
// Schreibt Bilddaten und Metadaten; wirft SkyviewError bei Fehlern.
class IImageWriter
{
public:
    virtual ~IImageWriter() = default;
    virtual void save(const ImageDocument &document, const QString &path) = 0;
};
