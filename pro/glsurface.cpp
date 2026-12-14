#include "glsurface.h"
#include <QColor>
#include <QPainter>
#include <QDebug>
#include <cmath>

static const char *VS =
    "attribute vec3 aPos; attribute vec3 aNor; attribute vec3 aCol; uniform mat4 uMvp; uniform mat3 uNormal; uniform float uGrow; varying vec3 vN; varying vec3 vC;\n"
    "void main() { vN = uNormal * aNor; vC = aCol; gl_Position = uMvp * vec4(aPos.xy, aPos.z * uGrow, 1.0); }\n";
static const char *FS =
    "#ifdef GL_ES\nprecision mediump float;\n#endif\n"
    "varying vec3 vN; varying vec3 vC;\n"
    "void main() { vec3 n = normalize(vN); float d = abs(dot(n, normalize(vec3(0.4, 0.6, 0.7)))); gl_FragColor = vec4(vC * (0.35 + 0.65 * d), 1.0); }\n";

GLSurface::GLSurface(QWidget *p) : QOpenGLWidget(p) {
    setMinimumHeight(300);
    connect(&timer_, &QTimer::timeout, this, [this] {
        if (animate_) { t_ += 0.03; a_ = 1 + 2 * std::sin(t_); dirty_ = true; }
        if (rotate_) az_ += 0.6;
        if (animate_ || rotate_) update();
    });
    timer_.start(16);
}
void GLSurface::setFormulas(const QStringList &f) {
    delete expr_; expr_ = new cc::Expr(f.value(0).toStdString());
    if (!expr_->ok()) { delete expr_; expr_ = nullptr; }
    if (!gan_) { gan_ = new QVariantAnimation(this); gan_->setDuration(900); gan_->setEasingCurve(QEasingCurve::OutBack); connect(gan_, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) { grow_ = v.toDouble(); update(); }); }
    gan_->stop(); gan_->setStartValue(0.0); gan_->setEndValue(1.0); gan_->start();
    dirty_ = true; update();
}
void GLSurface::initializeGL() {
    initializeOpenGLFunctions();
    ok_ = prog_.addShaderFromSourceCode(QOpenGLShader::Vertex, VS) && prog_.addShaderFromSourceCode(QOpenGLShader::Fragment, FS) && prog_.link();
    if (!ok_) { err_ = prog_.log(); qWarning() << "GLSurface shader error:" << err_; emit failed(); }
    glEnable(GL_DEPTH_TEST);
}
void GLSurface::rebuild() {
    const int N = 64; const double L = 3, h = 2 * L / N;
    QVector<double> H((N + 1) * (N + 1)); cc::Ctx c; c.a = a_; double lo = 1e9, hi = -1e9;
    for (int i = 0; i <= N; ++i) for (int j = 0; j <= N; ++j) {
        c.x = -L + i * h; c.y = -L + j * h; double z = expr_->eval(c); if (!std::isfinite(z)) z = 0;
        z = qBound(-6.0, z, 6.0); H[i * (N + 1) + j] = z; lo = qMin(lo, z); hi = qMax(hi, z); }
    auto Z = [&](int i, int j) { return H[qBound(0, i, N) * (N + 1) + qBound(0, j, N)]; };
    v_.clear(); v_.reserve(N * N * 6 * 9);
    auto push = [&](int i, int j) {
        double dx = (Z(i + 1, j) - Z(i - 1, j)) / (2 * h), dy = (Z(i, j + 1) - Z(i, j - 1)) / (2 * h), len = std::sqrt(dx * dx + dy * dy + 1);
        double t = (Z(i, j) - lo) / (hi - lo + 1e-9); QColor col = QColor::fromHsvF(0.62 * (1 - t), 0.75, 0.95);
        const float f[9] = {float((-L + i * h) / L), float((-L + j * h) / L), float(Z(i, j) / 3.0), float(-dx / len), float(-dy / len), float(1 / len), float(col.redF()), float(col.greenF()), float(col.blueF())};
        for (float x : f) v_.append(x); };
    for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j) { push(i, j); push(i + 1, j); push(i, j + 1); push(i + 1, j); push(i + 1, j + 1); push(i, j + 1); }
}
void GLSurface::paintGL() {
    QColor bg = dark_ ? QColor("#262626") : QColor("#ffffff");
    glClearColor(bg.redF(), bg.greenF(), bg.blueF(), 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (!ok_) { QPainter p(this); p.setPen(dark_ ? QColor("#f5f5f7") : QColor("#1d1d1f")); p.drawText(rect().adjusted(24, 24, -24, -24), Qt::AlignCenter | Qt::TextWordWrap, "The OpenGL surface could not start on this graphics driver.\nUse the 3D wireframe tab instead.\n\n" + err_.left(300)); return; }
    if (!expr_) return;
    if (dirty_) { rebuild(); dirty_ = false; }
    QMatrix4x4 view, proj; view.translate(0, 0, -4.2f / float(zoom_)); view.rotate(float(el_ - 90), 1, 0, 0); view.rotate(float(az_), 0, 0, 1);
    proj.perspective(40, float(width()) / qMax(1, height()), 0.1f, 50.f);
    prog_.bind(); prog_.setUniformValue("uMvp", proj * view); prog_.setUniformValue("uNormal", view.normalMatrix()); prog_.setUniformValue("uGrow", float(grow_));
    const float *d = v_.constData(); const int stride = 9 * int(sizeof(float));
    prog_.enableAttributeArray("aPos"); prog_.setAttributeArray("aPos", GL_FLOAT, d, 3, stride);
    prog_.enableAttributeArray("aNor"); prog_.setAttributeArray("aNor", GL_FLOAT, d + 3, 3, stride);
    prog_.enableAttributeArray("aCol"); prog_.setAttributeArray("aCol", GL_FLOAT, d + 6, 3, stride);
    glDrawArrays(GL_TRIANGLES, 0, v_.size() / 9);
    prog_.disableAttributeArray("aPos"); prog_.disableAttributeArray("aNor"); prog_.disableAttributeArray("aCol"); prog_.release();
}
