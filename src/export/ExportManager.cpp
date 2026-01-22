#include "ExportManager.h"
#include "FFmpegRenderEngine.h"
#include <QProcess>
#include <QDebug>
#include <QFileInfo>
#include <QDir>
#include <QFile>

ExportManager::ExportManager(QObject *parent) : QObject(parent) {}

void ExportManager::startExport(const QList<ClipSegment>& segments, const QString& outputPath) {
    emit exportStarted();

    if (segments.isEmpty()) {
        emit exportFinished(false, "No segments to export.");
        return;
    }

    // Use Engine to generate sequential job
    FFmpegRenderEngine engine;
    auto job = engine.generateSequentialJob(segments, outputPath);
    
    // Initialize State
    this->tempDir = job.tempDir;
    this->commands.clear();
    this->descriptions.clear();
    this->currentStepIndex = 0;
    this->currentOutputPath = outputPath;

    // Unpack Job Steps
    for (const auto& step : job.steps) {
        commands.append(step.command);
        descriptions.append(step.description);
    }
    
    // Create Temp Directory
    QDir().mkpath(tempDir);
    
    qDebug() << "Starting Sequential Export. Steps:" << commands.size();
    
    executeNextStep();
}

void ExportManager::executeNextStep() {
    if (currentStepIndex >= commands.size()) {
        cleanUp();
        emit exportFinished(true, "Export completed successfully.");
        return;
    }
    
    QString cmd = commands[currentStepIndex];
    QString desc = descriptions[currentStepIndex];
    
    qDebug() << "Step" << currentStepIndex+1 << ":" << desc;
    emit progressChanged((int)((double)currentStepIndex / commands.size() * 100));

    // Special Handling for "CONCAT_LIST_GENERATION"
    if (cmd == "CONCAT_LIST_GENERATION") {
        QString content = desc; // We stuffed content here
        QString listPath = tempDir + "/list.txt";
        QFile f(listPath);
        if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
            f.write(content.toUtf8());
            f.close();
            currentStepIndex++;
            executeNextStep(); // Sync recurse for this instant step
            return;
        } else {
            cleanUp();
            emit exportFinished(false, "Failed to write temp list file.");
            return;
        }
    }
    
    QProcess *process = new QProcess(this);
    
    // OPTIMIZATION: Handle output asynchronously
    connect(process, &QProcess::readyReadStandardError, this, [process]() {
        process->readAllStandardError(); 
    });
    connect(process, &QProcess::readyReadStandardOutput, this, [process]() {
         process->readAllStandardOutput();
    });

    connect(process, &QProcess::finished, this, [this, process](int exitCode, QProcess::ExitStatus status) {
        process->deleteLater();
        if (status == QProcess::NormalExit && exitCode == 0) {
            currentStepIndex++;
            executeNextStep();
        } else {
            cleanUp();
            emit exportFinished(false, QString("Export failed at step %1: %2").arg(currentStepIndex+1).arg(descriptions[currentStepIndex]));
        }
    });

    QStringList args;
    args << "-c" << cmd;
    process->start("/bin/sh", args);
}

void ExportManager::cleanUp() {
    if (!tempDir.isEmpty()) {
        QDir dir(tempDir);
        dir.removeRecursively();
        qDebug() << "Cleaned up temp dir:" << tempDir;
    }
}
