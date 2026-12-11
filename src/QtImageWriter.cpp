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
    if (!writer.write(document.image()))
        throw SkyviewError(QString::fromLatin1(kFunction),
                           tr("Schreiben fehlgeschlagen: %1").arg(writer.errorString()));
}
