#include "MainWindow.h"
#include "TimelineWidget.h"
#include "CropOverlay.h"
#include <QFileDialog>
#include <QStyle>
#include <QMediaMetaData>
#include <QDebug>
#include <QMessageBox>
#include <QProgressDialog>
#include "../export/ExportManager.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUi();
    
    // Initialize Media Player
    player = new QMediaPlayer(this);
    audioOutput = new QAudioOutput(this);
    player->setAudioOutput(audioOutput);
    
    // Safety check: Ensure videoWidget was created in setupUi
    if (videoWidget) {
        player->setVideoOutput(videoWidget->videoSink());
    }
    
    // Player -> Timeline
    connect(player, &QMediaPlayer::durationChanged, timelineWidget, &TimelineWidget::setDuration);
    connect(player, &QMediaPlayer::positionChanged, timelineWidget, &TimelineWidget::setPosition);
    connect(player, &QMediaPlayer::positionChanged, this, [this](qint64 pos) {
        if (timelineWidget) {
            timecodeLabel->setText(timelineWidget->msToTimecode(pos));
            
            // GAP/VISIBILITY LOGIC
            bool isValid = timelineWidget->isValidPosition(pos);
            
            // VISIBILITY: Mask video if in a gap (show black background)
            // Use Stack Index 0 (Video) or 1 (Black)
            int targetIndex = isValid ? 0 : 1;
            if (videoStack->currentIndex() != targetIndex) {
                 videoStack->setCurrentIndex(targetIndex);
            }

            // SKIPPING LOGIC (If playing)
            if (player->playbackState() == QMediaPlayer::PlayingState && !timelineWidget->isScrubbing) {
                if (!isValid) {
                    qint64 next = timelineWidget->getNextValidPosition(pos);
                    if (next != -1) {
                         // JUMP over the gap
                         player->setPosition(next);
                    } else {
                         // End of Timeline: PAUSE
                         player->pause();
                    }
                }
            }
        }
    });
    connect(player, &QMediaPlayer::metaDataChanged, this, [this]() {
        QVariant rate = player->metaData().value(QMediaMetaData::VideoFrameRate);
        if (rate.isValid() && rate.toDouble() > 0) {
            timelineWidget->setFps(rate.toDouble());
            qDebug() << "FPS Detected:" << rate.toDouble();
        } else {
            timelineWidget->setFps(30.0); // Fallback
            qDebug() << "FPS Not Detected, using default 30.0";
        }
    });
    
    // Timeline -> Player
    connect(timelineWidget, &TimelineWidget::seekRequested, player, &QMediaPlayer::setPosition);
    
    // Handle Pause-During-Scrub (SMART PAUSE)
    connect(timelineWidget, &TimelineWidget::scrubStarted, this, [this]() {
        if (player->playbackState() == QMediaPlayer::PlayingState) {
            wasPlaying = true;
            player->pause();
        } else {
            wasPlaying = false;
        }
    });
    
    connect(timelineWidget, &TimelineWidget::scrubEnded, this, [this]() {
        if (wasPlaying) {
            player->play();
        }
    });
}

MainWindow::~MainWindow() {
}

