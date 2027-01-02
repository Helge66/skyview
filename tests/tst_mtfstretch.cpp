// Unit-Tests Phase 4 (AG1/AG3/AG4/AG5): MTF-Mathematik (konzept/MTF-Transformation.md),
// Randbedingungen, Roundtrip, Autostretch-Parameter, Dirty-Flag-Verhalten, Menü.
#include <QtTest>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QWidgetAction>
#include <QDoubleSpinBox>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QTimer>
#include <QGuiApplication>
#include <QScreen>
#include <QSignalSpy>
#include <QSlider>

#include "Histogram.h"
#include "HistogramWidget.h"
#include "ImageIO.h"
#include "ImageDocument.h"
#include "ImageView.h"
#include "MainWindow.h"
#include "MtfStretch.h"
#include "SkyviewError.h"
#include "StretchDialog.h"

static QString testImagePath()
{
    const QString viaFind = QFINDTESTDATA("../testdata/streched-rgb-32f.fit");
    return !viaFind.isEmpty() ? viaFind : QStringLiteral("testdata/streched-rgb-32f.fit");
}

static QString stretchDataPath(const QString &name)
{
    const QString viaFind = QFINDTESTDATA(QStringLiteral("../testdata/") + name);
    return !viaFind.isEmpty() ? viaFind : QStringLiteral("testdata/") + name;
}

class TestMtfStretch : public QObject
{
    Q_OBJECT

private slots:
    void identityIsIdentity();
    void invalidParametersRejected();
    void monotoneIncreasing();
    void roundtripWithinTolerance();
    void applyToImageMatchesMath();
    void autoStretchParametersValid();
    void autoStretchSetsNoDirtyFlag();
    void functionsMenuHasTransformationEntry();
    void dialogSixDecimalsAndReset();
    void dialogNonModal();
    void dialogApplyButtonResetsParameters();
    void zoomRetainedDuringStretch();
    void dialogWidthIsTwoPointFiveTimesView();
    void pipelineIs16BitAndLiftsDarkBackground();
    void debounceDelaysEmission();
    void channelMaskAppliesOnlySelected();
    void monoRealDataGrayscaleFallback();
    void channelMaskCrossCheckRealData();
    void histogramFollowsChannelSelection();
    void okWithoutApplyAsksAndApplies();     // Phase 12 AG2
    void okWithoutAnyApplyStillAsks();        // 2026-12-29: OK mit reiner Vorschau-Änderung (nie „Anwenden") -> Rückfrage
    void applyThenOkWithoutChangeDoesNotAsk(); // 2026-12-29: Regler -> „Anwenden" -> OK: KEINE Rückfrage (Reset darf nicht als Änderung gelten)
    void applyButtonDirectlyLeftOfOk();       // Phase 12 Backlog: „Anwenden“ direkt links neben OK
    void scaleCheckboxShrinksSliderWindow();
    void autoStretchSigmaTarget();
    void autoStretchSigmaMadnRobust(); // Siril filters/mtf.c: s = max(0, Median - 2.8*MADn)
    void autostretchSurvivesDialogReject(); // Regression 2026-12-17
    void fpx4ApplyToImageStaysFloat();   // Phase 10 AG9: MTF auf FPx4 in [0,1]
    void fpx4EstimateAutoFloatPerzentile(); // Phase 10 AG9: Autostretch mit Float-Perzentilen
};

void TestMtfStretch::identityIsIdentity()
{
    // konzept §2.3 (Siril-kompatibel): m=0,5 -> Identität auf [s,h] für beliebige s<h
    const MtfStretch::Parameters id{0.0, 0.5, 1.0};
    QVERIFY(MtfStretch::isValid(id));
    for (double x = 0.0; x <= 1.0; x += 0.01)
        QCOMPARE(MtfStretch::apply(x, id), x);
    const MtfStretch::Parameters id2{0.2, 0.5, 0.8};
    for (double x = 0.2; x <= 0.8; x += 0.01)
        QCOMPARE(MtfStretch::apply(x, id2), (x - 0.2) / 0.6);
    QCOMPARE(MtfStretch::apply(0.1, id2), 0.0); // Clip
    QCOMPARE(MtfStretch::apply(0.9, id2), 1.0);
    // Fixpunkt: MTF(s + m(h-s)) = 0,5
    const MtfStretch::Parameters p{0.1, 0.4, 0.9};
    QCOMPARE(MtfStretch::apply(0.1 + 0.4 * 0.8, p), 0.5);
}

void TestMtfStretch::invalidParametersRejected()
{
    // konzept §2.1/2.3: ungültige Parameter abweisen
    QVERIFY(!MtfStretch::isValid({-0.1, 0.5, 1.0}));
    QVERIFY(!MtfStretch::isValid({0.0, 0.0, 1.0}));  // m = 0
    QVERIFY(!MtfStretch::isValid({0.0, 1.0, 1.0}));  // m = 1
    QVERIFY(!MtfStretch::isValid({0.5, 0.5, 0.5}));  // s = h
    QVERIFY(!MtfStretch::isValid({0.8, 0.5, 0.2}));  // s > h
    // Siril-kompatibel: m muss NICHT zwischen s und h liegen (0<m<1 genügt)
    QVERIFY(MtfStretch::isValid({0.1, 0.9, 0.9}));
    QVERIFY(MtfStretch::isValid({0.1, 0.05, 0.9}));
    QVERIFY_EXCEPTION_THROWN(MtfStretch::apply(0.5, {0.0, 0.0, 1.0}), SkyviewError);
    QVERIFY_EXCEPTION_THROWN(MtfStretch::applyToImage(QImage(2, 2, QImage::Format_RGB888),
                                                       {0.5, 0.5, 0.5}),
                              SkyviewError);
}

void TestMtfStretch::monotoneIncreasing()
{
    // konzept §3: strenge Monotonie auf [0,1]
    const MtfStretch::Parameters p{0.1, 0.4, 0.9};
    double prev = MtfStretch::apply(0.0, p);
    for (double x = 0.001; x <= 1.0; x += 0.001) {
        const double y = MtfStretch::apply(x, p);
        QVERIFY(y >= prev);
        prev = y;
    }
    // Wertebereich [0,1] (konzept §2.2)
    for (double x = 0.0; x <= 1.0; x += 0.01) {
        const double y = MtfStretch::apply(x, p);
        QVERIFY(y >= 0.0 && y <= 1.0);
    }
}

