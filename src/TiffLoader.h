#pragma once

#include "IImageLoader.h"

// Loader für TIFF über libtiff — Phase 2, AG2.
class TiffLoader : public IImageLoader
{
public:
    std::unique_ptr<ImageDocument> load(const QString &path, bool hqMode = false) override;
};
