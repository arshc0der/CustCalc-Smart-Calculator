#pragma once
#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QMatrix4x4>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QStringList>
#include <QTimer>
#include <QVariantAnimation>
#include <QVector>
#include "expr.h"

// Hardware-accelerated lit 3D surface z = f(x, y) (OpenGL 2.1 / GLSL 120, works on Qt 5.15 and Qt 6).
class GLSurface : public QOpenGLWidget, protected QOpenGLFunctions {
    Q_OBJECT
public:
    explicit GLSurface(QWidget *p = nullptr);
    ~GLSurface() override { delete expr_; }
    void setFormulas(const QStringList &f);
    void setDark(bool d) { dark_ = d; update(); }
    void setRotate(bool r) { rotate_ = r; }
    void setAnimate(bool a) { animate_ = a; }
    void resetView() { az_ = 40; el_ = 55; zoom_ = 1; update(); }
signals:
    void failed();
protected:
    void initializeGL() override;
    void paintGL() override;
    void mousePressEvent(QMouseEvent *e) override { last_ = e->pos(); }
    void mouseMoveEvent(QMouseEvent *e) override { QPoint d = e->pos() - last_; last_ = e->pos(); az_ += d.x() * 0.5; el_ = qBound(0.0, el_ - d.y() * 0.5, 180.0); update(); }
    void wheelEvent(QWheelEvent *e) override { zoom_ = qBound(0.3, zoom_ * (e->angleDelta().y() > 0 ? 1.1 : 0.9), 6.0); update(); }
private:
    void rebuild();
    QOpenGLShaderProgram prog_;
    QVector<float> v_;                                  // interleaved: position(3) normal(3) colour(3)
    cc::Expr *expr_ = nullptr;
    bool dark_ = false, rotate_ = false, animate_ = false, dirty_ = true, ok_ = false; double grow_ = 1; QVariantAnimation *gan_ = nullptr; QString err_;
    double az_ = 40, el_ = 55, zoom_ = 1, a_ = 1, t_ = 0;
    QPoint last_;
    QTimer timer_;
};
