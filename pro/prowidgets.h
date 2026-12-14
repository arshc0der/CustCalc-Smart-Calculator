#pragma once
#include <QWidget>
#include <QImage>
#include <QList>
#include <QColor>
#include <QVariantAnimation>
#include <QPropertyAnimation>
#include <QPainter>
#include <QStringList>
#include <vector>
#include <QVector>
#include <QTimer>
#include <QMouseEvent>
#include <QWheelEvent>
#include "expr.h"

// 2D function plotter or 3D surface viewer (same widget, two modes).
class GraphView : public QWidget {
    Q_OBJECT
public:
    explicit GraphView(bool surface3d, QWidget *parent = nullptr);
    void setFormulas(const QStringList &f);
    ~GraphView() { for (auto *e : ex_) delete e; }
    void setDark(bool d) { dark_ = d; update(); }
    void setAnimate(bool on) { animate_ = on; }
    void setParam(double a) { a_ = a; update(); }
    void setMode(int m) { mode_ = m; update(); }
    void setRotate(bool on) { rotate_ = on; }
    void resetView();
protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override { last_ = e->pos(); }
    void mouseMoveEvent(QMouseEvent *e) override;
    void wheelEvent(QWheelEvent *e) override;
    void leaveEvent(QEvent *) override { hover_ = QPoint(-1, -1); update(); }
private:
    QPoint hover_{-1, -1}; int mode_ = 0;
    void paint2d(QPainter &p);
    void paint3d(QPainter &p);
    bool is3d_, dark_ = false, animate_ = false, rotate_ = false; double reveal_ = 1; QVariantAnimation *ranim_ = nullptr;
    std::vector<cc::Expr *> ex_;
    QString err_;
    QPoint last_;
    double cx_ = 0, cy_ = 0, scale_ = 40, a_ = 1, az_ = 0.8, el_ = 0.9, zoom_ = 1;
    QTimer timer_;
    double t_ = 0;
};

// Whiteboard for teachers and creators: pen, highlighter, eraser, shapes, text, colors, backgrounds, undo/redo, PNG export.
class Board : public QWidget {
    Q_OBJECT
public:
    enum Tool { Pen, Marker, Eraser, Line, Arrow, Rect, Ellipse, Text };
    explicit Board(QWidget *parent = nullptr);
    void setTool(Tool t) { tool_ = t; }
    void setColor(const QColor &c) { col_ = c; }
    void setSize(int s) { size_ = s; }
    void setBackground(int m) { bg_ = m; update(); }      // 0 white, 1 grid, 2 blackboard, 3 dark
    void clearBoard();
    void undo();
    void redo();
    bool exportPng(const QString &path);
    void insertPixmap(const QPixmap &pm);
    QString toBase64() const;
    void fromBase64(const QString &b64);
protected:
    void paintEvent(QPaintEvent *) override;
    void resizeEvent(QResizeEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
private:
    void push();
    void paintBg(QPainter &p, const QRect &r) const;
    QImage img_, snap_;
    QList<QImage> undo_, redo_;
    QPoint last_, start_;
    Tool tool_ = Pen;
    QColor col_ = QColor("#0f62fe");
    int size_ = 3, bg_ = 0;
};

// Histogram (one dataset) or scatter + regression line (two datasets).
class StatChart : public QWidget {
    Q_OBJECT
public:
    explicit StatChart(QWidget *p = nullptr) : QWidget(p) { setMinimumHeight(240); }
    void setData(const QVector<double> &x, const QVector<double> &y) { x_ = x; y_ = y; update(); }
    void setDark(bool d) { dark_ = d; update(); }
protected:
    void paintEvent(QPaintEvent *) override;
private:
    QVector<double> x_, y_;
    bool dark_ = false;
};

// Research chart: line, area, bar, scatter, histogram, pie, box plot.
class DataChart : public QWidget {
    Q_OBJECT
public:
    enum Type { Line, Area, Bar, Scatter, Histogram, Pie, Box };
    explicit DataChart(QWidget *p = nullptr) : QWidget(p) { setMinimumHeight(220); }
    void setData(Type t, const QString &title, const QStringList &names, const QVector<QVector<double>> &ys, const QStringList &xl, const QVector<double> &xn) {
        bool changed = t != type_ || ys != ys_ || names != names_;
        type_ = t; title_ = title; names_ = names; ys_ = ys; xl_ = xl; xn_ = xn; update();
        if (changed) {
            if (!anim_) { anim_ = new QVariantAnimation(this); anim_->setDuration(650); anim_->setEasingCurve(QEasingCurve::OutCubic); connect(anim_, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) { prog_ = v.toDouble(); update(); }); }
            anim_->stop(); anim_->setStartValue(0.0); anim_->setEndValue(1.0); anim_->start(); } }
    void setDark(bool d) { dark_ = d; update(); }
protected:
    void paintEvent(QPaintEvent *) override;
private:
    Type type_ = Line; QString title_; QStringList names_, xl_; QVector<QVector<double>> ys_; QVector<double> xn_; bool dark_ = false; double prog_ = 1; QVariantAnimation *anim_ = nullptr;
};

// Soft cross-fade used when switching tabs.
class FadeOverlay : public QWidget {
    Q_OBJECT
    Q_PROPERTY(qreal alpha READ alpha WRITE setAlpha)
public:
    explicit FadeOverlay(QWidget *p) : QWidget(p) { setAttribute(Qt::WA_TransparentForMouseEvents); hide(); }
    qreal alpha() const { return a_; }
    void setAlpha(qreal a) { a_ = a; update(); }
    void setColor(const QColor &c) { c_ = c; }
    void play() {
        setGeometry(parentWidget()->rect()); raise(); show();
        auto *an = new QPropertyAnimation(this, "alpha", this); an->setDuration(300); an->setStartValue(0.92); an->setEndValue(0.0); an->setEasingCurve(QEasingCurve::OutCubic);
        connect(an, &QPropertyAnimation::finished, this, &QWidget::hide); an->start(QAbstractAnimation::DeleteWhenStopped); }
protected:
    void paintEvent(QPaintEvent *) override { QPainter p(this); QColor c = c_; c.setAlphaF(a_); p.fillRect(rect(), c); }
private:
    qreal a_ = 0; QColor c_ = Qt::white;
};

// Animated gradient banner for the Home screen.
class HeroBanner : public QWidget {
    Q_OBJECT
public:
    explicit HeroBanner(QWidget *p = nullptr) : QWidget(p) { setFixedHeight(120); connect(&t_, &QTimer::timeout, this, [this] { if (isVisible()) { ph_ += 0.03; update(); } }); t_.start(33); }
    void setAccent(const QColor &c) { acc_ = c; update(); }
protected:
    void paintEvent(QPaintEvent *) override;
private:
    QTimer t_; double ph_ = 0; QColor acc_ = QColor("#007aff");
};
// Live picture for selected Hub calculators (shapes, projectile arc, BMI gauge, loan donut, growth curve, parabola).
class VisualView : public QWidget {
    Q_OBJECT
public:
    explicit VisualView(QWidget *p = nullptr) : QWidget(p) { setVisible(false); setMinimumHeight(190); }
    void setDark(bool d) { dark_ = d; update(); }
    void setVisual(const QString &name, const QVector<double> &v);
protected:
    void paintEvent(QPaintEvent *) override;
private:
    QString name_; QVector<double> v_; bool dark_ = false;
};
