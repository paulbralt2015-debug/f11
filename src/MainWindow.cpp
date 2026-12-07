#include "MainWindow.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QWidget>
#include <QKeyEvent>
#include <QVideoFrame>
#include <QUrl>
#include <QStandardPaths>
#include <QMessageBox>
#include <QFile>
#include <QDir>
#include <QDoubleSpinBox>
#include <QCheckBox>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle("Classic Video Player");
    setStyleSheet(R"(
        QMainWindow, QWidget { background:#17191d; color:#eeeeee; }
        QPushButton, QComboBox { background:#30343b; border:1px solid #484e58; padding:7px 11px; border-radius:4px; }
        QPushButton:hover, QComboBox:hover { background:#414852; }
        QSlider::groove:horizontal { height:5px; background:#444b55; }
        QSlider::handle:horizontal { background:#d7dce4; width:13px; margin:-5px 0; border-radius:6px; }
        QComboBox QAbstractItemView { background:#30343b; selection-background-color:#505966; }
    )");

    m_player = new QMediaPlayer(this);
    m_audio = new QAudioOutput(this);
    m_sink = new QVideoSink(this);
    m_player->setAudioOutput(m_audio);
    m_player->setVideoOutput(m_sink);
    m_audio->setVolume(0.8);

    m_exportProcess = new QProcess(this);

    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(8);

    m_view = new VideoView(central);
    layout->addWidget(m_view, 1);

    m_seek = new QSlider(Qt::Horizontal, central);
    m_seek->setRange(0, 0);
    layout->addWidget(m_seek);

    auto *controls = new QHBoxLayout;
    auto *open = new QPushButton("Ouvrir", central);
    m_playButton = new QPushButton("Lecture", central);
    m_classicButton = new QPushButton("Classic : ON (TAB)", central);
    auto *compare = new QPushButton("Comparer", central);
    m_aspectBox = new QComboBox(central);
    m_aspectBox->addItem("Ratio : Auto", int(VideoView::AspectMode::Auto));
    m_aspectBox->addItem("Ratio : 4:3", int(VideoView::AspectMode::FourThree));
    m_aspectBox->addItem("Ratio : 16:9", int(VideoView::AspectMode::SixteenNine));
    m_aspectBox->addItem("Ratio : Étendu", int(VideoView::AspectMode::Stretch));
    auto *fullscreen = new QPushButton("Plein écran (F11)", central);
    m_exportButton = new QPushButton("Exporter la vidéo", central);
    m_rotationBox = new QComboBox(central);
    m_rotationBox->addItem("Rotation : 0°", 0);
    m_rotationBox->addItem("Rotation : 90°", 90);
    m_rotationBox->addItem("Rotation : 180°", 180);
    m_rotationBox->addItem("Rotation : 270°", 270);
    m_rotationBox->setToolTip("Rotation réelle appliquée aux pixels pendant l'export MP4");
    m_exportAspectBox = new QComboBox(central);
    m_exportAspectBox->addItem("Image : Original", "original");
    m_exportAspectBox->addItem("Image : 4:3", "4:3");
    m_exportAspectBox->addItem("Image : 16:9", "16:9");
    m_exportAspectBox->addItem("Image : 1:1", "1:1");
    m_exportSizeBox = new QComboBox(central);
    m_exportSizeBox->addItem("Taille : Source", "source");
    m_exportSizeBox->addItem("Taille : 480p", "480");
    m_exportSizeBox->addItem("Taille : 720p", "720");
    m_exportSizeBox->addItem("Taille : 1080p", "1080");
    m_exportSizeBox->addItem("Taille : 1440p", "1440");
    m_exportSizeBox->addItem("Taille : 2160p", "2160");
    m_status = new QLabel("Aucune vidéo ouverte", central);

    controls->addWidget(open);
    controls->addWidget(m_playButton);
    controls->addWidget(m_classicButton);
    controls->addWidget(compare);
    controls->addWidget(m_aspectBox);
    controls->addWidget(m_rotationBox);
    controls->addWidget(m_exportAspectBox);
    controls->addWidget(m_exportSizeBox);
    controls->addWidget(fullscreen);
    controls->addWidget(m_exportButton);
    controls->addStretch();
    controls->addWidget(m_status);
    layout->addLayout(controls);

    // Analog audio spectral-inversion restoration controls.
    auto *audioRestore = new QHBoxLayout;
    auto *audioLabel = new QLabel("Restauration audio 12,8 kHz :", central);
    m_restoreFrequency = new QDoubleSpinBox(central);
    m_restoreFrequency->setRange(10000.0, 16000.0);
    m_restoreFrequency->setDecimals(1);
    m_restoreFrequency->setSingleStep(10.0);
    m_restoreFrequency->setValue(12800.0);
    m_restoreFrequency->setSuffix(" Hz");
    m_restoreFrequency->setToolTip("Fréquence de la porteuse de démodulation");
    m_restorePhase = new QDoubleSpinBox(central);
    m_restorePhase->setRange(-180.0, 180.0);
    m_restorePhase->setDecimals(1);
    m_restorePhase->setValue(0.0);
    m_restorePhase->setSuffix("°");
    m_restorePhase->setToolTip("Phase de la porteuse (à ajuster selon l'enregistrement)");
    m_restoreCutoff = new QDoubleSpinBox(central);
    m_restoreCutoff->setRange(3000.0, 12000.0);
    m_restoreCutoff->setDecimals(0);
    m_restoreCutoff->setSingleStep(250.0);
    m_restoreCutoff->setValue(10000.0);
    m_restoreCutoff->setSuffix(" Hz");
    m_restoreCutoff->setToolTip("Fréquence de coupure du filtre passe-bas");
    m_lowpassEnabled = new QCheckBox("Activer le passe-bas", central);
    m_lowpassEnabled->setChecked(true);
    m_lowpassEnabled->setToolTip("Active le filtre passe-bas après la démodulation audio");
    m_restoreOnVideoExport = new QCheckBox("Appliquer à l'export vidéo", central);
    m_restoreAudioButton = new QPushButton("Exporter audio restauré", central);
    audioRestore->addWidget(audioLabel);
    audioRestore->addWidget(m_restoreFrequency);
    audioRestore->addWidget(new QLabel("Phase :", central));
    audioRestore->addWidget(m_restorePhase);
    audioRestore->addWidget(new QLabel("Passe-bas :", central));
    audioRestore->addWidget(m_restoreCutoff);
    audioRestore->addWidget(m_lowpassEnabled);
    audioRestore->addWidget(m_restoreOnVideoExport);
    audioRestore->addWidget(m_restoreAudioButton);
    audioRestore->addStretch();
    layout->addLayout(audioRestore);

    setCentralWidget(central);

    connect(open, &QPushButton::clicked, this, &MainWindow::openFile);
    connect(m_playButton, &QPushButton::clicked, this, &MainWindow::togglePlayback);
    connect(m_classicButton, &QPushButton::clicked, this, &MainWindow::toggleClassic);
    connect(compare, &QPushButton::clicked, this, &MainWindow::toggleCompare);
    connect(fullscreen, &QPushButton::clicked, this, &MainWindow::toggleFullscreen);
    connect(m_exportButton, &QPushButton::clicked, this, &MainWindow::exportVideo);
    connect(m_restoreAudioButton, &QPushButton::clicked, this, &MainWindow::exportRestoredAudio);
    connect(m_aspectBox, &QComboBox::currentIndexChanged, this, [this](int index) {
        m_view->setAspectMode(static_cast<VideoView::AspectMode>(m_aspectBox->itemData(index).toInt()));
    });
    connect(m_player, &QMediaPlayer::positionChanged, this, &MainWindow::updatePosition);
    connect(m_player, &QMediaPlayer::durationChanged, this, &MainWindow::updateDuration);
    connect(m_seek, &QSlider::sliderPressed, this, [this] { m_seeking = true; });
    connect(m_seek, &QSlider::sliderReleased, this, [this] {
        m_seeking = false;
        seek(m_seek->value());
    });
    connect(m_seek, &QSlider::sliderMoved, this, &MainWindow::seek);
    connect(m_sink, &QVideoSink::videoFrameChanged, this, &MainWindow::receiveFrame);
    connect(m_player, &QMediaPlayer::playbackStateChanged, this,
            [this](QMediaPlayer::PlaybackState state) {
        m_playButton->setText(state == QMediaPlayer::PlayingState ? "Pause" : "Lecture");
    });
    connect(m_player, &QMediaPlayer::errorOccurred, this,
            [this](QMediaPlayer::Error, const QString &message) {
        m_status->setText("Erreur : " + message);
    });

    connect(m_exportProcess, &QProcess::readyReadStandardError, this, [this] {
        const QString output = QString::fromLocal8Bit(m_exportProcess->readAllStandardError()).trimmed();
        if (!output.isEmpty())
            m_status->setText("Export en cours… " + output.right(100));
    });
    connect(m_exportProcess, qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
            this, [this](int exitCode, QProcess::ExitStatus) {
        m_exporting = false;
        m_exportButton->setEnabled(true);
        m_restoreAudioButton->setEnabled(true);
        if (exitCode == 0) {
            m_status->setText("Export terminé");
            QMessageBox::information(this, "Export terminé", "Le fichier a été exporté avec succès.");
        } else {
            m_status->setText("Échec de l'export (code " + QString::number(exitCode) + ")");
            QMessageBox::warning(this, "Export audio/vidéo",
                "FFmpeg n'a pas pu terminer l'export. Vérifie le fichier source et les codecs FFmpeg.");
        }
    });
    connect(m_exportProcess, &QProcess::errorOccurred, this, [this](QProcess::ProcessError) {
        if (m_exporting) {
            m_exporting = false;
            m_exportButton->setEnabled(true);
            m_restoreAudioButton->setEnabled(true);
            QMessageBox::critical(this, "FFmpeg introuvable",
                "Impossible de démarrer FFmpeg. Installe FFmpeg ou sélectionne ffmpeg.exe dans la fenêtre suivante.");
        }
    });
}

void MainWindow::openFile()
{
    const QString file = QFileDialog::getOpenFileName(
        this, "Ouvrir une vidéo", QString(),
        "Vidéos (*.mp4 *.mkv *.avi *.mov *.wmv *.webm *.mpeg *.mpg *.m4v *.ts);;Tous les fichiers (*.*)");
    if (file.isEmpty())
        return;

    m_currentFile = file;
    m_player->setSource(QUrl::fromLocalFile(file));
    m_player->play();
    m_status->setText(QFileInfo(file).fileName());
}

void MainWindow::togglePlayback()
{
    if (m_player->playbackState() == QMediaPlayer::PlayingState)
        m_player->pause();
    else
        m_player->play();
}

void MainWindow::toggleClassic()
{
    m_view->setClassicEnabled(!m_view->classicEnabled());
    m_classicButton->setText(m_view->classicEnabled()
                                 ? "Classic : ON (TAB)"
                                 : "Classic : OFF (TAB)");
}

void MainWindow::toggleCompare()
{
    m_view->setCompareEnabled(!m_view->compareEnabled());
}

void MainWindow::toggleFullscreen()
{
    isFullScreen() ? showNormal() : showFullScreen();
}

void MainWindow::exportVideo()
{
    if (m_currentFile.isEmpty()) {
        QMessageBox::information(this, "Export vidéo", "Ouvre d'abord une vidéo.");
        return;
    }
    if (m_exporting)
        return;

    QString ffmpeg = QStandardPaths::findExecutable("ffmpeg");
    if (ffmpeg.isEmpty()) {
        ffmpeg = QFileDialog::getOpenFileName(this, "Sélectionner ffmpeg.exe", QString(),
                                               "FFmpeg (ffmpeg.exe);;Tous les fichiers (*.*)");
        if (ffmpeg.isEmpty())
            return;
    }

    const QString suggested = QFileInfo(m_currentFile).completeBaseName() + "_classic.mp4";
    const QString output = QFileDialog::getSaveFileName(this, "Exporter la vidéo traitée",
        QFileInfo(m_currentFile).absolutePath() + QDir::separator() + suggested,
        "Vidéo MP4 (*.mp4)");
    if (output.isEmpty())
        return;

    // Offline NTSC-inspired video pass. Audio can optionally be restored
    // from 12.8 kHz spectral inversion during the same export.
    QStringList args;
    args << "-y" << "-i" << m_currentFile
         << "-map" << "0:v:0" << "-map" << "0:a?";

    QStringList videoFilters;
    // Rotate actual video pixels during export, not only the preview.
    const int rotation = m_rotationBox->currentData().toInt();
    if (rotation == 90)
        videoFilters << "transpose=clock";
    else if (rotation == 180)
        videoFilters << "hflip,vflip";
    else if (rotation == 270)
        videoFilters << "transpose=cclock";

    if (m_view->classicEnabled()) {
        videoFilters << "format=yuv444p,chromashift=cbh=1:crh=-1,eq=contrast=1.06:saturation=0.90:gamma=0.98,noise=alls=2:allf=t+u";
    }
    const QString aspect = m_exportAspectBox->currentData().toString();
    if (aspect == "4:3")
        videoFilters << "crop='if(gte(iw/ih,4/3),ih*4/3,iw)':'if(gte(iw/ih,4/3),ih,iw/(4/3))'";
    else if (aspect == "16:9")
        videoFilters << "crop='if(gte(iw/ih,16/9),ih*16/9,iw)':'if(gte(iw/ih,16/9),ih,iw/(16/9))'";
    else if (aspect == "1:1")
        videoFilters << "crop='min(iw,ih)':'min(iw,ih)'";

    const QString size = m_exportSizeBox->currentData().toString();
    if (size != "source")
        videoFilters << QString("scale=-2:%1").arg(size.toInt());
    videoFilters << "format=yuv420p";
    args << "-vf" << videoFilters.join(",");

    args << "-c:v" << "libx264" << "-preset" << "medium" << "-crf" << "18";
    if (m_restoreOnVideoExport->isChecked()) {
        args << "-af" << audioRestorationFilter()
             << "-c:a" << "aac" << "-b:a" << "192k";
    } else {
        args << "-c:a" << "copy";
    }
    args << "-movflags" << "+faststart" << output;

    m_exporting = true;
    m_exportButton->setEnabled(false);
    m_restoreAudioButton->setEnabled(false);
    m_status->setText("Export vidéo en cours…");
    m_exportProcess->start(ffmpeg, args);
}

QString MainWindow::findFfmpeg()
{
    QString ffmpeg = QStandardPaths::findExecutable("ffmpeg");
    if (ffmpeg.isEmpty()) {
        ffmpeg = QFileDialog::getOpenFileName(this, "Sélectionner ffmpeg.exe", QString(),
                                               "FFmpeg (ffmpeg.exe);;Tous les fichiers (*.*)");
    }
    return ffmpeg;
}

QString MainWindow::audioRestorationFilter() const
{
    // Synchronous heterodyne: multiply each channel by a regenerated carrier,
    // then low-pass the sum product to recover the baseband audio.
    const double frequency = m_restoreFrequency->value();
    const double phaseRadians = m_restorePhase->value() * 3.14159265358979323846 / 180.0;
    const double cutoff = m_restoreCutoff->value();
    const QString expression = QString("2*val(ch)*cos(2*PI*%.3f*t+%.6f)")
                                   .arg(frequency, 0, 'f', 3)
                                   .arg(phaseRadians, 0, 'f', 6);
    QStringList filters;
    filters << "aresample=48000"
            << QString("aeval=exprs=%1:c=same").arg(expression);
    if (m_lowpassEnabled->isChecked())
        filters << QString("lowpass=f=%1:p=2").arg(cutoff, 0, 'f', 0);
    filters << "alimiter=limit=0.95";
    return filters.join(",");
}

void MainWindow::exportRestoredAudio()
{
    if (m_currentFile.isEmpty()) {
        QMessageBox::information(this, "Restauration audio", "Ouvre d'abord une vidéo contenant une piste audio.");
        return;
    }
    if (m_exporting)
        return;

    const QString ffmpeg = findFfmpeg();
    if (ffmpeg.isEmpty())
        return;

    const QString suggested = QFileInfo(m_currentFile).completeBaseName() + "_audio_restored.wav";
    const QString output = QFileDialog::getSaveFileName(this, "Exporter le son restauré",
        QFileInfo(m_currentFile).absolutePath() + QDir::separator() + suggested,
        "Audio WAV (*.wav)");
    if (output.isEmpty())
        return;

    QStringList args;
    args << "-y" << "-i" << m_currentFile
         << "-map" << "0:a:0" << "-vn"
         << "-af" << audioRestorationFilter()
         << "-c:a" << "pcm_s16le" << "-ar" << "48000"
         << output;

    m_exporting = true;
    m_restoreAudioButton->setEnabled(false);
    m_exportButton->setEnabled(false);
    m_status->setText("Restauration audio 12,8 kHz en cours…");
    m_exportProcess->start(ffmpeg, args);
}

void MainWindow::updatePosition(qint64 position)
{
    if (!m_seeking)
        m_seek->setValue(static_cast<int>(position));
}

void MainWindow::updateDuration(qint64 duration)
{
    m_seek->setRange(0, static_cast<int>(duration));
}

void MainWindow::seek(int value)
{
    m_player->setPosition(value);
}

void MainWindow::receiveFrame(const QVideoFrame &frame)
{
    if (frame.isValid())
        m_view->setFrame(frame.toImage());
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Tab) {
        toggleClassic();
        event->accept();
        return;
    }
    if (event->key() == Qt::Key_Space) {
        togglePlayback();
        event->accept();
        return;
    }
    if (event->key() == Qt::Key_F11) {
        toggleFullscreen();
        event->accept();
        return;
    }
    if (event->key() == Qt::Key_Escape && isFullScreen()) {
        showNormal();
        event->accept();
        return;
    }
    QMainWindow::keyPressEvent(event);
}
