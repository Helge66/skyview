#pragma once

#include "IImageWriter.h"

// Writer für TIFF über libtiff — Phase 2, AG3.
class TiffWriter : public IImageWriter
{
public:
    void save(const ImageDocument &document, const QString &path) override;
    // Phase 10 AG11: Pixelformat Int8/Int16/Int32 (UINT) oder Float32 (IEEEFP).
    void save(const ImageDocument &document, const QString &path, PixelFormat pf) override;
};
