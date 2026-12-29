#pragma once

#include <QCoreApplication>
#include <QImage>
#include <QList>
#include <QString>

#include "ImageDocument.h"
#include "MtfStretch.h"
#include "Debayer.h"

// Phase 11 AG1: ein Eintrag der Manipulationshistorie — Klassifikation +
// serialisierbare Parameter (mission.md Kernprinzip 7). Das Enum ist
// bewusst erweiterbar um alle (heutigen und zukünftischen) bildmanipulierenden
// Funktionen (User-Entscheid 2026-12-27): heute MTF-Streckung, künftig
// Sättigung, Crop, Rotation, Spiegeln, Pixelmathematik, Curves, GHS, Arc-Sinus.
struct Manipulation
{
    enum class Type { MtfStretch, Autostretch, Debayer }; // Phase 15 AG5: Debayer (keine Manipulation, kein Dirty-Flag)

    Type type = Type::MtfStretch;
    MtfStretch::Parameters params{};              // s/m/h (bei Type::MtfStretch)
    int channelMask = MtfStretch::kChannelAll; // Kanäle (bei MtfStretch)
    // bei Type::Autostretch (User-Entscheid 2026-12-27): verwendete Auto-Parameter
    bool autostretchLinked = false;
    MtfStretch::AutoParameters autoParams{}; // ungerkettet: mono/r/g/b; verkettet: alle = gemeinsamer Satz
    // Phase 15 AG5: bei Type::Debayer — Algorithmus + Pattern (Auto aus Metadaten aufgelöst)
    int debayerAlgoIndex = 0;                  // Index in Debayer::algorithms()
    BayerPattern debayerPattern = BayerPattern::None;

    // Wendet die Manipulation auf das Bild an (deterministisch; exakt derselbe
    // Pfad inkl. 16-Bit-Quantisierung wie im Live-Betrieb).
    QImage apply(const QImage &img) const
    {
        switch (type) {
        case Type::MtfStretch:
            return MtfStretch::applyToImage(img, params, channelMask);
        case Type::Autostretch: {
            // wie MainWindow::autostretchedImage(), aber mit den gespeicherten Parametern
            if (autostretchLinked)
                return MtfStretch::applyToImage(img, autoParams.mono, MtfStretch::kChannelAll);
            const bool gray = img.format() == QImage::Format_Grayscale16
                              || img.format() == QImage::Format_Grayscale8;
            if (gray)
                return MtfStretch::applyToImage(img, autoParams.mono);
            QImage s = MtfStretch::applyToImage(img, autoParams.r, MtfStretch::kChannelR);
            s = MtfStretch::applyToImage(s, autoParams.g, MtfStretch::kChannelG);
            s = MtfStretch::applyToImage(s, autoParams.b, MtfStretch::kChannelB);
            return s;
        }
        case Type::Debayer: {
            // Phase 15 AG5: deterministisches Replay — Debayer mit denselben
            // Parametern wie im Live-Betrieb (kein Dirty-Flag, Kernprinzip 12).
            const auto algos = Debayer::algorithms();
            const Debayer::Algorithm algo = algos.value(debayerAlgoIndex, Debayer::Algorithm::RCD);
            return Debayer::apply(img, algo, debayerPattern);
        }
        }
        return img;
    }

    // Anzeige-Text für das Historie-Menü (Funktionen → Historie).
    QString description() const
    {
        switch (type) {
        case Type::MtfStretch: {
            QString channels;
            if (channelMask & MtfStretch::kChannelR)
                channels += QStringLiteral("R");
            if (channelMask & MtfStretch::kChannelG)
                channels += QStringLiteral("G");
            if (channelMask & MtfStretch::kChannelB)
                channels += QStringLiteral("B");
            return QCoreApplication::translate(
                "Manipulation", "MTF-Streckung (s=%1, m=%2, h=%3, Kanäle %4)")
                .arg(params.s, 0, 'f', 6)
                .arg(params.m, 0, 'f', 6)
                .arg(params.h, 0, 'f', 6)
                .arg(channels);
        }
        case Type::Autostretch: {
            // Parameter lesbar mit aufnehmen (User-Entscheid 2026-12-27):
            // verkettet: ein Satz (s/m/h); ungerettet: mono + R/G/B.
            const auto fmt = [](const MtfStretch::Parameters &p) {
                return QStringLiteral("s=%1, m=%2, h=%3")
                    .arg(p.s, 0, 'f', 6)
                    .arg(p.m, 0, 'f', 6)
                    .arg(p.h, 0, 'f', 6);
            };
            if (autostretchLinked)
                return QCoreApplication::translate("Manipulation", "Autostretch verknüpft (%1)")
                    .arg(fmt(autoParams.mono));
            return QCoreApplication::translate(
                       "Manipulation", "Autostretch ungekoppelt (mono %1; R %2; G %3; B %4)")
                .arg(fmt(autoParams.mono), fmt(autoParams.r), fmt(autoParams.g), fmt(autoParams.b));
        }
        case Type::Debayer: {
            // Phase 15 AG5: Debayer-Eintrag in der Historie (keine Manipulation).
            const auto algos = Debayer::algorithms();
            const QString algoName = Debayer::algorithmName(algos.value(debayerAlgoIndex, Debayer::Algorithm::RCD));
            QString patStr;
            switch (debayerPattern) {
            case BayerPattern::RGGB: patStr = QStringLiteral("RGGB"); break;
            case BayerPattern::BGGR: patStr = QStringLiteral("BGGR"); break;
            case BayerPattern::GBRG: patStr = QStringLiteral("GBRG"); break;
            case BayerPattern::GRBG: patStr = QStringLiteral("GRBG"); break;
            default: patStr = QStringLiteral("?"); break;
            }
            return QCoreApplication::translate("Manipulation", "Debayer (%1, %2)")
                .arg(algoName, patStr);
        }
        }
        return QStringLiteral("?");
    }
};

// Phase 11 AG1: von ImageDocument abgeleitete Klasse — hält das Originalbild
// (eingelesene Datei) plus die chronologische Liste der Manipulationen
// (mission.md Kernprinzip 7). Das bearbeitete Bild in m_current muss durch
// Anwendung der History auf das Original deterministisch erzeugbar sein.
class OriginalDocument : public ImageDocument
{
public:
    using ImageDocument::ImageDocument;

    void append(const Manipulation &m) { m_history.append(m); }
    const QList<Manipulation> &history() const { return m_history; }
    void clearHistory() { m_history.clear(); }
    // History auf count Einträge kürzen (jüngere Einträge löschen).
    void truncateHistory(int count)
    {
        while (m_history.size() > count)
            m_history.removeLast();
    }

    // Deterministisches Replay: Originalbild + History sequentiell anwenden.
    QImage replay() const
    {
        QImage img = image();
        for (const Manipulation &m : m_history)
            img = m.apply(img);
        return img;
    }

private:
    QList<Manipulation> m_history;
};
