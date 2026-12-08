#pragma once

#include <memory>
#include <QString>

#include "ImageDocument.h"

// Schnittstelle Dateizugriff (modulares Layout, siehe specs/tech-stack.md):
// Die GUI kennt nur diese Schnittstelle, nicht das konkrete Dateiformat.
// Konkrete Implementierung Phase 1: FitsLoader (cfitsio).
class IImageLoader
{
public:
    virtual ~IImageLoader() = default;

    // Lädt ein Bild inklusive Metadaten (Header).
    // Wirft SkyviewError mit Angabe der fehlerliefernden Funktion.
    virtual std::unique_ptr<ImageDocument> load(const QString &path) = 0;
};
