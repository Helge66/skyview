#pragma once

// Phase 17 AG9: Zentrale Prüffunktion für das Root-/Arbeitsverzeichnis-Regelwerk
// (mission.md Kernprinzip 13, Root-Arbeitsverzeichnis-Regel). ALLE Datei- und
// Verzeichniszugriffe — GUI (MainWindow/FilePanelWidget) und MCP (McpBridge) —
// laufen über diese Funktionen; der Actor-Parameter (User/Mcp) macht das
// Regelwerk an einer Stelle ablesbar und per Unit-Test prüfbar.
//
// Regeln (User-Entscheid 2026-12-30, Phase 17):
// - Root-Arbeitsverzeichnis setzen: NUR Actor::User (GUI), nie per MCP.
// - Arbeitsverzeichnis wechseln: User + MCP, Ziel muss gleich oder unterhalb
//   des Root liegen (kanonisch), existieren und ein Verzeichnis sein.
// - Datei-/Verzeichniszugriff: MCP nur relative Pfade ab Arbeitsverzeichnis,
//   kanonisches Ergebnis muss innerhalb des Root-Baums liegen; User-GUI-Dialoge
//   sind frei (absolute Pfade), Datei/Öffnen setzt Root neu.

#include <QString>

enum class Actor { User, Mcp };

struct DirCheck {
    bool ok = false;
    QString canonicalPath; // kanonischer absoluter Pfad (bei ok)
    QString errorKey;      // maschinenlesbarer Grund (bei !ok, z. B. für MCP-Fehler)
};

namespace dirguard {

// Root-Arbeitsverzeichnis setzen. Nur Actor::User darf (GUI-Button
// „Root-Verzeichnis wählen" / Datei → Öffnen); MCP wird immer abgelehnt.
DirCheck checkSetRoot(Actor actor, const QString &newRoot);

// Arbeitsverzeichnis wechseln. Erlaubt für User und MCP; das Zielverzeichnis
// muss kanonisch gleich dem Root oder ein Unterverzeichnis davon sein.
// candidateDir: absoluter Pfad des gewünschten Arbeitsverzeichnisses.
DirCheck checkSetWorkingDir(Actor actor, const QString &rootDir, const QString &candidateDir);

// Datei-/Verzeichniszugriff. MCP: nur relative Pfade, aufgelöst gegen
// workingDir, kanonisches Ergebnis innerhalb des Root-Baums (inkl. Symlink-
// Auflösung). User: absolute Pfade frei (GUI-Dialoge); relative Pfade werden
// gegen workingDir aufgelöst (ohne Root-Einschränkung).
DirCheck checkPathAccess(Actor actor, const QString &rootDir, const QString &workingDir,
                         const QString &path);

// User-Speicherziel („Speichern unter“): Ziel muss innerhalb des Root-Baums
// liegen — Root wechselt nie „heimlich" durch Speichern (leer = kein Root gesetzt
// → frei). Datei/Öffnen ist davon NICHT betroffen (setzt Root neu).
DirCheck checkSaveTarget(const QString &rootDir, const QString &path);

} // namespace dirguard
