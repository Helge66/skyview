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
    // hqMode (Phase 10): bei >16-Bit-Quellen verlustfrei als Float
    // (Format_RGBX32FPx4) liefern statt auf 16 Bit skalieren.
    virtual std::unique_ptr<ImageDocument> load(const QString &path, bool hqMode = false) = 0;
};