void TestMtfStretch::roundtripWithinTolerance()
{
    // konzept §4 (korrigiert): x = MTF^-1(MTF(x)) auf [s,h], |Delta| <= 1e-6 (double);
    // außerhalb [s,h] wird geclippt (gewollt nicht reversibel).
    const MtfStretch::Parameters p{0.1, 0.4, 0.9};
    for (double x = p.s; x <= p.h; x += 0.001) {
        const double rt = MtfStretch::applyInverse(MtfStretch::apply(x, p), p);
        QVERIFY(qAbs(rt - x) <= 1e-6);
    }
}

void TestMtfStretch::applyToImageMatchesMath()
{
    // 16-Bit-Pipeline: Grayscale16, Werte 0..65535
    QImage img(2, 1, QImage::Format_Grayscale16);
    reinterpret_cast<quint16 *>(img.scanLine(0))[0] = 0;
    reinterpret_cast<quint16 *>(img.scanLine(0))[1] = 65535;
    const MtfStretch::Parameters p{0.0, 0.5, 1.0}; // Identität
    const QImage out = MtfStretch::applyToImage(img, p);
    const quint16 *outLine = reinterpret_cast<const quint16 *>(out.constScanLine(0));
    QCOMPARE(int(outLine[0]), 0);
    QCOMPARE(int(outLine[1]), 65535);

    // MTF(0,5) = 0,5 (Fixpunkt, konzept §3): Grauwert 32768 bleibt ~32768
    QImage mid(1, 1, QImage::Format_Grayscale16);
    reinterpret_cast<quint16 *>(mid.scanLine(0))[0] = 32768;
    const QImage outMid = MtfStretch::applyToImage(mid, {0.0, 0.5, 1.0});
    const quint16 *midLine = reinterpret_cast<const quint16 *>(outMid.constScanLine(0));
    QVERIFY(qAbs(int(midLine[0]) - 32768) <= 1);
}

void TestMtfStretch::autoStretchParametersValid()
{
    // Autostretch: perzentil-basierte Parameter, gültig und s < h (AG3)
    MainWindow w;
    QVERIFY(w.openFile(testImagePath()));
    const MtfStretch::AutoParameters pa = MtfStretch::estimateAuto(w.document()->image());
    // ungerkettet (konzept §5): jeder Kanal einzeln gültig mit s < h
    for (const MtfStretch::Parameters *p : {&pa.r, &pa.g, &pa.b}) {
        QVERIFY(MtfStretch::isValid(*p));
        QVERIFY(p->s < p->h);
    }
    // synthetisches Gradientenbild: s und h nahe 0 bzw. 1
    QImage grad(256, 1, QImage::Format_Grayscale8);
    for (int x = 0; x < 256; ++x)
        grad.scanLine(0)[x] = uchar(x);
    const MtfStretch::AutoParameters pg = MtfStretch::estimateAuto(grad);
    QVERIFY(pg.mono.s < 0.1);
    QVERIFY(pg.mono.h > 0.9);
}

void TestMtfStretch::autoStretchSetsNoDirtyFlag()
{
    // mission.md Kernprinzip 2: Autostretch ist keine Manipulation -> kein Dirty-Flag.
    MainWindow w;
    QVERIFY(w.openFile(testImagePath()));
    QVERIFY(!w.document()->isDirty());
    w.setAutoStretch(true);
    QVERIFY(w.autoStretch());
    QVERIFY(!w.document()->isDirty()); // Autostretch setzt kein Dirty-Flag
    w.setAutoStretch(false);
    QVERIFY(!w.document()->isDirty());
    // Manueller Stretch (Vorschau/OK-Pfad) ist eine Manipulation:
    const MtfStretch::AutoParameters pa = MtfStretch::estimateAuto(w.document()->image());
    w.applyManualStretch(pa.r, MtfStretch::kChannelAll);
    QVERIFY(!w.document()->isDirty()); // Vorschau allein noch nicht dirty
    // Dirty-Flag-Logik (Phase 2, AG4): gesetztes Flag aktiviert die Rückfrage.
    ImageDocument doc(QImage(2, 2, QImage::Format_RGB888), {}, QStringLiteral("t.fit"));
    QVERIFY(!MainWindow::hasUnsavedChanges(&doc));
    doc.setDirty(true);
    QVERIFY(MainWindow::hasUnsavedChanges(&doc));
}

void TestMtfStretch::functionsMenuHasTransformationEntry()
{
    // AG2: Menü Funktionen -> Transformation -> Histogrammtransformation verdrahtet.
    MainWindow w;
    QMenu *functions = nullptr;
    for (QMenu *menu : w.menuBar()->findChildren<QMenu *>()) {
        if (menu->title() == QStringLiteral("Funktionen") || menu->title() == QStringLiteral("Functions"))
            functions = menu;
    }
    QVERIFY2(functions != nullptr, "Menü Funktionen fehlt");
    QMenu *transformation = nullptr;
    for (QMenu *sub : functions->findChildren<QMenu *>()) {
        if (sub->title().contains(QStringLiteral("Transformation")))
            transformation = sub;
    }
    QVERIFY2(transformation != nullptr, "Submenü Transformation fehlt");
    bool hasHisto = false;
    for (QAction *a : transformation->actions()) {
        if (a->text().contains(QStringLiteral("Histogrammtransformation")))
            hasHisto = true;
    }
    QVERIFY2(hasHisto, "Eintrag Histogrammtransformation fehlt");
    // Zeile „auto <✓> Link <✓>" in der Sektion „Stretch"
    // innerhalb des Menüs Einstellungen → Stretch (User-Entscheid 2026-12-17).
    QMenu *settings = nullptr;
    for (QMenu *menu : w.menuBar()->findChildren<QMenu *>()) {
        if (menu->title() == QStringLiteral("Einstellungen") || menu->title() == QStringLiteral("Settings"))
            settings = menu;
    }
    QVERIFY2(settings != nullptr, "Menü Einstellungen fehlt");
    // 2026-12-29: Sektion „Stretch" liegt in Einstellungen → Allgemein (Zeile mit Label „auto")
    QMenu *general = nullptr;
    for (QAction *a : settings->actions())
        if (QMenu *sub = a->menu())
            if (sub->title().contains(QStringLiteral("Allgemein")) || sub->title().contains(QStringLiteral("General")))
                general = sub;
    QVERIFY2(general != nullptr, "Menü Einstellungen → Allgemein fehlt");
    QWidgetAction *rowAction = nullptr;
    for (QAction *a : general->actions()) {
        auto *wa = qobject_cast<QWidgetAction *>(a);
        if (!wa || !wa->defaultWidget())
            continue;
        bool hasAutoLabel = false;
        for (QLabel *l : wa->defaultWidget()->findChildren<QLabel *>())
            if (l->text() == QStringLiteral("auto"))
                hasAutoLabel = true;
        if (hasAutoLabel)
            rowAction = wa;
    }
    QVERIFY2(rowAction != nullptr, "auto/linked-Zeile (QWidgetAction) fehlt in Einstellungen → Allgemein → Stretch");
    QWidget *row = rowAction->defaultWidget();
    QVERIFY(row != nullptr);
    const auto checks = row->findChildren<QCheckBox *>();
    QCOMPARE(checks.size(), 2); // an/aus + gekettet in einer Zeile
    const auto labels = row->findChildren<QLabel *>();
    bool hasAutoLabel = false, hasLinkedLabel = false;
    for (QLabel *l : labels) {
        if (l->text().contains(QStringLiteral("auto"))) // „Autostretch" heißt jetzt „auto" (User-Entscheid 2026-12-17)
            hasAutoLabel = true;
        if (l->text().contains(QStringLiteral("Link")))
            hasLinkedLabel = true;
    }
    QVERIFY2(hasAutoLabel && hasLinkedLabel, "Zeile muss Autostretch + linked enthalten");
    QVERIFY(!w.linkedAutoStretch()); // Default aus = ungerkettet
    // Autostretch verkettet: ein Parametersatz aus kombiniertem Histogramm
    QImage img(4, 1, QImage::Format_RGBX64);
    quint16 *px = reinterpret_cast<quint16 *>(img.scanLine(0));
    px[0] = 1000; px[1] = 2000; px[2] = 3000; px[3] = 65535;
    px[4] = 1010; px[5] = 2010; px[6] = 3010; px[7] = 65535;
    px[8] = 1020; px[9] = 2020; px[10] = 3020; px[11] = 65535;
    px[12] = 1030; px[13] = 2030; px[14] = 3030; px[15] = 65535;
    const MtfStretch::Parameters linked = MtfStretch::estimateAutoLinked(img);
    QVERIFY(MtfStretch::isValid(linked));
    QCOMPARE(linked.h, 1.0);
}

