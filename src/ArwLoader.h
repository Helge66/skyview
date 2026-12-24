#pragma once

#include "IImageLoader.h"

// Loader für ARW (Sony-Rohformat) über libraw — Phase 2, AG2.
class ArwLoader : public IImageLoader
{
public:
    std::unique_ptr<ImageDocument> load(const QString &path, bool hqMode = false) override;
};
