#ifndef VIDEORENDERWIDGET_H
#define VIDEORENDERWIDGET_H

#include <QWidget>
#include <QVideoSink>
#include <QVideoFrame>
#include <QRectF>

class VideoRenderWidget : public QWidget {
    Q_OBJECT

public:
    explicit VideoRenderWidget(QWidget *parent = nullptr);
    
    QVideoSink* videoSink() const;
    void setCropRect(const QRectF &normalizedRect); // 0.0-1.0 coords
    QRectF getCropRect() const;

protected:
    void paintEvent(QPaintEvent *event) override;
    
private:
    QVideoSink *m_videoSink;
    QVideoFrame m_currentFrame;
    QRectF m_cropRect; // Normalized (0.0 - 1.0)
};

#endif // VIDEORENDERWIDGET_H
