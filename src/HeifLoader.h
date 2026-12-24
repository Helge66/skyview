#pragma once

#include "IImageLoader.h"

// Loader für HEIF/HEIC über libheif — Phase 2, AG2.
class HeifLoader : public IImageLoader
{
public:
    std::unique_ptr<ImageDocument> load(const QString &path, bool hqMode = false) override;
};
