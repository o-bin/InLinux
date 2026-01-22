#include "CropOverlay.h"
#include <QPainter>
#include <QCursor>
#include <QDebug>

CropOverlay::CropOverlay(QWidget *parent) : QWidget(parent) {
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true); // Enable mouse tracking to update cursor
    reset();
}

void CropOverlay::reset() {
    // Default to a central rectangle
    if (parentWidget()) {
        cropRect = parentWidget()->rect().adjusted(50, 50, -50, -50);
    } else {
        cropRect = QRect(50, 50, 200, 200);
    }
    update();
}

QRect CropOverlay::getCropRect() const {
    return cropRect;
}

void CropOverlay::resizeEvent(QResizeEvent *event) {
    Q_UNUSED(event);
    // Optionally constrain cropRect to new size
    if (!rect().contains(cropRect)) {
        cropRect = cropRect.intersected(rect());
    }
}

void CropOverlay::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // 1. Draw dim background
    QColor dimColor(0, 0, 0, 150);
    QRegion clipRegion = QRegion(rect()).subtracted(QRegion(cropRect));
    painter.setClipRegion(clipRegion);
    painter.fillRect(rect(), dimColor);
    painter.setClipping(false);

    // 2. Draw Crop Rectangle Border
    QPen borderPen(Qt::white, 2, Qt::DashLine);
    painter.setPen(borderPen);
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(cropRect);

    // 3. Draw Handles
    painter.setPen(Qt::NoPen);
    painter.setBrush(Qt::white);
    
    // Corners
    drawHandle(painter, cropRect.topLeft());
    drawHandle(painter, cropRect.topRight());
    drawHandle(painter, cropRect.bottomLeft());
    drawHandle(painter, cropRect.bottomRight());

    // Sides
    drawHandle(painter, QPoint(cropRect.center().x(), cropRect.top()));
    drawHandle(painter, QPoint(cropRect.center().x(), cropRect.bottom()));
    drawHandle(painter, QPoint(cropRect.left(), cropRect.center().y()));
    drawHandle(painter, QPoint(cropRect.right(), cropRect.center().y()));
}

void CropOverlay::drawHandle(QPainter &painter, const QPoint &pos) {
    painter.drawRect(pos.x() - handleSize / 2, pos.y() - handleSize / 2, handleSize, handleSize);
}

CropOverlay::Handle CropOverlay::getHandleAt(const QPoint &pos) {
    int r = handleSize; // Hit radius

    // Helper lambda for checking vicinity
    auto near = [&](const QPoint &p) {
        return (pos.x() >= p.x() - r && pos.x() <= p.x() + r &&
                pos.y() >= p.y() - r && pos.y() <= p.y() + r);
    };

    if (near(cropRect.topLeft())) return TopLeft;
    if (near(cropRect.topRight())) return TopRight;
    if (near(cropRect.bottomLeft())) return BottomLeft;
    if (near(cropRect.bottomRight())) return BottomRight;

    if (near(QPoint(cropRect.center().x(), cropRect.top()))) return Top;
    if (near(QPoint(cropRect.center().x(), cropRect.bottom()))) return Bottom;
    if (near(QPoint(cropRect.left(), cropRect.center().y()))) return Left;
    if (near(QPoint(cropRect.right(), cropRect.center().y()))) return Right;

    if (cropRect.contains(pos)) return Inside;

    return None;
}

void CropOverlay::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        currentHandle = getHandleAt(event->pos());
        lastMousePos = event->pos();
    }
}

void CropOverlay::mouseMoveEvent(QMouseEvent *event) {
    if (event->buttons() & Qt::LeftButton) {
        QPoint delta = event->pos() - lastMousePos;
        
        if (currentHandle == Inside) {
            cropRect.translate(delta);
            // Constrain to parent bounds
             if (cropRect.left() < 0) cropRect.moveLeft(0);
             if (cropRect.top() < 0) cropRect.moveTop(0);
             if (cropRect.right() > width()) cropRect.moveRight(width());
             if (cropRect.bottom() > height()) cropRect.moveBottom(height());

        } else if (currentHandle != None) {
             QRect newRect = cropRect;
             
             if (currentHandle == TopLeft) {
                 newRect.setTopLeft(newRect.topLeft() + delta);
             } else if (currentHandle == TopRight) {
                 newRect.setTopRight(newRect.topRight() + delta);
             } else if (currentHandle == BottomLeft) {
                 newRect.setBottomLeft(newRect.bottomLeft() + delta);
             } else if (currentHandle == BottomRight) {
                 newRect.setBottomRight(newRect.bottomRight() + delta);
             } else if (currentHandle == Top) {
                 newRect.setTop(newRect.top() + delta.y());
             } else if (currentHandle == Bottom) {
                 newRect.setBottom(newRect.bottom() + delta.y());
             } else if (currentHandle == Left) {
                 newRect.setLeft(newRect.left() + delta.x());
             } else if (currentHandle == Right) {
                 newRect.setRight(newRect.right() + delta.x());
             }
             
             // Normalize to prevent negative size
             cropRect = newRect.normalized();
        }
        
        lastMousePos = event->pos();
        update();
        emit cropChanged(cropRect);
    }
    
    updateCursor(event->pos());
}

void CropOverlay::mouseReleaseEvent(QMouseEvent *event) {
    Q_UNUSED(event);
    currentHandle = None;
}

void CropOverlay::updateCursor(const QPoint &pos) {
    Handle handle = getHandleAt(pos);
    switch (handle) {
        case TopLeft:
        case BottomRight:
            setCursor(Qt::SizeFDiagCursor);
            break;
        case TopRight:
        case BottomLeft:
            setCursor(Qt::SizeBDiagCursor);
            break;
        case Top:
        case Bottom:
            setCursor(Qt::SizeVerCursor);
            break;
        case Left:
        case Right:
            setCursor(Qt::SizeHorCursor);
            break;
        case Inside:
            setCursor(Qt::SizeAllCursor);
            break;
        default:
            setCursor(Qt::ArrowCursor);
            break;
    }
}