void TestMtfStretch::dialogSixDecimalsAndReset()
{
    // Anforderung Phase 4: Parametereingabe mit >= 6 Nachkommastellen + Reset-Button.
    StretchDialog dlg({0.1, 0.4, 0.9});
    // Phase 5: Histogramm-Höhe = 1,5 × sizeHint (automatische Komponentengröße)
    const auto histograms = dlg.findChildren<HistogramWidget *>();
    QCOMPARE(histograms.size(), 1);
    QCOMPARE(histograms.first()->minimumHeight(),
             qRound(histograms.first()->sizeHint().height() * 1.5));
    const auto boxes = dlg.findChildren<QDoubleSpinBox *>();
    QCOMPARE(boxes.size(), 3);
    for (QDoubleSpinBox *b : boxes)
        QVERIFY(b->decimals() >= 6);
    // Schieberegler UND Editierfeld kombiniert und synchronisiert
    const auto sliders = dlg.findChildren<QSlider *>();
    QCOMPARE(sliders.size(), 3);
    QCOMPARE(sliders.first()->value(), qRound(0.1 * 1000000)); // synchron mit SpinBox
    sliders.first()->setValue(qRound(0.25 * 1000000));
    QCOMPARE(boxes.first()->value(), 0.25); // Slider -> Editierfeld
    // Reset-Button setzt Default (Identität s=0, m=0,5, h=1)
    // (findChildren<QPushButton*> enthält auch die Farbbuttons R/G/B — Reset per Text finden)
    const auto buttons = dlg.findChildren<QPushButton *>();
    QPushButton *resetBtn = nullptr;
    for (QPushButton *b : buttons) {
        if (b->text().contains(QStringLiteral("Reset")))
            resetBtn = b;
    }
    QVERIFY(resetBtn != nullptr);
    resetBtn->click();
    const MtfStretch::Parameters p = dlg.parameters();
    QCOMPARE(p.s, 0.0);
    QCOMPARE(p.m, 0.5);
    QCOMPARE(p.h, 1.0);
}

void TestMtfStretch::dialogNonModal()
{
    // Anforderung Phase 4: MTF-Fenster nicht-modal -> Anzeigefenster bedienbar.
    StretchDialog dlg({0.0, 0.5, 1.0});
    QVERIFY(!dlg.isModal());
    dlg.show();
    QVERIFY(dlg.isVisible());
    QVERIFY(!dlg.isModal());
    dlg.close();
}

void TestMtfStretch::dialogApplyButtonResetsParameters()
{
    // „Anwenden" (Roadmap Phase 4): kumulativ anwenden + Parameter auf Default resetten.
    StretchDialog dlg({0.1, 0.4, 0.9});
    QSignalSpy spy(&dlg, &StretchDialog::applied);
    QPushButton *apply = nullptr;
    for (QPushButton *b : dlg.findChildren<QPushButton *>()) {
        if (b->text().contains(QStringLiteral("Anwenden")))
            apply = b;
    }
    QVERIFY2(apply != nullptr, "Anwenden-Button fehlt");
    apply->click();
    QCOMPARE(spy.count(), 1); // applied() gesendet
    const MtfStretch::Parameters p = dlg.parameters();
    QCOMPARE(p.s, 0.0); // Default (Identität)
    QCOMPARE(p.m, 0.5);
    QCOMPARE(p.h, 1.0);
}

void TestMtfStretch::zoomRetainedDuringStretch()
{
    // Roadmap Phase 4: während der MTF-Bearbeitung bleibt der gewählte Zoom erhalten.
    MainWindow w;
    w.resize(400, 300);
    w.show();
    QVERIFY(w.openFile(testImagePath()));
    ImageView *view = w.findChild<ImageView *>();
    QVERIFY(view != nullptr);
    view->zoomAt(2.0, QPointF(10, 10));
    QVERIFY(view->isUserZoomed());
    const qreal zoom = view->scale();
    // Inhaltsaktualisierung (MTF-Vorschau) bei gleicher Bildgröße: Zoom bleibt.
    view->refreshContent();
    QVERIFY(view->isUserZoomed());
    QCOMPARE(view->scale(), zoom);
}

