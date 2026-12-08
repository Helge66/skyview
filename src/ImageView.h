#pragma once

#include <QWidget>

class ImageDocument;

// Bildanzeigebereich des Hauptfensters (AG2/AG4).
// Zeigt das temporäre Bild linear (ohne Stretch), gleichachsig skaliert,
// Letterbox-Default (schwarze Balken), siehe specs/roadmap.md Phase 3.
class ImageView : public QWidget
{
    Q_OBJECT

public:
    explicit ImageView(QWidget *parent = nullptr);

    void setDocument(const ImageDocument *document); // nullptr: leerer Bildbereich

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    const ImageDocument *m_document = nullptr;
};
