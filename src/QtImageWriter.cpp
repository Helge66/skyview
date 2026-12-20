#include "QtImageWriter.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QImageWriter>

#include "ImageDocument.h"
#include "SkyviewError.h"

namespace {
constexpr const char *kFunction = "QtImageWriter::save";
QString tr(const char *s) { return QCoreApplication::translate("QtImageWriter", s); }
} // namespace

void QtImageWriter::save(const ImageDocument &document, const QString &path)
{
    const QString format = QFileInfo(path).suffix().toLower();
    QImageWriter writer(path, format.toUtf8());
    if (!writer.canWrite())
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("Format nicht schreibbar: %1").arg(format));
    // Verlustfreiheit (mission.md Kernprinzip 5): maximale Qualität — bei JPG
    // Qualität 100, bei PNG/BMP verlustfrei (100 = geringste Dateigröße).
    writer.setQuality(100);
    // 8-Bit-Zielformate: 16-Bit-Dokument formatbedingt auf 8 Bit quantisieren.
    const QImage img = document.image().convertToFormat(QImage::Format_RGB888);
    if (!writer.write(img))
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("Schreiben fehlgeschlagen: %1").arg(writer.errorString()));
}
