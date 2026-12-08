#pragma once

#include <memory>

#include <QMainWindow>

class IImageLoader;
class ImageDocument;
class ImageView;

// Hauptfenster: Menüleiste oben, Werkzeugleiste unten (Platzhalter),
// Bildanzeigebereich zentral (AG2, plan.md).
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    // Lädt eine Bilddatei über die Dateizugriff-Schnittstelle.
    // Bei Fehler erscheint der Klartext-Fehlerdialog (AG1); Rückgabe false.
    bool openFile(const QString &path);

    // Formatfilter des Öffnen-Dialogs: unterstützte Bildformate (Extension),
    // während der Auswahl auf alle Formate (*) umstellbar (mission.md Kernprinzip 4).
    static QString openFileFilter();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void setupMenuBar();
    void setupToolBar();
    void applyInitialGeometry();

    ImageView *m_view = nullptr;
    std::unique_ptr<IImageLoader> m_loader;   // Dateizugriff über Schnittstelle
    std::unique_ptr<ImageDocument> m_document; // temporäres Bild (GUI-Schnittstelle)
};
