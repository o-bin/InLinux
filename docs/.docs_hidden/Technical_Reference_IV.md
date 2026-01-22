# InLinux Technical Reference IV: Crop Module & Custom Renderer

## 1. Overview
The **Crop Module** has been upgraded to use a custom rendering pipeline. This moves away from the "Black Box" nature of `QVideoWidget` to a `QVideoSink`-based architecture, allowing for real-time frame manipulation.

## 2. Architecture

### 2.1 VideoRenderWidget (`src/ui/VideoRenderWidget.h`)
- **Type**: `QWidget`
- **Input**: `QVideoSink` (Connected to `QMediaPlayer`)
- **Rendering**: Uses `QPainter` in `paintEvent`.
- **Logic**:
    1. Receives `QVideoFrame` signal.
    2. Converts frame to `QImage`.
    3. Calculates source rectangle based on `m_cropRect` (Normalized 0.0-1.0).
    4. Calculates target rectangle to maintain aspect ratio (Letterboxing).
    5. Draws the specific source slice into the target area.

### 2.2 CropOverlay
- **Responsibility**: Remains the UI layer for selecting the region.
- **Coordination**:
    $$ NormalizedX = \frac{OverlayX}{WidgetWidth} $$
    $$ NormalizedW = \frac{OverlayWidth}{WidgetWidth} $$

### 2.3 Data Flow
`QMediaPlayer` -> (Frame) -> `QVideoSink` -> `VideoRenderWidget` -> `paintEvent()` -> `QPainter::drawImage(Crop)`

## 3. Extensibility
This architecture is the foundation for advanced video effects.
- **Hardware Acceleration**: Future versions can replace `QPainter` with `QOpenGLWidget` or `QRhi` for GPU-accelerated cropping and effects using the same `QVideoSink` input.
- **Filter Chain**: We can intercept the frame in `VideoRenderWidget` and pass it through a filter chain before rendering.
