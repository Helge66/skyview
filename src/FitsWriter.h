#pragma once

#include "IImageWriter.h"

// Writer für FITS über cfitsio — Phase 2, AG3.
// Schreibt 32-bit float RGB/Graustufen (Wertebereich 0..1) inkl. Header-Keys.
class FitsWriter : public IImageWriter
{
public:
    void save(const ImageDocument &document, const QString &path) override;
};