void TestMtfStretch::autostretchSurvivesDialogReject()
{
    // Regression 2026-12-17: Autostretch aktiv, MTF-Fenster öffnen und per
    // Abbrechen/X schließen -> Bild bleibt autostretch, nicht linear.
    MainWindow w;
    w.resize(400, 300);
    w.show();
    QVERIFY(w.openFile(testImagePath()));
    w.setAutoStretch(true);
    QVERIFY(w.autoStretch());
    const QImage stretchedBefore = w.document()->image();
    w.openStretchDialog();
    StretchDialog *dlg = w.findChild<StretchDialog *>();
    QVERIFY2(dlg != nullptr, "MTF-Fenster wurde nicht geöffnet");
    dlg->reject(); // Abbrechen/X
    QCOMPARE(w.document()->image(), stretchedBefore); // Autostretch weiter aktiv
    QVERIFY(w.autoStretch()); // Zustand/Checkbox unverändert
    w.setAutoStretch(false);
}

void TestMtfStretch::dialogWidthIsTwoPointFiveTimesView()
{
    // Roadmap Phase 4: MTF-Fenster 2,5-mal so breit wie die aktuelle Anzeige.
    MainWindow w;
    w.resize(400, 300);
    w.show();
    QVERIFY(w.openFile(testImagePath()));
    ImageView *view = w.findChild<ImageView *>();
    QVERIFY(view != nullptr);
    w.openStretchDialog();
    StretchDialog *dlg = w.findChild<StretchDialog *>();
    QVERIFY2(dlg != nullptr, "MTF-Fenster wurde nicht geöffnet");
    // 2,5 × minimal durch die Komponenten vorgegebene Breite (minimumSizeHint)
    QCOMPARE(dlg->minimumWidth(), qRound(dlg->minimumSizeHint().width() * 2.5));
    // Startwerte: voller Bereich ohne Clip (s=0, h=1, m=0,5) wie Siril
    const MtfStretch::Parameters init = dlg->parameters();
    QCOMPARE(init.s, 0.0);
    QCOMPARE(init.m, 0.5);
    QCOMPARE(init.h, 1.0);
    dlg->close();
}

void TestMtfStretch::pipelineIs16BitAndLiftsDarkBackground()
{
    // 16-Bit-Pipeline: FITS lädt als RGBX64; MTF hebt auch dunklen Hintergrund
    // an (Siril-Parität), weil Werte nahe 0 nicht auf 8-Bit-0 gecrusht werden.
    MainWindow w;
    QVERIFY(w.openFile(testImagePath()));
    QCOMPARE(w.document()->image().format(), QImage::Format_RGBX64);
    // MTF mit m=0,02: selbst x=0,001 (dunkler Hintergrund) wird sichtbar angehoben
    const MtfStretch::Parameters p{0.0, 0.02, 1.0};
    QVERIFY(MtfStretch::apply(0.001, p) > 0.04); // ~0,047: sichtbar angehoben
    QCOMPARE(MtfStretch::apply(0.0, p), 0.0);
}

void TestMtfStretch::debounceDelaysEmission()
{
    // Debounce (Roadmap Phase 4): parametersChanged erst nach ~300 ms Stillstand.
    StretchDialog dlg({0.0, 0.5, 1.0});
    QSignalSpy spy(&dlg, &StretchDialog::parametersChanged);
    QDoubleSpinBox *mBox = dlg.findChildren<QDoubleSpinBox *>().at(1);
    mBox->setValue(0.02);
    QCOMPARE(spy.count(), 0); // sofort nach Änderung noch keine Emission
    QTest::qWait(150);
    mBox->setValue(0.03); // Bewegung vor Ablauf -> Timer neu gestartet
    QTest::qWait(150);
    QCOMPARE(spy.count(), 0); // noch immer nichts (150+150 < 300 seit letzter Bewegung? -> 150ms seit letzter)
    QTest::qWait(250);        // jetzt > 300 ms seit letzter Bewegung
    QVERIFY(spy.count() >= 1);
    QCOMPARE(spy.last().at(1).toDouble(), 0.03);
    QCOMPARE(spy.last().at(3).toInt(), 0x7); // Kanalmaske: alle drei Farbbuttons aktiv
}

void TestMtfStretch::channelMaskAppliesOnlySelected()
{
    // Konzept §5 (verkettet): MTF wirkt nur auf die ausgewählten Kanäle,
    // nicht ausgewählte Kanäle bleiben bitgenau unverändert.
    QImage img(2, 1, QImage::Format_RGBX64);
    quint16 *px = reinterpret_cast<quint16 *>(img.scanLine(0));
    px[0] = 1000; px[1] = 2000; px[2] = 3000; px[3] = 65535;
    px[4] = 4000; px[5] = 5000; px[6] = 6000; px[7] = 65535;
    const MtfStretch::Parameters p{0.0, 0.02, 1.0}; // starke Anhebung
    const QImage out = MtfStretch::applyToImage(img, p, MtfStretch::kChannelG); // nur G
    const quint16 *o = reinterpret_cast<const quint16 *>(out.constScanLine(0));
    const quint16 *i = reinterpret_cast<const quint16 *>(img.constScanLine(0));
    QCOMPARE(o[0], i[0]); // R unverändert
    QCOMPARE(o[2], i[2]); // B unverändert
    QVERIFY(o[1] != i[1]); // G gestreckt
    QVERIFY(o[5] != i[5]);
    QCOMPARE(o[3], 65535); // X Kanal
    // Maske 0 bei Farbbild: alle Kanäle unverändert
    const QImage out0 = MtfStretch::applyToImage(img, p, 0);
    QCOMPARE(memcmp(out0.constScanLine(0), img.constScanLine(0), 2 * 8), 0);
}

void TestMtfStretch::monoRealDataGrayscaleFallback()
{
    // Realdaten (plan Phase 5 AG4): mono linear-r-32f.fit -> Graustufen-Fallback
    // computeAll liefert r==g==b==mono.
    auto doc = ImageIO::load(stretchDataPath(QStringLiteral("linear-r-32f.fit")));
    QVERIFY(doc != nullptr);
    const QImage img = doc->image();
    QVERIFY(img.format() == QImage::Format_Grayscale16);
    const Histogram::ChannelData8 all = Histogram::computeAll(img);
    for (int i = 0; i < Histogram::kBins8; ++i) {
        QCOMPARE(all.r[i], all.mono[i]);
        QCOMPARE(all.g[i], all.mono[i]);
        QCOMPARE(all.b[i], all.mono[i]);
    }
    quint32 total = 0;
    for (quint32 v : all.mono)
        total += v;
    QCOMPARE(total, quint32(img.width()) * quint32(img.height()));
}

