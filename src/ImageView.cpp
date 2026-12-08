#include "ImageView.h"

#include <QPainter>

#include "ImageDocument.h"

ImageView::ImageView(QWidget *parent)
    : QWidget(parent)
{
    setAutoFillBackground(true);
    QPalette pal = palette();
    pal.setColor(QPalette::Window, Qt::black);
    setPalette(pal);
}

void ImageView::setDocument(const ImageDocument *document)
{
    m_document = document;
    update();
}

void ImageView::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), Qt::black);

    if (!m_document || m_document->image().isNull())
        return;

    // Gleichachsige Skalierung (keine Verzerrung), zentriert — Letterbox.
    const QImage &image = m_document->image();
    const QSize target = image.size().scaled(size(), Qt::KeepAspectRatio);
    const QRect targetRect((width() - target.width()) / 2,
                           (height() - target.height()) / 2,
                           target.width(),
                           target.height());
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.drawImage(targetRect, image);
}
