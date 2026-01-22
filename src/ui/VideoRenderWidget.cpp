#include "VideoRenderWidget.h"
#include <QPainter>
#include <QDebug>

VideoRenderWidget::VideoRenderWidget(QWidget *parent)
    : QWidget(parent)
    , m_cropRect(0.0, 0.0, 1.0, 1.0) // Default: Full image
{
    m_videoSink = new QVideoSink(this);
    
    // Connect to video sink updates
    connect(m_videoSink, &QVideoSink::videoFrameChanged, this, [this](const QVideoFrame &frame) {
        m_currentFrame = frame;
        update(); // Trigger repaint
    });
}

QVideoSink* VideoRenderWidget::videoSink() const {
    return m_videoSink;
}

void VideoRenderWidget::setCropRect(const QRectF &normalizedRect) {
    if (normalizedRect.isValid() && !normalizedRect.isEmpty()) {
        m_cropRect = normalizedRect;
        update();
    }
}

QRectF VideoRenderWidget::getCropRect() const {
    return m_cropRect;
}

void VideoRenderWidget::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    
    QPainter painter(this);
    painter.fillRect(rect(), Qt::black); // Background
    
    if (!m_currentFrame.isValid()) return;
    
    QImage image = m_currentFrame.toImage();
    if (image.isNull()) return;
    
    // 1. Calculate Source Rect (based on crop)
    // m_cropRect is normalized (e.g. 0.0, 0.0, 1.0, 1.0 is full)
    
    double srcX = m_cropRect.x() * image.width();
    double srcY = m_cropRect.y() * image.height();
    double srcW = m_cropRect.width() * image.width();
    double srcH = m_cropRect.height() * image.height();
    
    QRectF sourceRect(srcX, srcY, srcW, srcH);
    
    // 2. Calculate Target Rect (Aspect Ratio fit)
    // We want to fit 'sourceRect' into 'widgetRect' keeping aspect ratio
    
    double widgetRatio = (double)width() / height();
    double sourceRatio = srcW / srcH;
    
    QRect targetRect;
    
    if (widgetRatio > sourceRatio) {
        // Widget is wider than source -> Fit Height
        int w = static_cast<int>(height() * sourceRatio);
        int x = (width() - w) / 2;
        targetRect = QRect(x, 0, w, height());
    } else {
        // Widget is taller -> Fit Width
        int h = static_cast<int>(width() / sourceRatio);
        int y = (height() - h) / 2;
        targetRect = QRect(0, y, width(), h);
    }
    
    // 3. Draw
    painter.drawImage(targetRect, image, sourceRect);
}
