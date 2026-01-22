#include "TimelineWidget.h"
#include <QPainter>
#include <QMouseEvent>
#include <QTimer>
#include <QDebug>

TimelineWidget::TimelineWidget(QWidget *parent)
    : QWidget(parent)
{
    setMouseTracking(false); 
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setMinimumHeight(120); // Height increased for better visibility
    
    ensureInitialClip();

    // Throttling Timer (Reduces seeking to 10Hz = 100ms for performance)
    throttleTimer = new QTimer(this);
    throttleTimer->setInterval(100);  // 10Hz Limit - Robustness over Speed
    throttleTimer->setSingleShot(false);
    
    connect(throttleTimer, &QTimer::timeout, this, [this]() {
        if (seekThrottlePending && nextSeekPos >= 0) {
            // DEDUP CHECK: Only seek if we moved to a NEW frame/position
            if (nextSeekPos != lastSeekPos) {
                emit seekRequested(nextSeekPos);
                lastSeekPos = nextSeekPos;
            }
            seekThrottlePending = false;
        }
    });
}

void TimelineWidget::ensureInitialClip() {
    if (clips.isEmpty()) {
        Clip initialClip;
        initialClip.start = 0;
        initialClip.duration = totalDurationMs;
        initialClip.offset = 0;
        initialClip.isSelected = false;
        clips.append(initialClip);
        update();
    }
}

void TimelineWidget::setFps(double newFps) {
    if (newFps > 0) {
        fps = newFps;
        update();
    }
}

void TimelineWidget::setDuration(qint64 duration) {
    totalDurationMs = duration > 0 ? duration : 1;
    
    // If we only have one clip and it matches the old duration (or is fresh), update it
    if (clips.size() == 1 && clips[0].start == 0) {
        clips[0].duration = totalDurationMs;
    }
    
    update();
}

void TimelineWidget::setPosition(qint64 position) {
    // VISUAL DECOUPLING:
    // If user is scrubbing, IGNORE video player updates!
    // We trust the mouse position more than the delayed video position.
    if (isScrubbing) return;

    currentPosMs = position;
    update();
}

QList<TimelineWidget::Clip> TimelineWidget::getClips() const {
    return clips;
}

void TimelineWidget::requestSeek(qint64 target) {
    if (target < 0) target = 0;
    if (target > totalDurationMs) target = totalDurationMs;
    
    // Frame Snap (assuming 30fps default or detected)
    double frameDuration = 1000.0 / fps;
    long frameIndex = std::round(target / frameDuration);
    target = (qint64)(frameIndex * frameDuration);
    
    // VISUAL UPDATE: INSTANT (60fps)
    if (currentPosMs != target) {
        currentPosMs = target;
        update();
    }
    
    // BACKEND UPDATE: THROTTLED (10Hz)
    nextSeekPos = target;
    seekThrottlePending = true;
    if (!throttleTimer->isActive()) {
        throttleTimer->start();
    }
}

void TimelineWidget::splitAt(qint64 positionMs) {
    for (int i = 0; i < clips.size(); ++i) {
        Clip &clip = clips[i];
        if (positionMs > clip.start && positionMs < clip.end()) {
            // Split this clip
            qint64 firstPartDuration = positionMs - clip.start;
            qint64 remainingDuration = clip.duration - firstPartDuration;

            // Create new clip for the second part
            Clip newClip;
            newClip.start = positionMs;
            newClip.duration = remainingDuration;
            newClip.offset = clip.offset + firstPartDuration;
            newClip.isSelected = false; // logic: select the new part? User pref.

            // Adjust first clip
            clip.duration = firstPartDuration;

            // Insert new clip
            clips.insert(i + 1, newClip);
            
            update();
            return;
        }
    }
}

void TimelineWidget::deleteSelectedClip() {
    for (int i = 0; i < clips.size(); ++i) {
        if (clips[i].isSelected) {
            clips.removeAt(i);
            emit selectionChanged();
            update();
            return; // Delete one at a time or loop for multiple? Single for now.
        }
    }
}

bool TimelineWidget::hasSelection() const {
    for (const Clip &clip : clips) {
        if (clip.isSelected) return true;
    }
    return false;
}

bool TimelineWidget::isValidPosition(qint64 positionMs) const {
    for (const Clip &clip : clips) {
        if (positionMs >= clip.start && positionMs < clip.end()) {
            return true;
        }
    }
    return false;
}

qint64 TimelineWidget::getNextValidPosition(qint64 positionMs) const {
    qint64 closestNext = -1;
    
    for (const Clip &clip : clips) {
        if (clip.start > positionMs) {
            if (closestNext == -1 || clip.start < closestNext) {
                closestNext = clip.start;
            }
        }
    }
    return closestNext;
}

void TimelineWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        // Check for Selection
        qint64 clickTime = xToMs(event->pos().x());
        bool found = false;
        
        // Deselect all logic (simple version)
        bool selectionChangedFlag = false;
        for (Clip &c : clips) {
            if (c.isSelected) {
                c.isSelected = false;
                selectionChangedFlag = true;
            }
        }

        // Select clicked clip
        for (Clip &c : clips) {
            if (clickTime >= c.start && clickTime < c.end()) {
                c.isSelected = true;
                found = true;
                selectionChangedFlag = true;
                break;
            }
        }
        
        if (selectionChangedFlag) {
            emit selectionChanged();
        }

        isScrubbing = true; 
        emit scrubStarted(); // PAUSE
        requestSeek(clickTime);
        update();
    }
}

void TimelineWidget::mouseMoveEvent(QMouseEvent *event) {
    if (event->buttons() & Qt::LeftButton) {
        qint64 target = xToMs(event->pos().x());
        requestSeek(target);
    }
}

void TimelineWidget::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        // Final Seek - Force it to be exact
        qint64 target = xToMs(event->pos().x());
        
        // Ensure we emit the final position even if throttled previously
        emit seekRequested(target);
        lastSeekPos = target;
        
        seekThrottlePending = false;
        throttleTimer->stop();
        
        isScrubbing = false; 
        emit scrubEnded(); // RESUME
    }
}

qint64 TimelineWidget::xToMs(int x) {
    qint64 rawMs = (qint64)((double)x / width() * totalDurationMs);
    
    // Snap to frame
    if (fps > 0) {
        double frameDuration = 1000.0 / fps;
        int frameCount = qRound(rawMs / frameDuration);
        return (qint64)(frameCount * frameDuration);
    }
    return rawMs;
}

int TimelineWidget::msToX(qint64 ms) {
    if (totalDurationMs <= 0) return 0;
    return (int)((double)ms / totalDurationMs * width());
}

QString TimelineWidget::msToTimecode(qint64 ms) {
    qint64 totalSeconds = ms / 1000;
    qint64 totalFrames = (qint64)((ms / 1000.0) * fps);
    
    int hours = totalSeconds / 3600;
    int minutes = (totalSeconds % 3600) / 60;
    int seconds = totalSeconds % 60;
    int frames = totalFrames % (int)fps;
    
    return QString("%1:%2:%3:%4")
            .arg(hours, 2, 10, QChar('0'))
            .arg(minutes, 2, 10, QChar('0'))
            .arg(seconds, 2, 10, QChar('0'))
            .arg(frames, 2, 10, QChar('0'));
}

void TimelineWidget::paintEvent(QPaintEvent *event) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // Background
    painter.fillRect(rect(), QColor(30, 30, 30));

    int w = width();
    int h = height();
    int trackHeight = 40;
    int trackY = h / 2 - trackHeight / 2;

    // Draw Clips
    for (const Clip &clip : clips) {
        int xStart = msToX(clip.start);
        int xEnd = msToX(clip.end());
        int wClip = xEnd - xStart;
        
        // Ensure strictly non-overlapping visual seams
        if (wClip < 1) wClip = 1;

        QRect clipRect(xStart, trackY, wClip, trackHeight);
        
        // Clip Color
        QColor clipColor = clip.isSelected ? QColor(0, 120, 215) : QColor(60, 60, 60);
        QColor borderColor = clip.isSelected ? QColor(0, 200, 255) : QColor(100, 100, 100);

        painter.setBrush(clipColor);
        painter.setPen(QPen(borderColor, 1));
        painter.drawRoundedRect(clipRect, 4, 4);

        // Clip Label (Optional)
        // painter.setPen(Qt::white);
        // painter.drawText(clipRect, Qt::AlignCenter, "Clip");
    }

    // Ruler
    painter.setPen(QPen(Qt::white, 2));
    painter.drawLine(0, h - 25, w, h - 25);
    
    int tickStep = 20; 
    for (int x = 0; x < w; x += tickStep) {
        if (x % 100 == 0) {
            painter.setPen(QPen(Qt::white, 2));
            painter.drawLine(x, h - 25, x, h);
            qint64 ts = xToMs(x) / 1000;
            QString label = QString("%1:%2").arg(ts / 60, 2, 10, QChar('0')).arg(ts % 60, 2, 10, QChar('0'));
            painter.drawText(x + 5, h - 5, label);
        } else {
            painter.setPen(QPen(Qt::gray, 1));
            painter.drawLine(x, h - 15, x, h - 25);
        }
    }

    // Playhead
    int scrubberX = msToX(currentPosMs);
    QPen glowPen(QColor(0, 255, 255, 100), 4);
    painter.setPen(glowPen);
    painter.drawLine(scrubberX, 0, scrubberX, h);
    
    painter.setPen(QPen(Qt::white, 2));
    painter.drawLine(scrubberX, 0, scrubberX, h);
}
