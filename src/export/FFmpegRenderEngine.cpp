#include "FFmpegRenderEngine.h"
#include <QDebug>
#include <QTime>
#include <QDateTime>

FFmpegRenderEngine::FFmpegRenderEngine() {}

FFmpegRenderEngine::RenderJob FFmpegRenderEngine::generateSequentialJob(const QList<ExportManager::ClipSegment>& segments, const QString& outputPath) {
    RenderJob job;
    if (segments.isEmpty()) return job;

    // 1. Create unique temp directory name (user must create it, we just define path)
    QString tempDirName = "temp_render_" + QString::number(QDateTime::currentMSecsSinceEpoch());
    job.tempDir = tempDirName; // ExportManager will handle creation

    QString concatListContent;
    
    // 2. Generate commands for each segment
    for (int i = 0; i < segments.size(); ++i) {
        const auto& seg = segments[i];
        QString segName = QString("seg_%1.mp4").arg(i, 3, 10, QChar('0'));
        QString segPath = tempDirName + "/" + segName;

        // Command: Render slice
        // Using -ss before -i for fast seek (keyframe) then -ss after for precision is complex.
        // For simplicity and accuracy: -ss (start) -t (dur) -i (input) ... 
        // Note: -ss before -i is fast. If we re-encode, it's accurate enough for most.
        // But strict accuracy requires: -ss X -i ... but timestamps reset. 
        
        double startSec = seg.startMs / 1000.0;
        double durSec = seg.durationMs / 1000.0;
        
        // Re-encoding is mandatory to fix timestamps and format for concat
        // -preset ultrafast for speed on low end CPU
        // -crf 23 decent quality
        // -loglevel error to save RAM
        
        QString const videoFilters = [&]() {
            if (seg.cropRect.isValid() && !seg.cropRect.isEmpty() && 
                (seg.cropRect.width() < 0.99 || seg.cropRect.height() < 0.99)) 
            {
                // Logic: crop=w:h:x:y
                // w = iw * crop.width
                // h = ih * crop.height
                // x = iw * crop.x
                // y = ih * crop.y
                // THEN scale back to 1920:1080 (HD Standard for now) to simulate Zoom
                
                return QString("-vf \"crop=iw*%1:ih*%2:iw*%3:ih*%4,scale=1920:1080\"")
                    .arg(seg.cropRect.width())
                    .arg(seg.cropRect.height())
                    .arg(seg.cropRect.x())
                    .arg(seg.cropRect.y());
            }
            return QString("");
        }();

        QString cmd = QString("ffmpeg -y -loglevel error -ss %1 -t %2 -i \"%3\" %4 -c:v libx264 -preset ultrafast -crf 23 -c:a aac \"%5\"")
                        .arg(QString::number(startSec, 'f', 3))
                        .arg(QString::number(durSec, 'f', 3))
                        .arg(seg.filePath)
                        .arg(videoFilters)
                        .arg(segPath);
        
        RenderStep step;
        step.command = cmd;
        step.description = QString("Rendering segment %1/%2").arg(i+1).arg(segments.size());
        job.steps.append(step);
        
        concatListContent += QString("file '%1'\n").arg(segName);
    }

    // 3. Write concat list file
    QString listFile = tempDirName + "/list.txt";
    // We can't write the file here easily as this is a pure logic class? 
    // Actually we can, but it's better if the Command does it? 
    // No, standard `sh -c` can't easily write multiline.
    // Hack: We'll have ExportManager write the file.
    // BUT ExportManager needs the content.
    // Let's make a special step for "Write File".
    // OR: just have ExportManager do it.
    // Let's keep Engine simple: Engine returns the content, Manager writes it.
    
    // Better: Helper command to write file?
    // "printf '...' > file.txt" works in sh.
    // But content is large.
    
    // Let's add a "FileWrite" step type to RenderJob?
    // For now, let's assume ExportManager knows how to write the list.txt. 
    // We will cheat and make the LAST step the concat command, and we'll start with a "WriteList" step... 
    // actually, let's just make ExportManager write `list.txt`. 
    // The Engine should give the `concatListContent`.
    
    // Wait, I can't easily change RenderJob struct in .cpp file only.
    // I need to update .h again if I want to pass string content.
    // For V1 "Emergency Fix": 
    // Just use a shell one-liner to create the list file? 
    // `echo "file '...'" >> list.txt`
    
    RenderStep listStep;
    listStep.command = QString("CONCAT_LIST_GENERATION"); // Magic token
    listStep.description = concatListContent; // Pass content in description logic hack
    job.steps.append(listStep);

    // 4. Final Concat
    // -f concat -safe 0 -i list.txt -c copy output
    QString concatCmd = QString("ffmpeg -y -loglevel error -f concat -safe 0 -i \"%1/list.txt\" -c copy \"%2\"")
                            .arg(tempDirName)
                            .arg(outputPath);
                            
    RenderStep finalStep;
    finalStep.command = concatCmd;
    finalStep.description = "Merging segments...";
    job.steps.append(finalStep);
    
    return job;
}

QString FFmpegRenderEngine::formatTime(double seconds) {
    return QString::number(seconds, 'f', 3);
}
