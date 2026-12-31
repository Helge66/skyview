// Phase 11 (Manipulationshistorie): Unit-Tests für OriginalDocument/Manipulation
// (History anlegen/kürzen/löschen, deterministisches Replay) und MainWindow-Integration
// (History-Eintrag bei „Anwenden", kein Eintrag bei Autostretch, Löschen beim Laden).
#include <QtTest>

#include "MainWindow.h"
#include "MtfStretch.h"
#include "OriginalDocument.h"
#include "StretchDialog.h"

static QString testData(const QString &name)
{
    const QString viaFind = QFINDTESTDATA(QStringLiteral("../testdata/") + name);
    return !viaFind.isEmpty() ? viaFind : QStringLiteral("testdata/") + name;
}

class TestHistory : public QObject
{
    Q_OBJECT

private slots:
    void historyAppendTruncateClear();
    void replayIsDeterministicWithMtf();
    void replayEmptyHistoryIsOriginal();
    void mainWindowRecordsApplyButNotAutostretch();
    void mainWindowRecordsAutostretchWhenAppliedOnStretchedImage();
    void autostretchEntryReplaysDeterministic();
    void autostretchOffRestoresLastHistoryState();
    void mainWindowClearsHistoryOnNewFile();
};

void TestHistory::historyAppendTruncateClear()
{
    OriginalDocument doc(QImage(4, 4, QImage::Format_RGBX64), {}, QStringLiteral("/tmp/x.fit"),
                         QStringLiteral("fit"));
    QCOMPARE(doc.history().size(), 0);
    const Manipulation m{Manipulation::Type::MtfStretch, {0.1, 0.4, 0.9}, MtfStretch::kChannelAll};
    doc.append(m);
    doc.append(m);
    QCOMPARE(doc.history().size(), 2);
    doc.truncateHistory(1);
    QCOMPARE(doc.history().size(), 1);
    doc.clearHistory();
    QCOMPARE(doc.history().size(), 0);
}

void TestHistory::replayIsDeterministicWithMtf()
{
    // Deterministisches Replay: Original + History == sequentielles applyToImage
    // (dieselbe Quantisierung pro Schritt wie im Live-Pfad).
    QImage img(8, 8, QImage::Format_RGBX64);
    img.fill(Qt::black);
    // RGBX64 direkt füllen:
    for (int y = 0; y < 8; ++y) {
        auto *line = reinterpret_cast<quint16 *>(img.scanLine(y));
        for (int x = 0; x < 8; ++x) {
            line[x * 4 + 0] = quint16(x * 8000);
            line[x * 4 + 1] = quint16(y * 8000);
            line[x * 4 + 2] = quint16((x + y) * 4000);
            line[x * 4 + 3] = 65535;
        }
    }
    OriginalDocument doc(img, {}, QStringLiteral("/tmp/x.fit"), QStringLiteral("fit"));
    const Manipulation m1{Manipulation::Type::MtfStretch, {0.1, 0.3, 0.9}, MtfStretch::kChannelAll};
    const Manipulation m2{Manipulation::Type::MtfStretch, {0.0, 0.6, 1.0}, MtfStretch::kChannelR};
    doc.append(m1);
    doc.append(m2);

    // Referenz: Live-Pfad (sequentielles applyToImage)
    const QImage ref = MtfStretch::applyToImage(MtfStretch::applyToImage(img, m1.params, m1.channelMask),
                                                 m2.params, m2.channelMask);
    const QImage rep = doc.replay();
    QCOMPARE(rep, ref); // pixelgleich
    QCOMPARE(rep.format(), QImage::Format_RGBX64);

    // Truncation: Replay bis Stand 1 == nur m1
    doc.truncateHistory(1);
    QCOMPARE(doc.replay(), MtfStretch::applyToImage(img, m1.params, m1.channelMask));
}

void TestHistory::replayEmptyHistoryIsOriginal()
{
    QImage img(4, 4, QImage::Format_RGBX64);
    img.fill(QColor(100, 150, 200).rgb());
    OriginalDocument doc(img, {}, QStringLiteral("/tmp/x.fit"), QStringLiteral("fit"));
    QCOMPARE(doc.replay(), img); // leere History -> Original
}

void TestHistory::mainWindowRecordsApplyButNotAutostretch()
{
    MainWindow w;
    QVERIFY(w.openFile(testData(QStringLiteral("streched-rgb-8i.bmp"))));
    QCOMPARE(w.historyCount(), 0); // neues Bild -> History leer

    // Autostretch: keine Manipulation -> kein History-Eintrag (Kernprinzip 2)
    w.setAutoStretch(true, false);
    QCOMPARE(w.historyCount(), 0);
    QVERIFY(!w.document()->isDirty());
    w.setAutoStretch(false, false);
    QCOMPARE(w.historyCount(), 0);

    // MTF-Sitzung: „Anwenden" hängt genau einen History-Eintrag an,
    // m_current bleibt bis OK unverändert (nicht dirty).
    w.openStretchDialog();
    const MtfStretch::Parameters p{0.1, 0.4, 0.9};
    w.applyIterativeStretch(p, MtfStretch::kChannelAll);
    QCOMPARE(w.historyCount(), 1);
    QVERIFY(!w.document()->isDirty()); // Vorschau/Anwenden ohne OK: noch nicht dirty
}

