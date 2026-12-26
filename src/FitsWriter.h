#pragma once

#include "IImageWriter.h"

// Writer für FITS über cfitsio — Phase 2, AG3.
// Schreibt RGB/Graustufen inkl. Header-Keys; Pixelformat über PixelFormat
// (Phase 10 AG11): Int8/Int16/Int32/Float32/Float64 (BITPIX 8/16/32/-32/-64),
// Source = Einlese-Pixelformat. FPx4 wird verlustfrei als Float geschrieben.
class FitsWriter : public IImageWriter
{
public:
    void save(const ImageDocument &document, const QString &path) override;
    void save(const ImageDocument &document, const QString &path, PixelFormat pf) override;
};
