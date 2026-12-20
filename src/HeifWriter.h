#pragma once

#include "IImageWriter.h"

// Writer für HEIF/HEIC über libheif (HEVC/x265) — Phase 2, AG3.
class HeifWriter : public IImageWriter
{
public:
    void save(const ImageDocument &document, const QString &path) override;
};