void MainWindow::setupUi() {
    centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // Video Preview Area (Dark background)
    // We use a QStackedWidget to seamlessly switch between the video output and a black screen (for gaps).
    // This prevents layout jumping that occurs when hiding the QVideoWidget directly.
    videoStack = new QStackedWidget(this);
    videoStack->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    // Index 0: Video Output Container
    QWidget *videoContainer = new QWidget(this);
    videoContainer->setStyleSheet("background-color: black;");
    
    QStackedLayout *containerLayout = new QStackedLayout(videoContainer);
    containerLayout->setStackingMode(QStackedLayout::StackAll);
    containerLayout->setContentsMargins(0, 0, 0, 0);
    
    videoWidget = new VideoRenderWidget(videoContainer);
    containerLayout->addWidget(videoWidget);
    
    // Reparent Overlay DIRECTLY to videoWidget to ensure it sits on top of the video surface
    cropOverlay = new CropOverlay(videoWidget); 
    cropOverlay->hide();
    
    // We don't add it to the layout because it's a child of videoWidget now.
    // We need to ensure it follows the size.
    videoWidget->installEventFilter(this);
    
    videoStack->addWidget(videoContainer); 


    // Index 1: Black Screen (Gap Mask)
    blackScreen = new QWidget(this);
    blackScreen->setStyleSheet("background-color: black;");
    videoStack->addWidget(blackScreen);

    videoStack->setCurrentIndex(0); // Start with video

    mainLayout->addWidget(videoStack, 4); // Stretch factor 4

    // Controls Container
    QWidget *controlsContainer = new QWidget(this);
    controlsContainer->setStyleSheet("background-color: #2b2b2b; color: white;");
    controlsContainer->setFixedHeight(200);
    QVBoxLayout *controlsLayout = new QVBoxLayout(controlsContainer);
    
    // Play Button Row
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    playButton = new QPushButton("Load Video", this); // Temporary text
    buttonLayout->addWidget(playButton);

    splitButton = new QPushButton("Split ][", this);
    buttonLayout->addWidget(splitButton);

    deleteButton = new QPushButton("Delete", this);
    deleteButton->setEnabled(false);
    buttonLayout->addWidget(deleteButton);
    
    exportButton = new QPushButton("Export", this);
    buttonLayout->addWidget(exportButton);

    // Crop Controls
    cropButton = new QPushButton("Crop", this);
    cropButton->setCheckable(true);
    buttonLayout->addWidget(cropButton);
    
    applyCropButton = new QPushButton("Apply", this);
    applyCropButton->setVisible(false);
    buttonLayout->addWidget(applyCropButton);

    // Timecode Display
    timecodeLabel = new QLabel("00:00:00:00", this);
    timecodeLabel->setStyleSheet("font-family: monospace; font-size: 16px; font-weight: bold; color: #00ff00; margin-left: 20px;");
    buttonLayout->addWidget(timecodeLabel);
    
    buttonLayout->addStretch();
    
    controlsLayout->addLayout(buttonLayout);

    // Timeline
    timelineWidget = new TimelineWidget(this);
    controlsLayout->addWidget(timelineWidget);

    mainLayout->addWidget(controlsContainer, 1); // Stretch factor 1

    // Initialize Export Manager
    exportManager = new ExportManager(this);
    
    // Progress Dialog
    progressDialog = new QProgressDialog("Exporting Video...", "Cancel", 0, 100, this);
    progressDialog->setWindowModality(Qt::WindowModal);
    progressDialog->reset(); // Hide initially
    progressDialog->close(); // Ensure hidden

    connect(exportManager, &ExportManager::exportStarted, this, [this]() {
        progressDialog->setLabelText("Exporting... Please wait.");
        progressDialog->setValue(0);
        progressDialog->show();
    });

    connect(exportManager, &ExportManager::progressChanged, progressDialog, &QProgressDialog::setValue);

    connect(exportManager, &ExportManager::exportFinished, this, [this](bool success, QString message) {
        progressDialog->reset(); // Hide
        if (success) {
            QMessageBox::information(this, "Export", message);
        } else {
            QMessageBox::critical(this, "Export Failed", message);
        }
    });
    
    // Cancel button connection (Optional for V2, but good to have safety)
    connect(progressDialog, &QProgressDialog::canceled, this, [this](){
        // TODO: Implement cancel in ExportManager if desired.
        // For now, closing dialog doesn't kill process immediately in backend V1.
    });

    // Connect Export Button

    // Connect Export Button
    connect(exportButton, &QPushButton::clicked, this, [this]() {
        // Pausing before export is good practice
        if (player->playbackState() == QMediaPlayer::PlayingState) {
            player->pause();
            playButton->setText("Play");
        }

        // 1. Get Segments from Timeline
        QList<TimelineWidget::Clip> timelineClips = timelineWidget->getClips();
        
        // 2. Convert to Export Segments
        QList<ExportManager::ClipSegment> segments;
        QString sourceFile = player->source().toLocalFile(); // Assuming single source for now
        
        if (sourceFile.isEmpty()) {
            QMessageBox::warning(this, "Export", "No video loaded to export.");
            return;
        }

        for (const auto& clip : timelineClips) {
             ExportManager::ClipSegment seg;
             seg.filePath = sourceFile;
             seg.startMs = clip.start + clip.offset; // Logic: clip.start is timeline position. 
             // Wait, TimelineWidget logic for 'offset' says: "Offset into the source media".
             // But 'start' is position IN TIMELINE. 
             // If I have a clip that starts at T=10s on timeline, but it plays the video from 0s, offset is 0?
             // Actually, the current Split logic in TimelineWidget sets:
             // newClip.offset = clip.offset + firstPartDuration;
             // This suggests offset is indeed the start time in the SOURCE video.
             
             // However, `FFmpegRenderEngine` expects `startMs` which names implies "start time in source".
             // Correct. 
             // BUT, `clip.start` is strictly where it sits on the timeline.
             // We need to pass the segment of the source file.
             // Source Start = clip.offset.
             // Duration = clip.duration.
             
             seg.startMs = clip.offset; 
             seg.durationMs = clip.duration;
             seg.cropRect = videoWidget->getCropRect(); // <--- Crop for this segment from Global State
             segments.append(seg);
        }

        // 3. File Dialog
        // Suggest a default name to avoid empty/generic issues
        QString defaultName = QFileInfo(sourceFile).dir().filePath("export_" + QFileInfo(sourceFile).fileName());
        
        QString outputPath = QFileDialog::getSaveFileName(this, "Export Video", defaultName, "Video Files (*.mp4 *.mkv)");
        if (!outputPath.isEmpty()) {
             // Ensure extension
             if (!outputPath.endsWith(".mp4", Qt::CaseInsensitive) && !outputPath.endsWith(".mkv", Qt::CaseInsensitive)) {
                 outputPath += ".mp4";
             }
             
             // CRITICAL: Prevent overwriting the source file!
             if (QFileInfo(sourceFile).absoluteFilePath() == QFileInfo(outputPath).absoluteFilePath()) {
                 QMessageBox::critical(this, "Export Error", "Cannot export to the same file as the source video.\nPlease choose a different filename or location.");
                 return;
             }

             exportManager->startExport(segments, outputPath);
        }
    });

    // Connect Play/Load button
    connect(playButton, &QPushButton::clicked, this, [this]() {
        if (player->playbackState() == QMediaPlayer::PlayingState) {
            player->pause();
            playButton->setText("Play");
        } else if (player->source().isEmpty()) {
            QString fileName = QFileDialog::getOpenFileName(this, "Open Video", "", "Video Files (*.mp4 *.avi *.mkv *.webm)");
            if (!fileName.isEmpty()) {
                player->setSource(QUrl::fromLocalFile(fileName));
                player->play();
                playButton->setText("Pause");
            }
        } else {
            player->play();
            playButton->setText("Pause");
        }
    });

    // Connect Split/Delete
    connect(splitButton, &QPushButton::clicked, this, [this]() {
        // Split at current PLAYER position (which is synced visually)
        timelineWidget->splitAt(player->position());
    });

    connect(deleteButton, &QPushButton::clicked, timelineWidget, &TimelineWidget::deleteSelectedClip);

    connect(timelineWidget, &TimelineWidget::selectionChanged, this, [this]() {
        deleteButton->setEnabled(timelineWidget->hasSelection());
    });
    
    // Connect Crop Logic
    connect(cropButton, &QPushButton::clicked, this, &MainWindow::toggleCropMode);
    connect(applyCropButton, &QPushButton::clicked, this, &MainWindow::applyCrop);
    connect(cropOverlay, &CropOverlay::cropChanged, this, &MainWindow::onCropChanged);
}

