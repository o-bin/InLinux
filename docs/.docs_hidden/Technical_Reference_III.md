# Technical Reference III: Export Subsystem

## Overview
The Export Subsystem is responsible for rendering the edited timeline into a single output video file. In alignment with the community-driven, modular philosophy of InLinux, this subsystem is decoupled from the UI and core timeline logic, utilizing an external rendering engine (FFmpeg) to ensure performance and flexibility.

## Architecture

The module is located in `src/export/` and consists of two primary components:

### 1. ExportManager (`src/export/ExportManager.h`)
This class acts as the **Facade** for the export process. It manages the interaction between the application and the rendering engine.
- **Responsibilities**:
    - Validates export requests.
    - Manages the lifecycle of the export process (Idle -> Exporting -> Finished).
    - Executes the actual export command via `QProcess` (invoking the underlying shell/OS command).
    - Reports progress and status back to the UI.

### 2. FFmpegRenderEngine (`src/export/FFmpegRenderEngine.h`)
This class is the **Logic Core** for command generation. It translates the abstract representation of the Timeline (clips, cuts, gaps) into a concrete, executable FFmpeg command string.
- **Responsibilities**:
    - Takes a list of `ClipSegment` objects (source path, start time, duration).
    - Generates complex filter graphs (e.g., `trim`, `setpts`, `concat`) to construct the final video.
    - Ensures A/V synchronization by handling audio and video streams in parallel.

## Data Flow

1.  **User Action**: User clicks "Export" in `MainWindow`.
2.  **Data Extraction**: `MainWindow` requests current clips from `TimelineWidget` via `getClips()`.
3.  **Transformation**: `MainWindow` converts these clips into `ExportManager::ClipSegment` structs (resolving offsets).
4.  **Command Generation**: `ExportManager` calls `FFmpegRenderEngine::generateCommand`.
    - Example Logic: "Take file A, trim 0-5s; Take file A, trim 10-15s; Concatenate them."
5.  **Execution**: `ExportManager` spawns a `QProcess` to run `ffmpeg`.
6.  **Completion**: On process exit, a signal `exportFinished` is emitted.

## Render Logic Details

We utilize the **Filter Complex** method for maximum precision:
```bash
ffmpeg -i source.mp4 -filter_complex "[0:v]trim=0:5,setpts=PTS-STARTPTS[v0];[0:a]atrim=0:5,asetpts=PTS-STARTPTS[a0];...[v0][a0]...concat=n=N:v=1:a=1[v][a]" output.mp4
```
This approach allows us to losslessly (logically) cut and re-assemble parts of the video without re-encoding the entire stream if we were using stream copy, BUT for frame-perfect cuts on non-keyframes, we default to re-encoding which `filter_complex` does implicitly unless specified otherwise. This ensures the output is exactly what the user saw in the preview.

## Future Extensibility
- **Render Job Queue**: `ExportManager` can be expanded to manage a queue of background jobs.
- **Codec Options**: Passes additional arguments to `FFmpegRenderEngine` to select codecs (H.264, VP9).
- **Transitions**: The `FFmpegRenderEngine` can inject transition filters (e.g., `fade`) between segments in the filter graph.
