#include "MainWindow.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QWidget>
#include <QKeyEvent>
#include <QVideoFrame>
#include <QUrl>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle("Classic Video Player");
    setStyleSheet(R"(
        QMainWindow, QWidget { background:#17191d; color:#eeeeee; }
        QPushButton { background:#30343b; border:1px solid #484e58; padding:8px 14px; border-radius:4px; }
        QPushButton:hover { background:#414852; }
        QSlider::groove:horizontal { height:5px; background:#444b55; }
        QSlider::handle:horizontal { background:#d7dce4; width:13px; margin:-5px 0; border-radius:6px; }
    )");

    m_player = new QMediaPlayer(this);
    m_audio = new QAudioOutput(this);
    m_sink = new QVideoSink(this);
    m_player->setAudioOutput(m_audio);
    m_player->setVideoOutput(m_sink);
    m_audio->setVolume(0.8);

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
    m_status = new QLabel("Aucune vidéo ouverte", central);

    controls->addWidget(open);
    controls->addWidget(m_playButton);
    controls->addWidget(m_classicButton);
    controls->addWidget(compare);
    controls->addStretch();
    controls->addWidget(m_status);
    layout->addLayout(controls);
    setCentralWidget(central);

    connect(open, &QPushButton::clicked, this, &MainWindow::openFile);
    connect(m_playButton, &QPushButton::clicked, this, &MainWindow::togglePlayback);
    connect(m_classicButton, &QPushButton::clicked, this, &MainWindow::toggleClassic);
    connect(compare, &QPushButton::clicked, this, &MainWindow::toggleCompare);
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
}

void MainWindow::openFile()
{
    const QString file = QFileDialog::getOpenFileName(
        this, "Ouvrir une vidéo", QString(),
        "Vidéos (*.mp4 *.mkv *.avi *.mov *.wmv *.webm *.mpeg *.mpg *.m4v *.ts);;Tous les fichiers (*.*)");

    if (file.isEmpty())
        return;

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
        isFullScreen() ? showNormal() : showFullScreen();
        event->accept();
        return;
    }

    QMainWindow::keyPressEvent(event);
}
