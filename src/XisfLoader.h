#pragma once

#include "IImageLoader.h"

// Loader für XISF (Extensible Image Serialization Format) mit eigenem Parser
// (offenes Format, keine Standardbibliothek) — Phase 2, AG2.
// Aufbau: 8 Byte Magic "XISF0100", XML-Header (gepolstert), Bilddaten als
// Attachment (location="attachment:<offset>:<size>").
class XisfLoader : public IImageLoader
{
public:
    std::unique_ptr<ImageDocument> load(const QString &path, bool hqMode = false) override;
};
