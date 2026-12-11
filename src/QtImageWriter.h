#pragma once

#include "IImageWriter.h"

// Writer für JPG/PNG/BMP über die Qt-Bild-IO (QImageWriter) — Phase 2, AG3.
class QtImageWriter : public IImageWriter
{
public:
    void save(const ImageDocument &document, const QString &path) override;
};
