#include "ArwWriter.h"

#include "TiffWriter.h"

#include "ImageDocument.h"

// ARW ist TIFF-basiert: Schreiben als TIFF-Container mit .arw-Endung.
void ArwWriter::save(const ImageDocument &document, const QString &path)
{
    TiffWriter writer;
    writer.save(document, path);
}
