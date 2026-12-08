#pragma once

class QObject;
class QWidget;
class SkyviewError;

// Klartext-Fehlerdialog (Querschnitt Fehlerbehandlung, siehe specs/roadmap.md):
// nennt die fehlerliefernde Funktion, ist bestätigungspflichtig (OK) und
// schließt nach der Bestätigung.
class ErrorDialog
{
public:
    static void show(QWidget *parent, const SkyviewError &error);
};
