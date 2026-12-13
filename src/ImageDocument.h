#pragma once

#include <QImage>
#include <QMap>
#include <QString>

// Datenmodell für das temporär eingelesene Bild (AG3, plan.md).
// Die GUI arbeitet nur gegen dieses Modell — definierte Schnittstelle
// zwischen GUI und Dateizugriff/Bildmanipulation (modulares Layout,
// siehe specs/tech-stack.md "Architektur").
//
// Enthält die Dirty-Flag-Schnittstelle für spätere Manipulationen
// (Phase 4). In Phase 1 wird sie noch nicht aktiviert (plan.md AG3).
class ImageDocument
{
public:
    ImageDocument(QImage image, QMap<QString, QString> metadata, QString sourcePath,
                  QString format = QString())
        : m_image(std::move(image))
        , m_metadata(std::move(metadata))
        , m_sourcePath(std::move(sourcePath))
        , m_format(std::move(format))
    {
    }

    const QImage &image() const { return m_image; }
    // Ersetzt das Bild (Manipulationen, Phase 4+); setzt nicht das Dirty-Flag.
    void setImage(const QImage &image) { m_image = image; }
    const QMap<QString, QString> &metadata() const { return m_metadata; }
    QString sourcePath() const { return m_sourcePath; }
    // Quellformat (klein, z. B. "fit", "xisf") — ab Phase 2 (AG1).
    QString format() const { return m_format; }
    void setFormat(const QString &format) { m_format = format; }

    // Dirty-Flag-Schnittstelle (Manipulations-Tracking).
    // Aktivierung erst mit Phase 4 — siehe specs/roadmap.md Phase 2/4.
    bool isDirty() const { return m_dirty; }
    void setDirty(bool dirty) { m_dirty = dirty; }

private:
    QImage m_image;
    QMap<QString, QString> m_metadata;
    QString m_sourcePath;
    QString m_format;
    bool m_dirty = false;
};
