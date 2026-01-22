#ifndef TIMELINEWIDGET_H
#define TIMELINEWIDGET_H

#include <QWidget>
#include <QTimer>

class TimelineWidget : public QWidget {
    Q_OBJECT

public:
    struct Clip {
        qint64 start;    // Start time in timeline (ms)
        qint64 duration; // Duration of this specific clip segment (ms)
        qint64 offset;   // Offset into the source media (ms) - for future sophisticated trimming
        bool isSelected;

        qint64 end() const { return start + duration; }
    };

    explicit TimelineWidget(QWidget *parent = nullptr);

    void setDuration(qint64 durationMs);
    void setPosition(qint64 positionMs);
    void setFps(double fps);
    QString msToTimecode(qint64 ms);
    QList<Clip> getClips() const;

    // Editing Operations
    void splitAt(qint64 positionMs);
    void deleteSelectedClip();
    bool hasSelection() const;
    
    // Playback Sync
    bool isValidPosition(qint64 positionMs) const;
    qint64 getNextValidPosition(qint64 positionMs) const;

    // Throttling Logic
    bool seekThrottlePending = false;
    bool isScrubbing = false;  // Visual Decoupling Flag: true whilst user is dragging
    qint64 nextSeekPos = -1;
    qint64 lastSeekPos = -1;   // Deduplication: prevent sending identical seeks

signals:
    void seekRequested(qint64 positionMs); // Throttled signal for backend operations
    void scrubStarted(); // Emitted on Pause
    void scrubEnded();   // Emitted on Resume
    void selectionChanged();

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    qint64 totalDurationMs = 60000; // Total timeline duration
    QList<Clip> clips;
    
    qint64 currentPosMs = 0;
    double fps = 30.0; // Default FPS
    QTimer *throttleTimer;
    
    // Helper to convert x to ms
    qint64 xToMs(int x);
    int msToX(qint64 ms);
    
    void requestSeek(qint64 target); // Internal helper
    void ensureInitialClip(); // Make sure there's at least one clip if empty
};

#endif // TIMELINEWIDGET_H
