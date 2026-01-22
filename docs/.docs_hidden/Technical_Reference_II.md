# Technical Reference II: Timeline Editing Module

## Overview
This document details the implementation of the non-monolithic timeline editing system, focusing on the Split and Delete functionalities.

## Architecture Support
The `TimelineWidget` has been refactored to support a modular `Clip` structure, moving away from a single monolithic time-bar.

### Clip Structure
```cpp
struct Clip {
    qint64 start;    // Start time in timeline (ms)
    qint64 duration; // Duration of this specific clip segment (ms)
    qint64 offset;   // Offset into the source media (ms)
    bool isSelected; // Selection state
};
```
This structure allows for non-destructive editing (via `offset` and `duration`) and enables multiple segments to exist on the same track.

## Modules & Logic

### Split Functionality (`splitAt`)
The split operation performs a non-destructive cut on the selected clip (or clip under playhead).
1.  **Identification**: The system iterates through clips to find one intersecting the timestamp.
2.  **Segmentation**: 
    - The original clip is shortened (`duration` reduced).
    - A new clip is created starting at the split point.
    - The new clip's `offset` is adjusted to maintain frame continuity.
3.  **Visual Feedback**: The timeline repaints immediately to show the two distinct segments.

### Delete Functionality (`deleteSelectedClip`)
Removes the currently selected clip from the active list.
- This creates a void in the timeline (silence/black).
- Future implementations can add "Ripple Delete" to automatically close gaps.

### Visual Decoupling
To ensure high performance:
- **Rendering**: Clips are drawn based on cached geometry (`xToMs` / `msToX`).
- **Throttling**: Playback seeking uses a 10Hz throttle to prevent overwhelming the media backend, while visual scrubbing remains 60fps+ instant.

### Playback Synchronization (Gap Skipping)
To ensure the media preview accurately reflects the timeline (e.g., skipping deleted sections):
- **Mechanism**: The `MainWindow` acts as a playback "scheduler" listening to `QMediaPlayer::positionChanged`.
- **Logic**:
    1. Checks if the current `pos` is valid in the timeline via `TimelineWidget::isValidPosition(pos)`.
    2. If invalid (Gap), queries `TimelineWidget::getNextValidPosition(pos)`.
    3. Forces the player to seek (`player->setPosition`) to the next valid start time.
    4. **Gap Masking**: If the playhead is in a gap (before the jump happens or during scrubbing), the `QVideoWidget` visibility is toggled off, rendering a black screen to correctly simulate "empty" timeline space.
- **Result**: Deleted clips result in an immediate skip during playback, providing a WYSIWYG editing experience.

## Usage
- **Split**: Click the `][` button while the playhead is over a clip.
- **Delete**: Select a clip segment (click it) and press the `Delete` button.
