#pragma once

// Phase 16 AG5: Pfad-Validierung für dateibezogene MCP-Tools.
// Arbeitsverzeichnis-Regel (mission.md Kernprinzip 13): nur relative Pfade,
// aufgelöst innerhalb/unterhalb des Arbeitsverzeichnisses; absolute Pfade und
// „..“-Escapes (auch via Symlink) werden abgelehnt.

#include <QString>

namespace mcppathguard {

// Löst relPath gegen workingDir auf. Rückgabe true, wenn das Ergebnis
// innerhalb/unterhalb von workingDir liegt; dann ist *absoluteOut der kanonische
// absolute Pfad. Sonst false (kein Schreib-/Lesezugriff erlaubt).
bool resolveWithin(const QString &workingDir, const QString &relPath, QString *absoluteOut);

} // namespace mcppathguard
