#ifndef CROPOVERLAY_H
#define CROPOVERLAY_H

#include <QWidget>
#include <QRect>
#include <QMouseEvent>
#include <QPainter>

class CropOverlay : public QWidget {
    Q_OBJECT

public:
    explicit CropOverlay(QWidget *parent = nullptr);
    QRect getCropRect() const;
    void reset();

signals:
    void cropChanged(const QRect &rect);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    enum Handle {
        None,
        TopLeft,
        Top,
        TopRight,
        Right,
        BottomRight,
        Bottom,
        BottomLeft,
        Left,
        Inside
    };

    QRect cropRect;
    Handle currentHandle = None;
    QPoint lastMousePos;
    const int handleSize = 10;

    Handle getHandleAt(const QPoint &pos);
    void updateCursor(const QPoint &pos);
    void drawHandle(QPainter &painter, const QPoint &pos);
};

#endif // CROPOVERLAY_H