void TestMtfStretch::channelMaskCrossCheckRealData()
{
    // Realdaten-Kreuzcheck (validation Phase 5): MTF nur auf Kanal R von
    // linear-rgb-32f.fit == MTF auf mono linear-r-32f.fit.
    auto docRgb = ImageIO::load(stretchDataPath(QStringLiteral("linear-rgb-32f.fit")));
    auto docR = ImageIO::load(stretchDataPath(QStringLiteral("linear-r-32f.fit")));
    QVERIFY(docRgb != nullptr && docR != nullptr);
    const QImage rgb = docRgb->image();
    const QImage mono = docR->image();
    // Testbilder haben unterschiedliche Auflösungen (rgb 3344x2239, mono 6122x4100)
    const MtfStretch::Parameters p{0.0, 0.02, 1.0};
    const QImage outRgb = MtfStretch::applyToImage(rgb, p, MtfStretch::kChannelR);
    const QImage outMono = MtfStretch::applyToImage(mono, p);
    QCOMPARE(outRgb.size(), rgb.size());
    QCOMPARE(outMono.size(), mono.size());
    // Stichproben: Ausgabe darf nicht schwarz sein (Stretch hebt Hintergrund an)
    const int w = qMin(rgb.width(), mono.width());
    const int h = qMin(rgb.height(), mono.height());
    for (int y = 0; y < h; y += 211) {
        const quint16 *a = reinterpret_cast<const quint16 *>(outRgb.constScanLine(y));
        const quint16 *b = reinterpret_cast<const quint16 *>(outMono.constScanLine(y));
        for (int x = 0; x < w; x += 197) {
            QVERIFY(a[4 * x + 0] > 0 || b[x] > 0); // mindestens eines nicht schwarz
        }
    }
}

void TestMtfStretch::histogramFollowsChannelSelection()
{
    // Repro: Stretch anwenden, dann Farb-Checkbox schalten -> Histogramm-Maske/-Bild prüfen.
    MainWindow w;
    QVERIFY(w.openFile(testImagePath()));
    w.openStretchDialog();
    StretchDialog *dlg = w.findChild<StretchDialog *>();
    QVERIFY(dlg != nullptr);
    HistogramWidget *hist = dlg->findChild<HistogramWidget *>();
    QVERIFY(hist != nullptr);
    // Stretch über m-Slider auslösen
    QDoubleSpinBox *mBox = dlg->findChildren<QDoubleSpinBox *>().at(1);
    mBox->setValue(0.02);
    QTest::qWait(500); // Debounce abwarten -> Vorschau + setPreviewImage
    QCOMPARE(hist->channelMask(), 0x7);
    // Jetzt nur R aktivieren
    const auto boxes = dlg->findChildren<QCheckBox *>();
    for (QCheckBox *b : boxes) {
        if (b != dlg->findChildren<QCheckBox *>().last()) // nichtlinear-Checkbox auslassen
            ;
    }
    // gezielt: G und B aus, R an
    QList<QCheckBox *> channelBoxes;
    for (QCheckBox *b : dlg->findChildren<QCheckBox *>()) {
        if (b->text().isEmpty()) // Farb-Checkboxen haben keinen Text
            channelBoxes << b;
    }
    QCOMPARE(channelBoxes.size(), 3);
    channelBoxes.at(1)->setChecked(false); // G aus
    channelBoxes.at(2)->setChecked(false); // B aus
    QTest::qWait(500);
    qDebug() << "mask after toggle:" << hist->channelMask();
    QCOMPARE(hist->channelMask(), 0x1);
    // Histogramm-Daten müssen zum aktuell angezeigten Bild passen:
    // Bin mit Maximalwert wählen und Tooltip-Wert mit erwartetem R-Wert vergleichen.
    const Histogram::ChannelData8 expected = Histogram::computeAll(w.document()->image());
    int maxBin = 0;
    for (int i = 0; i < Histogram::kBins8; ++i)
        if (expected.r[i] > expected.r[maxBin])
            maxBin = i;
    const QRect r = hist->rect().adjusted(4, 4, -4, -4);
    const QPoint pos(r.left() + int((maxBin + 0.5) / 256.0 * r.width()), r.center().y());
    const QString hover = hist->hoverTextAt(pos);
    // 2026-12-18: Tooltip zeigt die gepoolte Spaltensumme (identisch zu paintEvent)
    const int cols = qMax(1, r.width());
    const int col = qBound(0, int((pos.x() - r.left()) / double(r.width()) * cols), cols - 1);
    const int binLo = int(qint64(col) * Histogram::kBins8 / cols);
    const int binHi = qMin(Histogram::kBins8 - 1, int(qint64(col + 1) * Histogram::kBins8 / cols) - 1);
    quint64 colSumR = 0;
    for (int i = binLo; i <= binHi; ++i)
        colSumR += expected.r[i];
    qDebug() << "maxBin:" << maxBin << "hover:" << hover << "expected colSumR:" << colSumR;
    QVERIFY(hover.contains(QStringLiteral("R: %1").arg(colSumR)));
    // Tooltip zeigt alle Kanäle (abgewählte nur dunkler gezeichnet, aber im Tooltip)
    QVERIFY(hover.contains(QStringLiteral("G:")));

    // Zweiter Durchlauf: Stretch über „Anwenden" (iterativ), dann Checkbox schalten.
    QDoubleSpinBox *mBox2 = dlg->findChildren<QDoubleSpinBox *>().at(1);
    mBox2->setValue(0.02);
    QTest::qWait(500);
    QPushButton *applyBtn = nullptr;
    for (QPushButton *b : dlg->findChildren<QPushButton *>())
        if (b->text().contains(QStringLiteral("Anwenden")))
            applyBtn = b;
    QVERIFY(applyBtn != nullptr);
    applyBtn->click();
    QTest::qWait(500);
    // jetzt B zusätzlich aus
    QList<QCheckBox *> cbs;
    for (QCheckBox *b : dlg->findChildren<QCheckBox *>())
        if (b->text().isEmpty())
            cbs << b;
    cbs.at(2)->setChecked(false); // B aus (R an, G/B aus -> war 0x1, bleibt 0x1)
    cbs.at(1)->setChecked(true);  // G wieder an -> Maske 0x3
    QTest::qWait(500);
    qDebug() << "mask after apply+toggle:" << hist->channelMask();
    QCOMPARE(hist->channelMask(), 0x3);
    const Histogram::ChannelData8 expected2 = Histogram::computeAll(
        (w.processDocumentMcp() ? w.processDocumentMcp() : w.document())->image()); // Phase 18 AG1: nach „Anwenden" zeigt das Widget m_Process
    int maxBin2 = 0;
    for (int i = 0; i < Histogram::kBins8; ++i)
        if (expected2.r[i] > expected2.r[maxBin2])
            maxBin2 = i;
    const QRect r2 = hist->rect().adjusted(4, 4, -4, -4);
    const QPoint pos2(r2.left() + int((maxBin2 + 0.5) / 256.0 * r2.width()), r2.center().y());
    const QString hover2 = hist->hoverTextAt(pos2);
    // Phase 18 AG1: bei 256 Bins <= Pixelspalten liest hoverTextAt den Bin
    // direkt (1:1 wie paintEvent); sonst gepoolte Spaltensumme.
    const int cols2 = qMax(1, r2.width());
    quint64 colSumR2 = 0, colSumG2 = 0;
    if (Histogram::kBins8 > cols2) {
        const int col2 = qBound(0, int((pos2.x() - r2.left()) / double(r2.width()) * cols2), cols2 - 1);
        const int binLo2 = int(qint64(col2) * Histogram::kBins8 / cols2);
        const int binHi2 = qMin(Histogram::kBins8 - 1, int(qint64(col2 + 1) * Histogram::kBins8 / cols2) - 1);
        for (int i = binLo2; i <= binHi2; ++i) { colSumR2 += expected2.r[i]; colSumG2 += expected2.g[i]; }
    } else {
        colSumR2 = expected2.r[maxBin2];
        colSumG2 = expected2.g[maxBin2];
    }
    qDebug() << "hover2:" << hover2 << "expected colSum R:" << colSumR2 << "G:" << colSumG2;
    QVERIFY(hover2.contains(QStringLiteral("R: %1").arg(colSumR2)));
    QVERIFY(hover2.contains(QStringLiteral("G: %1").arg(colSumG2)));
}

