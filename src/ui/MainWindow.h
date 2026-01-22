#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVBoxLayout>
#include <QPushButton>
// #include <QtMultimediaWidgets/QVideoWidget> // Removed
#include "VideoRenderWidget.h"
#include <QMediaPlayer>
#include <QAudioOutput>

#include <QLabel>

class TimelineWidget; // Forward declaration
class ExportManager; // Forward declaration
class CropOverlay; // Forward declaration
class QProgressDialog;

#include <QStackedWidget>
#include <QStackedLayout>

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    
protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void setupUi();

    // UI Components
    QWidget *centralWidget;
    QVBoxLayout *mainLayout;
    
    // Video Area
    QStackedWidget *videoStack;
    VideoRenderWidget *videoWidget; // Using custom renderer
    QWidget *blackScreen;
    
    TimelineWidget *timelineWidget;
    QPushButton *playButton;
    QPushButton *splitButton;
    QPushButton *deleteButton;
    QPushButton *exportButton;
    QLabel *timecodeLabel;
    
    // Media Components
    QMediaPlayer *player;
    QAudioOutput *audioOutput;
    
    ExportManager *exportManager;
    QProgressDialog *progressDialog;

    bool wasPlaying = false; // State persistence
    
    // Crop Feature
    CropOverlay *cropOverlay;
    QPushButton *cropButton;
    QPushButton *applyCropButton;
    bool isCropMode = false;
    
    void toggleCropMode();
    void applyCrop();
    void onCropChanged(const QRect &rect);
};

#endif // MAINWINDOW_H
