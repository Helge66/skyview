// Phase 16 AG5: Pfad-Validierung (siehe Header).
#include "McpPathGuard.h"

#include <QDir>
#include <QFileInfo>

bool mcppathguard::resolveWithin(const QString &workingDir, const QString &relPath, QString *absoluteOut)
{
    if (workingDir.isEmpty() || relPath.isEmpty())
        return false;
    if (QDir::isAbsolutePath(relPath))
        return false; // nur relative Pfade
    QDir base(workingDir);
    const QString baseCanon = base.canonicalPath();
    if (baseCanon.isEmpty())
        return false;
    // cleanPath normalisiert „.“ und „..“ lexikalisch — ein Escape landet
    // außerhalb von base und wird am Präfix-Check abgelehnt.
    const QString cleaned = base.cleanPath(base.absoluteFilePath(relPath));
    // Symlinks auflösen: kanonischer Pfad, falls existent; sonst kanonischer
    // Vaterpfad + Dateiname (Zieldatei darf noch nicht existieren).
    QFileInfo fi(cleaned);
    QString canon = fi.canonicalFilePath();
    if (canon.isEmpty())
        canon = QDir(fi.absolutePath()).canonicalPath() + QLatin1Char('/') + fi.fileName();
    if (canon != baseCanon && !canon.startsWith(baseCanon + QLatin1Char('/')))
        return false;
    if (absoluteOut)
        *absoluteOut = canon;
    return true;
}