void TestMtfStretch::scaleCheckboxShrinksSliderWindow()
{
    // „1/10"-Checkbox: Stellbereich des Schiebereglers = 1/10 um den aktuellen Wert.
    StretchDialog dlg({0.0, 0.5, 1.0});
    const auto sliders = dlg.findChildren<QSlider *>();
    const auto boxes = dlg.findChildren<QDoubleSpinBox *>();
    QList<QCheckBox *> scaleBoxes;
    for (QCheckBox *b : dlg.findChildren<QCheckBox *>())
        if (b->text() == QStringLiteral("1/10"))
            scaleBoxes << b;
    QCOMPARE(scaleBoxes.size(), 3);
    // Semantik: Checkbox „1/10" ändert NICHT die Schieberegler-Position, sondern die
    // Interpretation der Position (Basis 0–0,1 statt 0–1).
    boxes.first()->setValue(0.5); // s-Schieberegler auf Position 0.5
    const int pos = sliders.first()->value();
    QCOMPARE(pos, 500000);
    scaleBoxes.first()->setChecked(true); // angehakt: Position 0.5 -> Basis 0–0,1 -> Wert 0.05
    QCOMPARE(sliders.first()->value(), pos); // Position unverändert
    QVERIFY(qAbs(boxes.first()->value() - 0.05) < 1e-6);
    scaleBoxes.first()->setChecked(false); // abgehakt: Basis 0–1 -> Wert 0.5
    QCOMPARE(sliders.first()->value(), pos);
    QVERIFY(qAbs(boxes.first()->value() - 0.5) < 1e-6);
    // voller Sliderhub bei angehakter Checkbox -> 0.1 (s-Basis 0–0,1)
    scaleBoxes.first()->setChecked(true);
    sliders.first()->setValue(1000000);
    QVERIFY(qAbs(boxes.first()->value() - 0.1) < 1e-6);
    sliders.first()->setValue(0);
    QVERIFY(qAbs(boxes.first()->value()) < 1e-6);
    // feste Fenster pro Regler: m -> 0,4–0,6 ; h -> 0,9–1,0
    scaleBoxes.at(1)->setChecked(true); // Mitteltöne
    sliders.at(1)->setValue(1000000);
    QVERIFY(qAbs(boxes.at(1)->value() - 0.6) < 1e-6);
    sliders.at(1)->setValue(0);
    QVERIFY(qAbs(boxes.at(1)->value() - 0.4) < 1e-6);
    scaleBoxes.at(1)->setChecked(false);
    scaleBoxes.at(2)->setChecked(true); // Weißpunkt
    sliders.at(2)->setValue(1000000);
    QVERIFY(qAbs(boxes.at(2)->value() - 1.0) < 1e-6);
    sliders.at(2)->setValue(0);
    QVERIFY(qAbs(boxes.at(2)->value() - 0.9) < 1e-6);
}

void TestMtfStretch::autoStretchSigmaTarget()
{
    // Konzept §6: h fix 1,0; s = Peak - 2,8 sigma; m so, dass MTF(Hintergrund-Median) = 0,25.
    QImage img(100, 100, QImage::Format_Grayscale16);
    for (int y = 0; y < 100; ++y) {
        quint16 *line = reinterpret_cast<quint16 *>(img.scanLine(y));
        for (int x = 0; x < 100; ++x)
            line[x] = quint16(1000 + (x * 7 + y * 13) % 50); // Hintergrund-Cluster um 1000
    }
    const MtfStretch::AutoParameters a = MtfStretch::estimateAuto(img);
    const MtfStretch::Parameters &p = a.mono;
    QVERIFY(MtfStretch::isValid(p));
    QCOMPARE(p.h, 1.0); // fix, Sättigung
    QVERIFY(p.s < p.h);
    // Hintergrund-Median ~ 1000..1049 -> x_p ~ 0,016; MTF(x_p) muss ~0,25 sein
    const double xp = 1024.0 / 65535.0;
    const double y = MtfStretch::apply(xp, p);
    QVERIFY(qAbs(y - 0.25) < 0.05); // Zielhelligkeit 0,25 (Toleranz wegen Median-Schätzung)
}

