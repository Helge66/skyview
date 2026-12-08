#include "ErrorDialog.h"

#include <QCoreApplication>
#include <QMessageBox>

#include "SkyviewError.h"

void ErrorDialog::show(QWidget *parent, const SkyviewError &error)
{
    QMessageBox box(QMessageBox::Critical,
                    QCoreApplication::translate("ErrorDialog", "Fehler"),
                    QCoreApplication::translate("ErrorDialog", "Fehler in %1:\n\n%2")
                        .arg(error.function(), error.message()),
                    QMessageBox::Ok,
                    parent);
    box.setWindowTitle(QCoreApplication::translate("ErrorDialog", "Fehler"));
    box.exec(); // bestätigungspflichtig: schließt erst nach OK
}