void TestHistory::mainWindowRecordsAutostretchWhenAppliedOnStretchedImage()
{
    // User-Entscheid 2026-12-27: Autostretch allein -> kein History-Eintrag;
    // wird bei aktivem Autostretch eine Transformation angewendet, landet Autostretch
    // als erster Eintrag VOR dem MTF-Eintrag in der History.
    MainWindow w;
    QVERIFY(w.openFile(testData(QStringLiteral("streched-rgb-8i.bmp"))));
    w.setAutoStretch(true, false);
    QCOMPARE(w.historyCount(), 0); // Autostretch allein: nicht in History (Kernprinzip 2)
    w.openStretchDialog();
    w.applyIterativeStretch({0.1, 0.4, 0.9}, MtfStretch::kChannelAll);
    QCOMPARE(w.historyCount(), 2);
    QCOMPARE(w.historyEntryAt(0).type, Manipulation::Type::Autostretch);
    QCOMPARE(w.historyEntryAt(1).type, Manipulation::Type::MtfStretch);
}

void TestHistory::autostretchEntryReplaysDeterministic()
{
    // Autostretch-History-Eintrag repliziert exakt den Live-Pfad (ungekoppelt, pro Kanal).
    QImage img(4, 4, QImage::Format_RGBX64);
    img.fill(Qt::black);
    for (int y = 0; y < 4; ++y) {
        auto *line = reinterpret_cast<quint16 *>(img.scanLine(y));
        for (int x = 0; x < 4; ++x) {
            line[x * 4 + 0] = quint16(x * 16000);
            line[x * 4 + 1] = quint16(y * 16000);
            line[x * 4 + 2] = quint16(30000);
            line[x * 4 + 3] = 65535;
        }
    }
    OriginalDocument doc(img, {}, QStringLiteral("/tmp/x.fit"), QStringLiteral("fit"));
    Manipulation as;
    as.type = Manipulation::Type::Autostretch;
    as.autostretchLinked = false;
    as.autoParams.mono = as.autoParams.r = {0.1, 0.3, 0.9};
    as.autoParams.g = {0.2, 0.5, 1.0};
    as.autoParams.b = {0.0, 0.4, 0.8};
    doc.append(as);

    // Referenz: Live-Pfad (ungekoppelt, Kanal für Kanal)
    QImage ref = MtfStretch::applyToImage(img, as.autoParams.r, MtfStretch::kChannelR);
    ref = MtfStretch::applyToImage(ref, as.autoParams.g, MtfStretch::kChannelG);
    ref = MtfStretch::applyToImage(ref, as.autoParams.b, MtfStretch::kChannelB);
    QCOMPARE(doc.replay(), ref);
}

void TestHistory::autostretchOffRestoresLastHistoryState()
{
    // Phase 11: Autostretch aus -> letzter History-Stand (Replay), nicht rohes Original.
    MainWindow w;
    QVERIFY(w.openFile(testData(QStringLiteral("streched-rgb-8i.bmp"))));
    w.openStretchDialog();
    w.applyIterativeStretch({0.1, 0.4, 0.9}, MtfStretch::kChannelAll);
    StretchDialog *dlg = w.findChild<StretchDialog *>();
    QVERIFY(dlg != nullptr);
    dlg->accept(); // OK: m_current = Replay(Original + History)
    QVERIFY(w.document()->isDirty());
    const QImage withMtf = w.document()->image();

    w.setAutoStretch(true, false); // Autostretch an: Autostretch des Originals
    QVERIFY(w.document()->image() != withMtf);
    w.setAutoStretch(false, false); // Autostretch aus: letzter History-Stand
    QCOMPARE(w.document()->image(), withMtf);
}

void TestHistory::mainWindowClearsHistoryOnNewFile()
{
    MainWindow w;
    QVERIFY(w.openFile(testData(QStringLiteral("streched-rgb-8i.bmp"))));
    w.openStretchDialog();
    w.applyIterativeStretch({0.1, 0.4, 0.9}, MtfStretch::kChannelAll);
    QCOMPARE(w.historyCount(), 1);
    // neues Bild laden -> Historie gelöscht (Kernprinzip 7)
    QVERIFY(w.openFile(testData(QStringLiteral("linear-rgb-16i.tiff"))));
    QCOMPARE(w.historyCount(), 0);
}

QTEST_MAIN(TestHistory)
#include "tst_history.moc"
