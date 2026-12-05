#include "VideoView.h"

#include <QMutexLocker>
#include <QVector2D>
#include <QRect>
#include <cmath>

static const char *vertexShader = R"(
#version 330 core
layout(location=0) in vec2 position;
layout(location=1) in vec2 texcoord;
out vec2 uv;
void main() { uv = texcoord; gl_Position = vec4(position, 0.0, 1.0); }
)";

static const char *fragmentShader = R"(
#version 330 core
in vec2 uv;
out vec4 fragColor;
uniform sampler2D videoTex;
uniform vec2 imageSize;
uniform float framePhase;
uniform int classicOn;
uniform int compareOn;

const float PI = 3.14159265358979323846;

vec3 toYiq(vec3 c) {
    return vec3(dot(c, vec3(0.299, 0.587, 0.114)),
                dot(c, vec3(0.596, -0.274, -0.322)),
                dot(c, vec3(0.211, -0.523, 0.312)));
}
vec3 toRgb(vec3 y) {
    return vec3(y.x + 0.956*y.y + 0.621*y.z,
                y.x - 0.272*y.y - 0.647*y.z,
                y.x - 1.106*y.y + 1.703*y.z);
}

vec3 compositeNtsc(vec2 pixel)
{
    float line = floor(pixel.y);
    const float frequency = 0.25;
    const float halfPeriod = 0.5 / frequency;
    float ys = 0.0, yw = 0.0, is = 0.0, iw = 0.0, qs = 0.0, qw = 0.0;

    // Reconstruct a composite waveform from neighboring luminance/chrominance.
    for (int k = -16; k <= 16; ++k) {
        float dx = float(k) * 0.25;
        float xs = pixel.x + dx;
        vec2 sampleUv = vec2(xs / imageSize.x, pixel.y / imageSize.y);
        vec3 yiq = toYiq(texture(videoTex,
                         clamp(sampleUv, vec2(0.0), vec2(1.0))).rgb);
        float phase = 2.0 * PI * frequency * xs + PI * line;
        float signal = yiq.x + yiq.y * cos(phase) + yiq.z * sin(phase);
        float lumaWeight = abs(dx) <= halfPeriod ? 1.0 : 0.0;
        float iWeight = exp(-dx * dx / 2.0);
        float qWeight = exp(-dx * dx / 4.5);

        ys += signal * lumaWeight; yw += lumaWeight;
        is += signal * cos(phase) * iWeight; iw += iWeight;
        qs += signal * sin(phase) * qWeight; qw += qWeight;
    }

    vec3 decoded = vec3(ys / max(yw, 0.0001),
                       1.9 * is / max(iw, 0.0001),
                       1.9 * qs / max(qw, 0.0001));
    vec3 rgb = toRgb(decoded);

    // A restrained analog display response: mild scanline modulation,
    // subtle chroma softness and low-amplitude time-varying signal noise.
    float scan = 0.965 + 0.035 * cos(PI * pixel.y);
    float grain = fract(sin(dot(floor(pixel), vec2(12.9898, 78.233)) +
                            framePhase * 17.17) * 43758.5453) - 0.5;
    rgb = (rgb - 0.5) * 1.035 + 0.5;
    rgb *= scan;
    rgb += grain * 0.009;
    return clamp(rgb, 0.0, 1.0);
}

void main()
{
    vec3 original = texture(videoTex, uv).rgb;
    if (classicOn == 0) {
        fragColor = vec4(original, 1.0);
        return;
    }

    vec2 pixel = uv * imageSize;
    vec3 classic = compositeNtsc(pixel);
    if (compareOn != 0 && uv.x < 0.5)
        fragColor = vec4(original, 1.0);
    else
        fragColor = vec4(classic, 1.0);
}
)";

VideoView::VideoView(QWidget *parent) : QOpenGLWidget(parent)
{
    setMinimumSize(480, 270);
    setUpdateBehavior(QOpenGLWidget::NoPartialUpdate);
}

void VideoView::setFrame(const QImage &image)
{
    if (image.isNull())
        return;
    {
        QMutexLocker locker(&m_mutex);
        m_frame = image.convertToFormat(QImage::Format_RGBA8888);
    }
    m_framePhase = std::fmod(m_framePhase + 1.0f, 10000.0f);
    update();
}

void VideoView::setClassicEnabled(bool enabled)
{
    m_classic = enabled;
    update();
}

void VideoView::setCompareEnabled(bool enabled)
{
    m_compare = enabled;
    update();
}

void VideoView::setAspectMode(AspectMode mode)
{
    m_aspectMode = mode;
    update();
}

bool VideoView::buildProgram()
{
    if (!m_program.addShaderFromSourceCode(QOpenGLShader::Vertex, vertexShader))
        return false;
    if (!m_program.addShaderFromSourceCode(QOpenGLShader::Fragment, fragmentShader))
        return false;
    return m_program.link();
}

void VideoView::initializeGL()
{
    initializeOpenGLFunctions();
    glGenTextures(1, &m_texture);
    glBindTexture(GL_TEXTURE_2D, m_texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    m_ready = buildProgram();
}

void VideoView::resizeGL(int, int)
{
}

void VideoView::paintGL()
{
    const qreal dpr = devicePixelRatioF();
    const int widgetW = int(width() * dpr);
    const int widgetH = int(height() * dpr);
    glViewport(0, 0, widgetW, widgetH);
    glClearColor(0.025f, 0.025f, 0.025f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    QImage frame;
    {
        QMutexLocker locker(&m_mutex);
        frame = m_frame;
    }
    if (frame.isNull() || !m_ready || widgetW <= 0 || widgetH <= 0)
        return;

    float targetAspect = float(frame.width()) / float(frame.height());
    if (m_aspectMode == AspectMode::FourThree)
        targetAspect = 4.0f / 3.0f;
    else if (m_aspectMode == AspectMode::SixteenNine)
        targetAspect = 16.0f / 9.0f;

    int viewX = 0, viewY = 0, viewW = widgetW, viewH = widgetH;
    if (m_aspectMode != AspectMode::Stretch) {
        const float widgetAspect = float(widgetW) / float(widgetH);
        if (widgetAspect > targetAspect) {
            viewW = int(widgetH * targetAspect);
            viewX = (widgetW - viewW) / 2;
        } else {
            viewH = int(widgetW / targetAspect);
            viewY = (widgetH - viewH) / 2;
        }
    }
    glViewport(viewX, viewY, viewW, viewH);

    const GLfloat vertices[] = {
        -1.f, -1.f, 0.f, 1.f,
         1.f, -1.f, 1.f, 1.f,
        -1.f,  1.f, 0.f, 0.f,
         1.f,  1.f, 1.f, 0.f
    };

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, frame.width(), frame.height(),
                 0, GL_RGBA, GL_UNSIGNED_BYTE, frame.constBits());

    m_program.bind();
    m_program.setUniformValue("videoTex", 0);
    m_program.setUniformValue("imageSize", QVector2D(frame.width(), frame.height()));
    m_program.setUniformValue("framePhase", m_framePhase);
    m_program.setUniformValue("classicOn", m_classic ? 1 : 0);
    m_program.setUniformValue("compareOn", m_compare ? 1 : 0);

    GLuint vbo = 0;
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STREAM_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat),
                          reinterpret_cast<void *>(2 * sizeof(GLfloat)));
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glDeleteBuffers(1, &vbo);
    m_program.release();
}
