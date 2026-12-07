#pragma once

#include <QMainWindow>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QVideoSink>
#include <QSlider>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QProcess>
#include <QDoubleSpinBox>
#include <QCheckBox>

#include "VideoView.h"

class QKeyEvent;

class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void openFile();
    void togglePlayback();
    void toggleClassic();
    void toggleCompare();
    void toggleFullscreen();
    void exportVideo();
    void exportRestoredAudio();
    void updatePosition(qint64 position);
    void updateDuration(qint64 duration);
    void seek(int value);
    void receiveFrame(const QVideoFrame &frame);

private:
    QMediaPlayer *m_player = nullptr;
    QAudioOutput *m_audio = nullptr;
    QVideoSink *m_sink = nullptr;
    VideoView *m_view = nullptr;
    QSlider *m_seek = nullptr;
    QLabel *m_status = nullptr;
    QPushButton *m_playButton = nullptr;
    QPushButton *m_classicButton = nullptr;
    QPushButton *m_exportButton = nullptr;
    QComboBox *m_aspectBox = nullptr;
    QComboBox *m_rotationBox = nullptr;
    QComboBox *m_exportAspectBox = nullptr;
    QComboBox *m_exportSizeBox = nullptr;
    QProcess *m_exportProcess = nullptr;
    QPushButton *m_restoreAudioButton = nullptr;
    QDoubleSpinBox *m_restoreFrequency = nullptr;
    QDoubleSpinBox *m_restorePhase = nullptr;
    QDoubleSpinBox *m_restoreCutoff = nullptr;
    QCheckBox *m_restoreOnVideoExport = nullptr;
    QCheckBox *m_lowpassEnabled = nullptr;
    QString m_currentFile;
    bool m_seeking = false;
    bool m_exporting = false;
    QString audioRestorationFilter() const;
    QString findFfmpeg();
};
