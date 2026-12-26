#pragma once

#include "IImageWriter.h"

// Writer für XISF mit eigenem Serializer — Phase 2, AG3.
// Schreibt Magic + XML-Header (mit FITSKeywords) + RGB888-Daten als Attachment.
class XisfWriter : public IImageWriter
{
public:
    void save(const ImageDocument &document, const QString &path) override;
    // Phase 10 AG11: Pixelformat UInt8/UInt16/UInt32/Float32/Float64.
    void save(const ImageDocument &document, const QString &path, PixelFormat pf) override;
};
