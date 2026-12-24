#pragma once

#include "IImageLoader.h"

// Loader für JPG/PNG/BMP über die Qt-Bild-IO (QImageReader) — Phase 2, AG2.
class QtImageLoader : public IImageLoader
{
public:
    std::unique_ptr<ImageDocument> load(const QString &path, bool hqMode = false) override;
};
