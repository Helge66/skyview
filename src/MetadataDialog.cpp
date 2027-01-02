// Phase 18 AG3: Metadaten-Dialog (Information → Metadaten, Strg+M) — nur lesend.
#include "MetadataDialog.h"

#include <QDateTime>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QWidget>

#include "ImageDocument.h"

namespace {
// Dateigröße human-readable (z. B. „1,2 MB“)
QString humanReadableSize(qint64 bytes)
{
    if (bytes < 1024)
        return QStringLiteral("%1 B").arg(bytes);
    const double kb = bytes / 1024.0;
    if (kb < 1024)
        return QStringLiteral("%1 KB").arg(kb, 0, 'f', 1);
    const double mb = kb / 1024.0;
    if (mb < 1024)
        return QStringLiteral("%1 MB").arg(mb, 0, 'f', 1);
    return QStringLiteral("%1 GB").arg(mb / 1024.0, 0, 'f', 2);
}
} // namespace

MetadataDialog::MetadataDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Metadaten"));
    setModal(false);

    auto *layout = new QVBoxLayout(this);

    // Sektion „Info"
    auto *infoBox = new QGroupBox(tr("Info"), this);
    auto *infoLayout = new QFormLayout(infoBox);
    m_fileNameLabel = new QLabel(infoBox);
    m_fileNameLabel->setObjectName(QStringLiteral("fileNameLabel"));
    m_fileNameLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_relPathLabel = new QLabel(infoBox);
    m_relPathLabel->setObjectName(QStringLiteral("relPathLabel"));
    m_relPathLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_sizeLabel = new QLabel(infoBox);
    m_sizeLabel->setObjectName(QStringLiteral("sizeLabel"));
    m_modifiedLabel = new QLabel(infoBox);
    m_modifiedLabel->setObjectName(QStringLiteral("modifiedLabel"));
    infoLayout->addRow(tr("Dateiname:"), m_fileNameLabel);
    infoLayout->addRow(tr("Relativer Pfad:"), m_relPathLabel);
    infoLayout->addRow(tr("Dateigröße:"), m_sizeLabel);
    infoLayout->addRow(tr("Zuletzt geändert:"), m_modifiedLabel);
    layout->addWidget(infoBox);

    // Sektion „Header" — scrollbar bei vielen Einträgen
    auto *headerBox = new QGroupBox(tr("Header"), this);
    auto *headerBoxLayout = new QVBoxLayout(headerBox);
    m_headerScroll = new QScrollArea(headerBox);
    m_headerScroll->setObjectName(QStringLiteral("headerScroll"));
    m_headerScroll->setWidgetResizable(true);
    m_headerContainer = new QWidget(m_headerScroll);
    m_headerContainer->setObjectName(QStringLiteral("headerContainer"));
    m_headerLayout = new QFormLayout(m_headerContainer);
    m_headerLayout->setLabelAlignment(Qt::AlignRight);
    m_headerScroll->setWidget(m_headerContainer);
    headerBoxLayout->addWidget(m_headerScroll);
    layout->addWidget(headerBox, /*stretch=*/1);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons->button(QDialogButtonBox::Close), &QPushButton::clicked, this, &QDialog::accept);
    layout->addWidget(buttons);

    resize(560, 480);
}

void MetadataDialog::setDocument(const ImageDocument *doc, const QString &workingDir)
{
    if (!doc) {
        m_fileNameLabel->clear();
        m_relPathLabel->clear();
        m_sizeLabel->clear();
        m_modifiedLabel->clear();
        while (m_headerLayout->rowCount() > 0)
            m_headerLayout->removeRow(0);
        return;
    }

    const QString absPath = doc->sourcePath();
    const QFileInfo fi(absPath);
    m_fileNameLabel->setText(fi.fileName());
    m_relPathLabel->setText(QDir(workingDir).relativeFilePath(absPath));
    m_sizeLabel->setText(humanReadableSize(fi.size()));
    m_modifiedLabel->setText(QLocale().toString(fi.lastModified(), QLocale::ShortFormat));

    // alte Header-Zeilen entfernen
    while (m_headerLayout->rowCount() > 0)
        m_headerLayout->removeRow(0);
    const auto meta = doc->metadata();
    for (auto it = meta.constBegin(); it != meta.constEnd(); ++it) {
        auto *keyLabel = new QLabel(it.key(), m_headerContainer);
        auto *valLabel = new QLabel(it.value(), m_headerContainer);
        valLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        valLabel->setWordWrap(true);
        m_headerLayout->addRow(keyLabel, valLabel);
    }
}

int MetadataDialog::headerRowCount() const
{
    return m_headerLayout->rowCount();
}

QString MetadataDialog::headerKeyAt(int row) const
{
    auto *label = qobject_cast<QLabel *>(m_headerLayout->itemAt(row, QFormLayout::LabelRole)->widget());
    return label ? label->text() : QString();
}

QString MetadataDialog::headerValueAt(int row) const
{
    auto *label = qobject_cast<QLabel *>(m_headerLayout->itemAt(row, QFormLayout::FieldRole)->widget());
    return label ? label->text() : QString();
}

QString MetadataDialog::infoText(const QString &key) const
{
    if (key == QStringLiteral("fileName"))
        return m_fileNameLabel->text();
    if (key == QStringLiteral("relPath"))
        return m_relPathLabel->text();
    if (key == QStringLiteral("size"))
        return m_sizeLabel->text();
    if (key == QStringLiteral("modified"))
        return m_modifiedLabel->text();
    return QString();
}