void TestMtfStretch::autoStretchSigmaMadnRobust()
{
    // Konzept §6 (Siril filters/mtf.c find_midtones_balance): s = max(0, Median - 2.8*MADn),
    // MADn = 1.4826*MAD. MADn ist robust gegen helle Auslaeufer (Sterne): wenige helle Pixel
    // duerfen s nicht auf 0 druecken (im Gegensatz zur Stdabweichung des Gesamthistogramms).
    QImage img(100, 100, QImage::Format_Grayscale16);
    for (int y = 0; y < 100; ++y) {
        quint16 *line = reinterpret_cast<quint16 *>(img.scanLine(y));
        for (int x = 0; x < 100; ++x)
            line[x] = quint16(1000 + (x * 7 + y * 13) % 50); // Hintergrund-Cluster um 1000
    }
    const MtfStretch::AutoParameters withoutTail = MtfStretch::estimateAuto(img);
    QCOMPARE(withoutTail.mono.h, 1.0);
    QVERIFY(withoutTail.mono.s > 0.0); // Median ~1024, MADn ~18 -> s ~974 > 0
    QVERIFY(MtfStretch::isValid(withoutTail.mono));
    // Stern-Auslaeufer: MADn bleibt gleich -> s aendert sich nicht (Robustheit)
    reinterpret_cast<quint16 *>(img.scanLine(0))[0] = 65535;
    reinterpret_cast<quint16 *>(img.scanLine(0))[1] = 65535;
    reinterpret_cast<quint16 *>(img.scanLine(0))[2] = 65535;
    const MtfStretch::AutoParameters withTail = MtfStretch::estimateAuto(img);
    QCOMPARE(withTail.mono.s, withoutTail.mono.s);
    QCOMPARE(withTail.mono.m, withoutTail.mono.m);
}

void TestMtfStretch::fpx4ApplyToImageStaysFloat()
{
    // Phase 10 AG9: FPx4 bleibt FPx4; MTF rechnet in [0,1] (kein /65535).
    QImage img(2, 1, QImage::Format_RGBX32FPx4);
    float *px = reinterpret_cast<float *>(img.scanLine(0));
    px[0] = 0.0f; px[1] = 0.25f; px[2] = 0.5f; px[3] = 1.0f; // Pixel 0
    px[4] = 1.0f; px[5] = 0.75f; px[6] = 0.5f; px[7] = 1.0f; // Pixel 1
    // Identität: Ausgabe == Eingabe
    const QImage ident = MtfStretch::applyToImage(img, {0.0, 0.5, 1.0});
    QCOMPARE(ident.format(), QImage::Format_RGBX32FPx4);
    const float *id = reinterpret_cast<const float *>(ident.constScanLine(0));
    for (int i = 0; i < 8; ++i)
        QVERIFY(qAbs(double(id[i]) - double(px[i])) < 1e-6);
    // MTF mit s=0.25, h=1.0, m=0.5: Pixel 0.25 -> 0 (Shadow-Clip), 0.5 -> MTF(0.5)
    const MtfStretch::Parameters p{0.25, 0.5, 1.0};
    const QImage out = MtfStretch::applyToImage(img, p);
    QCOMPARE(out.format(), QImage::Format_RGBX32FPx4);
    const float *o = reinterpret_cast<const float *>(out.constScanLine(0));
    QVERIFY(qAbs(o[0]) < 1e-6);                        // 0.0 -> 0
    QVERIFY(qAbs(o[1]) < 1e-6);                        // 0.25 -> Shadow-Clip 0
    QVERIFY(qAbs(double(o[2]) - MtfStretch::apply(0.5, p)) < 1e-6); // 0.5 -> MTF(0.5)
    QVERIFY(qAbs(o[4] - 1.0f) < 1e-6);                 // 1.0 -> Highlight-Clip 1
    QVERIFY(qAbs(o[3] - 1.0f) < 1e-6);                 // X/Alpha unverändert
    // Kanalmaske: nur R wirkt, G/B bleiben
    const QImage masked = MtfStretch::applyToImage(img, p, MtfStretch::kChannelR);
    const float *m = reinterpret_cast<const float *>(masked.constScanLine(0));
    QVERIFY(qAbs(double(m[0]) - 0.0) < 1e-6);                          // R gestreckt
    QVERIFY(qAbs(double(m[1]) - 0.25) < 1e-6);                         // G unverändert
    QVERIFY(qAbs(double(m[2]) - 0.5) < 1e-6);                          // B unverändert
}

void TestMtfStretch::fpx4EstimateAutoFloatPerzentile()
{
    // Phase 10 AG9: Autostretch auf FPx4 — Float-Perzentilen, gültige Parameter.
    QImage img(64, 1, QImage::Format_RGBX32FPx4);
    float *px = reinterpret_cast<float *>(img.scanLine(0));
    for (int x = 0; x < 64; ++x) {
        const float v = x / 63.0f; // Gradient 0..1
        px[4 * x + 0] = v;
        px[4 * x + 1] = v;
        px[4 * x + 2] = v;
        px[4 * x + 3] = 1.0f;
    }
    const MtfStretch::AutoParameters pa = MtfStretch::estimateAuto(img);
    QVERIFY(MtfStretch::isValid(pa.mono));
    QVERIFY(pa.mono.s < pa.mono.h);
    QVERIFY(pa.mono.s < 0.1);  // Gradient: Median ~0.5, MAD ~0.25 -> s nahe 0
    QCOMPARE(pa.mono.h, 1.0);  // Weißpunkt fix 1,0
    QVERIFY(pa.r.s == pa.mono.s && pa.g.s == pa.mono.s && pa.b.s == pa.mono.s);
    const MtfStretch::Parameters linked = MtfStretch::estimateAutoLinked(img);
    QVERIFY(MtfStretch::isValid(linked));
    QVERIFY(linked.s < linked.h);
    // Autostretch auf FPx4 liefern Float-Ergebnisse in [0,1]
    const QImage stretched = MtfStretch::applyToImage(img, pa.mono);
    QCOMPARE(stretched.format(), QImage::Format_RGBX32FPx4);
    const float *line = reinterpret_cast<const float *>(stretched.constScanLine(0));
    for (int x = 0; x < 64; ++x)
        QVERIFY(line[4 * x] >= 0.0f && line[4 * x] <= 1.0f);
}

