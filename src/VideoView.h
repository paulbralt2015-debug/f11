#pragma once

#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QImage>
#include <QMutex>

class VideoView final : public QOpenGLWidget, protected QOpenGLFunctions
{
    Q_OBJECT

public:
    enum class AspectMode { Auto, FourThree, SixteenNine, Stretch };

    explicit VideoView(QWidget *parent = nullptr);
    void setFrame(const QImage &image);
    void setClassicEnabled(bool enabled);
    bool classicEnabled() const { return m_classic; }
    void setCompareEnabled(bool enabled);
    bool compareEnabled() const { return m_compare; }
    void setAspectMode(AspectMode mode);

protected:
    void initializeGL() override;
    void paintGL() override;
    void resizeGL(int w, int h) override;

private:
    bool buildProgram();

    QImage m_frame;
    QMutex m_mutex;
    QOpenGLShaderProgram m_program;
    unsigned int m_texture = 0;
    bool m_classic = true;
    bool m_compare = false;
    bool m_ready = false;
    float m_framePhase = 0.0f;
    AspectMode m_aspectMode = AspectMode::Auto;
};