void MainWindow::toggleCropMode() {
    isCropMode = !isCropMode;
    cropButton->setChecked(isCropMode);
    
    if (isCropMode) {
        // Reset and Show Overlay
        cropOverlay->raise(); // Ensure on top
        cropOverlay->resize(videoWidget->size());
        cropOverlay->reset();
        cropOverlay->show();
        
        applyCropButton->setVisible(true);
        applyCropButton->setEnabled(true);
    } else {
        cropOverlay->hide();
        applyCropButton->setVisible(false);
    }
}

void MainWindow::onCropChanged(const QRect &rect) {
    Q_UNUSED(rect);
    // Optional debug or status update
    // qDebug() << "Crop Rect:" << rect;
}

// Event filter to handle video widget resizing
bool MainWindow::eventFilter(QObject *watched, QEvent *event) {
    if (watched == videoWidget && event->type() == QEvent::Resize) {
        if (cropOverlay && cropOverlay->isVisible()) {
            cropOverlay->resize(videoWidget->size());
            cropOverlay->reset(); // Optional: Reset crop rect if window changes size? Or better, let it stay relative?
                                  // For now, let's keep it simple.
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::applyCrop() {
    // REAL Real-time Crop Implementation
    
    QRect overlayRect = cropOverlay->getCropRect();
    QSize widgetSize = videoWidget->size();
    
    if (overlayRect.isEmpty() || widgetSize.isEmpty()) return;
    
    // Convert Pixel Rect (Overlay) to Normalized Rect (0.0 - 1.0)
    double nx = static_cast<double>(overlayRect.x()) / widgetSize.width();
    double ny = static_cast<double>(overlayRect.y()) / widgetSize.height();
    double nw = static_cast<double>(overlayRect.width()) / widgetSize.width();
    double nh = static_cast<double>(overlayRect.height()) / widgetSize.height();
    
    QRectF normalizedCrop(nx, ny, nw, nh);
    
    // Apply to Renderer
    videoWidget->setCropRect(normalizedCrop);
    
    // Exit mode
    if (isCropMode) {
        toggleCropMode();
    }
    
    // Optional: Visual confirmation ?
    // QMessageBox::information(this, "Crop", QString("Crop Applied: %1, %2").arg(nx).arg(ny));
}