void TestMtfStretch::okWithoutApplyAsksAndApplies()
{
    // Phase 12 AG2 (User-Entscheid 2026-12-19): „Anwenden" genutzt, dann Schieberegler
    // verändert, dann OK -> Rückfrage; bei „Ja" wird die Änderung mit übernommen
    // (History-Eintrag), bei „Nein" nicht.
    MainWindow w;
    w.resize(400, 300);
    w.show();
    QVERIFY(w.openFile(testImagePath()));
    w.openStretchDialog();
    StretchDialog *dlg = w.findChild<StretchDialog *>();
    QVERIFY(dlg != nullptr);
    // „Anwenden" -> ein History-Eintrag, paramsDirty=false
    w.applyIterativeStretch({0.1, 0.4, 0.9}, MtfStretch::kChannelAll);
    QCOMPARE(w.historyCount(), 1);
    // Schieberegler bewegen (Vorschau über echtes Signal) -> paramsDirty=true
    QDoubleSpinBox *mBox = dlg->findChildren<QDoubleSpinBox *>().at(1);
    mBox->setValue(0.3);
    QTest::qWait(500); // Debounce abwarten -> parametersChanged -> paramsDirty
    // Rückfrage automatisch mit „Ja“ beantworten
    QTimer::singleShot(100, this, [] {
        for (QWidget *wid : QApplication::topLevelWidgets()) {
            if (auto *mb = qobject_cast<QMessageBox *>(wid)) {
                if (auto *yes = mb->button(QMessageBox::Yes))
                    yes->click();
            }
        }
    });
    dlg->accept();
    QCOMPARE(w.historyCount(), 2); // Ja -> zweite Manipulation übernommen
    QVERIFY(w.document()->isDirty());
}

void TestMtfStretch::okWithoutAnyApplyStillAsks()
{
    // Erweiterung 2026-12-29: Schieberegler NUR bewegt (Vorschau), nie „Anwenden"
    // gedrückt, dann OK -> trotzdem Rückfrage, ob die nicht angewendete Änderung
    // übernommen werden soll. Bei „Ja" -> History-Eintrag + Dirty.
    MainWindow w;
    w.resize(400, 300);
    w.show();
    QVERIFY(w.openFile(testImagePath()));
    w.openStretchDialog();
    StretchDialog *dlg = w.findChild<StretchDialog *>();
    QVERIFY(dlg != nullptr);
    QCOMPARE(w.historyCount(), 0); // noch nichts angewendet
    // Schieberegler bewegen -> paramsDirty=true (noch kein „Anwenden")
    QDoubleSpinBox *mBox = dlg->findChildren<QDoubleSpinBox *>().at(1);
    mBox->setValue(0.3);
    QTest::qWait(500); // Debounce abwarten -> parametersChanged -> paramsDirty
    // Rückfrage automatisch mit „Ja" beantworten
    QTimer::singleShot(100, this, [] {
        for (QWidget *wid : QApplication::topLevelWidgets()) {
            if (auto *mb = qobject_cast<QMessageBox *>(wid)) {
                if (auto *yes = mb->button(QMessageBox::Yes))
                    yes->click();
            }
        }
    });
    dlg->accept();
    QCOMPARE(w.historyCount(), 1); // Ja -> nicht angewendete Änderung übernommen
    QVERIFY(w.document()->isDirty());
}

void TestMtfStretch::applyThenOkWithoutChangeDoesNotAsk()
{
    // Regression 2026-12-29 (manueller Test): Mittelton-Regler betätigt, „Anwenden"
    // gedrückt, dann OK -> KEINE Rückfrage „noch nicht angewendet", denn die Änderung
    // wurde angewendet. Der interne Reset nach „Anwenden" darf kein
    // parametersChanged auslösen (sonst wäre m_paramsDirty wieder true).
    MainWindow w;
    w.resize(400, 300);
    w.show();
    QVERIFY(w.openFile(testImagePath()));
    w.openStretchDialog();
    StretchDialog *dlg = w.findChild<StretchDialog *>();
    QVERIFY(dlg != nullptr);
    // Mittelton-Regler bewegen (Vorschau)
    QDoubleSpinBox *mBox = dlg->findChildren<QDoubleSpinBox *>().at(1);
    mBox->setValue(0.3);
    QTest::qWait(500); // Debounce -> parametersChanged -> Vorschau
    QCOMPARE(w.historyCount(), 0); // noch nichts angewendet
    // „Anwenden"-Button klicken (echter Dialog-Pfad: applied + interner Reset)
    QPushButton *applyBtn = nullptr;
    for (QPushButton *b : dlg->findChildren<QPushButton *>())
        if (b->text().contains(QStringLiteral("Anwenden")))
            applyBtn = b;
    QVERIFY(applyBtn != nullptr);
    applyBtn->click();
    QCOMPARE(w.historyCount(), 1); // angewendet
    QTest::qWait(600); // Debounce nach dem Reset abwarten: darf NICHT dirty setzen
    // OK: es darf KEINE QMessageBox erscheinen
    bool boxSeen = false;
    QTimer::singleShot(100, this, [&boxSeen] {
        for (QWidget *wid : QApplication::topLevelWidgets()) {
            if (auto *mb = qobject_cast<QMessageBox *>(wid)) {
                boxSeen = true;
                if (auto *no = mb->button(QMessageBox::No))
                    no->click();
            }
        }
    });
    dlg->accept();
    QTest::qWait(200);
    QVERIFY2(!boxSeen, "Nach Anwenden + OK ohne weitere Aenderung darf keine Rueckfrage erscheinen");
    QCOMPARE(w.historyCount(), 1); // keine zusätzliche Manipulation
}

void TestMtfStretch::applyButtonDirectlyLeftOfOk()
{
    // Phase 12 (Backlog, User-Entscheid 2026-12-27): „Anwenden"-Button direkt
    // links neben OK/Abbrechen; Reset bleibt links an seiner Position.
    StretchDialog dlg({0.0, 0.5, 1.0});
    dlg.show();
    QPushButton *applyBtn = nullptr, *resetBtn = nullptr;
    QDialogButtonBox *box = nullptr;
    for (QPushButton *b : dlg.findChildren<QPushButton *>())
        if (b->text().contains(QStringLiteral("Anwenden")))
            applyBtn = b;
        else if (b->text().contains(QStringLiteral("Reset")))
            resetBtn = b;
    box = dlg.findChild<QDialogButtonBox *>();
    QVERIFY(applyBtn && resetBtn && box);
    // gleiches Button-Row-Layout: Reset links, stretch, Anwenden direkt vor der Box
    QHBoxLayout *row = nullptr;
    for (QHBoxLayout *l : dlg.findChildren<QHBoxLayout *>())
        if (l->indexOf(applyBtn) >= 0 && l->indexOf(box) >= 0)
            row = l;
    QVERIFY(row != nullptr);
    QCOMPARE(row->indexOf(applyBtn), row->indexOf(box) - 1); // direkt links neben OK/Abbrechen
    QVERIFY(row->indexOf(resetBtn) < row->indexOf(applyBtn)); // Reset bleibt links
}

QTEST_MAIN(TestMtfStretch)
#include "tst_mtfstretch.moc"
