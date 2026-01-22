#ifndef FFMPEGRENDERENGINE_H
#define FFMPEGRENDERENGINE_H

#include <QString>
#include <QList>
#include "ExportManager.h"

class FFmpegRenderEngine {
public:
    FFmpegRenderEngine();
    
    /**
     * @brief Generates the FFmpeg command line string to concatenate the segments.
     * Uses the 'concat demuxer' approach or 'filter_complex'.
     * For precise trimming, filter_complex is robust.
     */
    struct RenderStep {
        QString command;
        QString description;
    };

    struct RenderJob {
        QList<RenderStep> steps;
        QString tempDir; // To be cleaned up
    };
    
    /**
     * @brief Generates a sequential job to render segments one by one and concat.
     * Use this for low-memory environments.
     */
    RenderJob generateSequentialJob(const QList<ExportManager::ClipSegment>& segments, const QString& outputPath);
    
private:
    QString formatTime(double seconds);
};

#endif // FFMPEGRENDERENGINE_H
