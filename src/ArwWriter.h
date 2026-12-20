#pragma once

#include "IImageWriter.h"

// Writer für ARW — Phase 2, AG3. Hinweis: ARW ist ein TIFF-basiertes
// Kamera-Rohformat; libraw kann nicht truly roh encodieren. Es wird eine
// TIFF-Struktur mit .arw-Endung geschrieben (best effort).
class ArwWriter : public IImageWriter
{
public:
    void save(const ImageDocument &document, const QString &path) override;
};
