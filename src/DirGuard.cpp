// Phase 17 AG9: Implementierung der zentralen Verzeichnis-Prüffunktion (siehe Header).
#include "DirGuard.h"

#include <QDir>
#include <QFileInfo>

namespace {

// Kanonischer Pfad: Symlinks auflösen, falls existent; sonst kanonischer
// Vaterpfad + Dateiname (Zieldatei darf noch nicht existieren).
QString canonicalOf(const QString &path)
{
    QFileInfo fi(path);
    QString canon = fi.canonicalFilePath();
    if (canon.isEmpty())
        canon = QDir(fi.absolutePath()).canonicalPath() + QLatin1Char('/') + fi.fileName();
    return canon;
}

bool isWithin(const QString &canon, const QString &baseCanon)
{
    return canon == baseCanon || canon.startsWith(baseCanon + QLatin1Char('/'));
}

} // namespace

DirCheck dirguard::checkSetRoot(Actor actor, const QString &newRoot)
{
    DirCheck r;
    if (actor != Actor::User) {
        r.errorKey = QStringLiteral("root_set_forbidden_for_mcp");
        return r;
    }
    if (newRoot.isEmpty()) {
        r.errorKey = QStringLiteral("root_empty");
        return r;
    }
    const QString canon = QDir(newRoot).canonicalPath();
    if (canon.isEmpty() || !QDir(canon).exists()) {
        r.errorKey = QStringLiteral("root_not_found");
        return r;
    }
    r.ok = true;
    r.canonicalPath = canon;
    return r;
}

DirCheck dirguard::checkSetWorkingDir(Actor actor, const QString &rootDir, const QString &candidateDir)
{
    DirCheck r;
    Q_UNUSED(actor); // User und MCP dürfen beide wechseln (nur das Root selbst ist User-only)
    const QString rootCanon = QDir(rootDir).canonicalPath();
    if (rootCanon.isEmpty()) {
        r.errorKey = QStringLiteral("root_not_set");
        return r;
    }
    if (candidateDir.isEmpty()) {
        r.errorKey = QStringLiteral("workingdir_empty");
        return r;
    }
    const QDir cand(candidateDir);
    const QString canon = cand.canonicalPath();
    if (canon.isEmpty() || !cand.exists()) {
        r.errorKey = QStringLiteral("workingdir_not_found");
        return r;
    }
    // Ziel muss gleich oder unterhalb des Root liegen — nie darüber hinaus.
    if (!isWithin(canon, rootCanon)) {
        r.errorKey = QStringLiteral("workingdir_outside_root");
        return r;
    }
    r.ok = true;
    r.canonicalPath = canon;
    return r;
}

DirCheck dirguard::checkPathAccess(Actor actor, const QString &rootDir, const QString &workingDir,
                                   const QString &path)
{
    DirCheck r;
    if (path.isEmpty()) {
        r.errorKey = QStringLiteral("path_empty");
        return r;
    }
    if (actor == Actor::User) {
        // GUI-Dialoge des Users sind frei: absolute Pfade immer ok; relative
        // Pfade gegen das Arbeitsverzeichnis auflösen (ohne Root-Einschränkung).
        if (QDir::isAbsolutePath(path)) {
            r.ok = true;
            r.canonicalPath = QDir::cleanPath(path);
            return r;
        }
        if (workingDir.isEmpty()) {
            r.errorKey = QStringLiteral("workingdir_not_set");
            return r;
        }
        r.ok = true;
        r.canonicalPath = canonicalOf(QDir(workingDir).absoluteFilePath(path));
        return r;
    }
    // MCP: nur relative Pfade, aufgelöst gegen das Arbeitsverzeichnis; das
    // kanonische Ergebnis muss innerhalb des Root-Baums liegen.
    const QString rootCanon = QDir(rootDir).canonicalPath();
    if (rootCanon.isEmpty()) {
        r.errorKey = QStringLiteral("root_not_set");
        return r;
    }
    if (workingDir.isEmpty()) {
        r.errorKey = QStringLiteral("workingdir_not_set");
        return r;
    }
    if (QDir::isAbsolutePath(path)) {
        r.errorKey = QStringLiteral("absolute_path_rejected");
        return r;
    }
    const QDir base(workingDir);
    const QString baseCanon = base.canonicalPath();
    if (baseCanon.isEmpty()) {
        r.errorKey = QStringLiteral("workingdir_not_found");
        return r;
    }
    // cleanPath normalisiert „.“ und „..“ lexikalisch; ein Escape über die
    // Root-Grenze landet außerhalb von rootCanon und wird abgelehnt.
    const QString cleaned = base.cleanPath(base.absoluteFilePath(path));
    const QString canon = canonicalOf(cleaned);
    if (!isWithin(canon, rootCanon)) {
        r.errorKey = QStringLiteral("path_outside_root");
        return r;
    }
    r.ok = true;
    r.canonicalPath = canon;
    return r;
}

DirCheck dirguard::checkSaveTarget(const QString &rootDir, const QString &path)
{
    DirCheck r;
    if (path.isEmpty()) {
        r.errorKey = QStringLiteral("path_empty");
        return r;
    }
    const QString rootCanon = QDir(rootDir).canonicalPath();
    if (rootCanon.isEmpty()) {
        // Kein Root gesetzt → frei (Datei/Öffnen hätte Root gesetzt).
        r.ok = true;
        r.canonicalPath = QDir::cleanPath(path);
        return r;
    }
    const QString canon = canonicalOf(QDir::cleanPath(path));
    if (!isWithin(canon, rootCanon)) {
        r.errorKey = QStringLiteral("save_target_outside_root");
        return r;
    }
    r.ok = true;
    r.canonicalPath = canon;
    return r;
}
