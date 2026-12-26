// Unit-Tests für ErrorDialog (Querschnitt Fehlerbehandlung, AG1):
// Klartext mit Funktionsangabe, bestätigungspflichtig, schließt nach OK.
#include <QtTest>
#include <QAbstractButton>
#include <QCoreApplication>
#include <QMessageBox>
#include <QTimer>

#include "ErrorDialog.h"
#include "SkyviewError.h"

class TestErrorDialog : public QObject
{
    Q_OBJECT

private slots:
    void showsFunctionAndMessage();
    void isModalAndClosesAfterOk();

private:
    // Fängt den modalen Dialog ab, liest ihn aus und bestätigt ihn (OK).
    void armAutoConfirm();
    bool m_found = false;
    bool m_wasModal = false;
    QString m_seenText;
    QString m_seenTitle;
};

void TestErrorDialog::armAutoConfirm()
{
    QTimer::singleShot(100, this, [this] {
        auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        if (!box)
            return;
        m_found = true;
        m_wasModal = box->isModal();
        m_seenText = box->text();
        m_seenTitle = box->windowTitle();
        QAbstractButton *ok = box->button(QMessageBox::Ok);
        if (ok)
            ok->click(); // bestätigt: Dialog schließt nach OK
    });
}

void TestErrorDialog::showsFunctionAndMessage()
{
    armAutoConfirm();
    ErrorDialog::show(nullptr, SkyviewError(QStringLiteral("FitsLoader::load"),
                                            QStringLiteral("Datei öffnen fehlgeschlagen: Test")));
    QVERIFY(m_found);
    QVERIFY(m_seenText.contains(QStringLiteral("FitsLoader::load"))); // Funktionsangabe
    QVERIFY(m_seenText.contains(QStringLiteral("Datei öffnen fehlgeschlagen: Test"))); // Klartext
    // Sprachunabhängig: erwarteten Titel wie der Produktionscode über translate() ermitteln
    // (CI-Runner haben englische Systemsprache — hartkodiertes „Fehler" schlägt dort fehl).
    const QString expectedTitle = QCoreApplication::translate("ErrorDialog", "Fehler");
#ifdef Q_OS_MACOS
    // macOS (Qt 6.12, offscreen) meldet windowTitle() des aktiven modalen Dialogs leer —
    // dort nur prüfen, dass der Titel entweder leer oder korrekt ist.
    QVERIFY(m_seenTitle.isEmpty() || m_seenTitle == expectedTitle);
#else
    QVERIFY(!m_seenTitle.isEmpty());
    QCOMPARE(m_seenTitle, expectedTitle);
#endif
}

void TestErrorDialog::isModalAndClosesAfterOk()
{
    armAutoConfirm();
    // show() blockiert in exec(), bis der Timer den Dialog bestätigt —
    // danach ist show() zurückgekehrt und der Dialog geschlossen.
    ErrorDialog::show(nullptr, SkyviewError(QStringLiteral("MainWindow::openFile"),
                                            QStringLiteral("Testfehler")));
    QVERIFY(m_found);
    QVERIFY(m_wasModal); // bestätigungspflichtig: modal
}

QTEST_MAIN(TestErrorDialog)
#include "tst_errordialog.moc"
