#pragma once

#include "IImageWriter.h"

// Writer für XISF mit eigenem Serializer — Phase 2, AG3.
// Schreibt Magic + XML-Header (mit FITSKeywords) + RGB888-Daten als Attachment.
class XisfWriter : public IImageWriter
{
public:
    void save(const ImageDocument &document, const QString &path) override;
};
