#pragma once

#include "IImageLoader.h"

// FITS-Dateizugriff auf Basis von cfitsio (AG3, plan.md).
class FitsLoader : public IImageLoader
{
public:
    std::unique_ptr<ImageDocument> load(const QString &path, bool hqMode = false) override;
};
