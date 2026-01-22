# InLinux Technical Reference

This document provides a detailed technical overview of the InLinux video editor project. It covers the architecture, core components, and the optimization strategies used to achieve high-performance timeline scrubbing.

## 1. Architecture Overview

InLinux is built using **Qt 6** and **C++**. It utilizes the `QtMultimedia` module for video playback, leveraging the system's underlying media backend (GStreamer on Linux) for decoding.

### Core Technology Stack
- **Languages**: C++17
- **Framework**: Qt 6.8+ (Widgets & Multimedia)
- **Build System**: CMake

### Structural Design
The application follows a standard modular UI architecture:
- **`MainWindow`**: Acts as the central controller. It manages the `QMediaPlayer`, handles file operations, and coordinates communication between the video output and the timeline.
- **`TimelineWidget`**: A highly custom `QWidget` that draws the timeline ruler, handles mouse input for scrubbing, and implements the performance-critical throttling logic.
- **`VideoRenderWidget`**: A custom rendering engine (replacing `QVideoWidget`) that uses `QVideoSink` to receive frames and `QPainter` to render them. This architecture enables real-time pixel manipulation, such as cropping.

---

## 2. Key Optimization: Smart Pause-Scrubbing

The defining feature of InLinux's timeline is the "Smart Pause-Scrubbing" strategy, designed to eliminate UI lag caused by heavy video decoding during rapid mouse movements.

### The Problem
Seeking in compressed video formats (like H.264/H.265) is computationally expensive because the decoder must find the nearest "Keyframe" (I-frame) and decode all subsequent frames to reach the target timestamp. Doing this at 60Hz (every 16ms) while dragging the mouse overwhelms the playback engine, causing the UI to freeze or stutter.

### The Solution Strategy
We implemented a three-tier optimization strategy:

#### A. Visual Decoupling (Instant Feedback)
The `TimelineWidget` allows its internal visual state (`currentPosMs`) to be updated strictly by mouse input, **independent** of the actual video player's position.
- **Mechanism**: When the user drags the mouse, `TimelineWidget::paintEvent` uses the local `currentPosMs` variable to draw the scrubber. This ensures the UI updates at the screen's refresh rate (60fps+), regardless of whether the video player is lagging.

#### B. Aggressive Throttling (10Hz)
While the UI updates instantly, seeking commands sent to the `QMediaPlayer` are drastically reduced to avoid "flooding" the decoder.
- **Mechanism**: A `QTimer` inside `TimelineWidget` runs at 10Hz (every 100ms). Seeking requests are coalesced: intermediate positions are discarded, and only the most recent target is sent to the backend when the timer ticks. This prevents the "seek storm" that kills performance.

#### C. Pause-While-Scrubbing
To further reduce load, playback is automatically paused when scrubbing begins.
- **Mechanism**:
  1. **`mousePressEvent`**: Emits `scrubStarted`. `MainWindow` pauses the player.
  2. **`mouseReleaseEvent`**: Emits `scrubEnded`. `MainWindow` resumes playback if it was previously active.

---

## 3. Component Reference

### `MainWindow`
The main application window.
- **Responsibilities**:
    - Initializes the UI layout.
    - Manages `QMediaPlayer` and `QAudioOutput`.
    - Handles file loading (`QFileDialog`).
    - Connects `TimelineWidget` signals to Player slots.

**Key Methods**:
- `setupUi()`: Builds the visual hierarchy.
- `connect(...)`: Maps `timelineWidget->seekRequested` to `player->setPosition`.

### `TimelineWidget`
A custom widget responsible for all timeline interactions.
- **Responsibilities**:
    - Renders the Ruler (Time ticks) and Scrubber head.
    - Calculates `Pixel <-> Millisecond` conversions based on video Duration and FPS.
    - Manages the Throttling Timer.

**Key Signals**:
- `seekRequested(qint64 ms)`: Emitted at max 10Hz during drag, or instantly on release.
- `scrubStarted()`: Emitted on `mousePress`.
- `scrubEnded()`: Emitted on `mouseRelease`.

**Key Variables**:
- `fps`: Used to calculate exact frame boundaries for "Snapping".
- `throttleTimer`: The gatekeeper for seeking signals.

---

## 4. Signal Flow Diagram

```mermaid
sequenceDiagram
    participant User
    participant Timeline (UI)
    participant Timer (Throttle)
    participant MainWindow
    participant Player (Backend)

    User->>Timeline: Mouse Press (Start Scrub)
    Timeline->>MainWindow: emit scrubStarted()
    MainWindow->>Player: pause()
    
    loop Dragging (High Speed)
        User->>Timeline: Mouse Move
        Timeline->>Timeline: repaint() (Instant Visual Update)
        Timeline->>Timer: store nextSeekPos
    end
    
    loop Every 100ms (10Hz)
        Timer->>Timeline: timeout()
        Timeline->>MainWindow: emit seekRequested(pos)
        MainWindow->>Player: setPosition(pos)
    end
    
    User->>Timeline: Mouse Release
    Timeline->>MainWindow: emit seekRequested(Final Pos)
    Timeline->>MainWindow: emit scrubEnded()
    MainWindow->>Player: play() (If was playing)
```
