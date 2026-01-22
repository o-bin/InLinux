#ifndef EXPORTMANAGER_H
#define EXPORTMANAGER_H

#include <QObject>
#include <QString>
#include <QList>
#include <QPair>
#include <QRectF>

/**
 * @brief Facade for the Export subsystem.
 * Manages the high-level export process.
 */
class ExportManager : public QObject {
    Q_OBJECT
public:
    explicit ExportManager(QObject *parent = nullptr);

    struct ClipSegment {
        QString filePath;
        qint64 startMs; // Start time in the source file
        qint64 durationMs; // Duration to play
        QRectF cropRect; // Normalized Crop Layout
    };

    /**
     * @brief Starts the export process.
     * @param segments List of clips to export.
     * @param outputPath Full path to the output file.
     */
    void startExport(const QList<ClipSegment>& segments, const QString& outputPath);

signals:
    void exportStarted();
    void exportFinished(bool success, QString message);
    void progressChanged(int percentage);

private:
    void executeNextStep();
    void cleanUp();

    // Job State
    QList<QString> commands;
    QList<QString> descriptions;
    QString tempDir;
    int currentStepIndex;
    QString currentOutputPath; // For final check
};

#endif // EXPORTMANAGER_H
