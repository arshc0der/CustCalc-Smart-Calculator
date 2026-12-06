#pragma once
#include <QWidget>
#include <QImage>
#include <QList>
#include <QColor>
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
    void setRotate(bool on) { rotate_ = on; }
    void resetView();
protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override { last_ = e->pos(); }
    void mouseMoveEvent(QMouseEvent *e) override;
    void wheelEvent(QWheelEvent *e) override;
private:
    void paint2d(QPainter &p);
    void paint3d(QPainter &p);
    bool is3d_, dark_ = false, animate_ = false, rotate_ = false;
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
