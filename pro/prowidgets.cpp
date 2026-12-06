#include "prowidgets.h"
#include <QPainter>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QBuffer>
#include <QtMath>
#include <cmath>
#include <algorithm>

GraphView::GraphView(bool s, QWidget *p) : QWidget(p), is3d_(s) {
    setMinimumHeight(260);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    connect(&timer_, &QTimer::timeout, this, [this] {
        if (!animate_ && !rotate_) return;
        t_ += 0.03;
        if (animate_) a_ = 1 + 2 * std::sin(t_);
        if (rotate_) az_ += 0.02;
        update();
    });
    timer_.start(33);
}
void GraphView::setFormulas(const QStringList &fs) {
    for (auto *e : ex_) delete e;
    ex_.clear(); err_.clear();
    for (const QString &f : fs) {
        if (f.trimmed().isEmpty()) continue;
        auto *e = new cc::Expr(f.toStdString());
        if (e->ok()) ex_.push_back(e); else { if (err_.isEmpty()) err_ = QString::fromStdString(e->error()); delete e; }
    }
    if (!ex_.empty()) err_.clear();
    update();
}
void GraphView::resetView() { cx_ = cy_ = 0; scale_ = 40; az_ = 0.8; el_ = 0.9; zoom_ = 1; update(); }
void GraphView::mouseMoveEvent(QMouseEvent *e) {
    QPoint d = e->pos() - last_; last_ = e->pos();
    if (is3d_) { az_ += d.x() / 100.0; el_ = qBound(0.0, el_ + d.y() / 100.0, M_PI); }
    else { cx_ -= d.x() / scale_; cy_ += d.y() / scale_; }
    update();
}
void GraphView::wheelEvent(QWheelEvent *e) {
    double f = e->angleDelta().y() > 0 ? 1.1 : 0.9;
    if (is3d_) zoom_ *= f; else scale_ *= f;
    update();
}
void GraphView::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), dark_ ? QColor("#262626") : QColor("#ffffff"));
    if (ex_.empty() && err_.isEmpty()) return;
    if (ex_.empty()) { p.setPen(QColor("#da1e28")); p.drawText(10, 20, err_); return; }
    is3d_ ? paint3d(p) : paint2d(p);
}
void GraphView::paint2d(QPainter &p) {
    const int W = width(), H = height();
    auto X = [&](double x) { return W / 2.0 + (x - cx_) * scale_; };
    auto Y = [&](double y) { return H / 2.0 - (y - cy_) * scale_; };
    double st = scale_ > 80 ? 0.5 : scale_ > 25 ? 1 : scale_ > 10 ? 5 : 10;
    QColor grid = dark_ ? QColor("#393939") : QColor("#e0e0e0"), txt = dark_ ? QColor("#c6c6c6") : QColor("#525252");
    for (double x = std::ceil((cx_ - W / 2 / scale_) / st) * st; x < cx_ + W / 2 / scale_; x += st) {
        p.setPen(grid); p.drawLine(QPointF(X(x), 0), QPointF(X(x), H)); p.setPen(txt); p.drawText(QPointF(X(x) + 2, H - 4), QString::number(x));
    }
    for (double y = std::ceil((cy_ - H / 2 / scale_) / st) * st; y < cy_ + H / 2 / scale_; y += st) {
        p.setPen(grid); p.drawLine(QPointF(0, Y(y)), QPointF(W, Y(y))); p.setPen(txt); p.drawText(QPointF(2, Y(y) - 2), QString::number(y));
    }
    p.setPen(dark_ ? Qt::white : Qt::black);
    p.drawLine(QPointF(X(0), 0), QPointF(X(0), H)); p.drawLine(QPointF(0, Y(0)), QPointF(W, Y(0)));
    static const char *PAL[] = {"#0f62fe", "#da1e28", "#198038", "#8a3ffc", "#ff832b", "#009d9a"};
    cc::Ctx c; c.a = a_;
    for (size_t k = 0; k < ex_.size(); ++k) {
        p.setPen(QPen(QColor(PAL[k % 6]), 2.2));
        QPointF prev; bool pen = false;
        for (int px = 0; px <= W; ++px) {
            c.x = cx_ + (px - W / 2.0) / scale_;
            double y = ex_[k]->eval(c);
            if (!std::isfinite(y) || (pen && std::fabs(Y(y) - prev.y()) > H * 2)) { pen = false; continue; }
            QPointF pt(px, Y(y));
            if (pen) p.drawLine(prev, pt);
            prev = pt; pen = true;
        }
    }
    p.setPen(txt); p.drawText(W - 90, 16, QString("a = %1").arg(a_, 0, 'f', 2));
}
void GraphView::paint3d(QPainter &p) {
    const int N = 28; const double L = 3;
    static double Z[N + 1][N + 1];
    cc::Ctx c; c.a = a_; double lo = 1e9, hi = -1e9;
    for (int i = 0; i <= N; ++i) for (int j = 0; j <= N; ++j) {
        c.x = -L + 2 * L * i / N; c.y = -L + 2 * L * j / N;
        double z = ex_[0]->eval(c); if (!std::isfinite(z)) z = 0;
        z = qBound(-6.0, z, 6.0); Z[i][j] = z; lo = qMin(lo, z); hi = qMax(hi, z);
    }
    const double k = qMin(width(), height()) / 9.0 * zoom_;
    auto proj = [&](int i, int j) {
        double x = -L + 2 * L * i / N, y = -L + 2 * L * j / N, z = Z[i][j];
        double a = x * std::cos(az_) - y * std::sin(az_), b = x * std::sin(az_) + y * std::cos(az_);
        double d = z * std::cos(el_) - b * std::sin(el_);
        return QPointF(width() / 2.0 + a * k, height() / 2.0 - d * k);
    };
    for (int i = 0; i <= N; ++i) for (int j = 0; j <= N; ++j) {
        p.setPen(QPen(QColor::fromHsvF((220 - (Z[i][j] - lo) / (hi - lo + 1e-9) * 180) / 360.0, 0.75, 0.95), 1.2));
        if (i < N) p.drawLine(proj(i, j), proj(i + 1, j));
        if (j < N) p.drawLine(proj(i, j), proj(i, j + 1));
    }
}

#include <QInputDialog>
#include <QFontMetrics>
Board::Board(QWidget *p) : QWidget(p) { setMinimumHeight(300); setCursor(Qt::CrossCursor); }
void Board::resizeEvent(QResizeEvent *) {
    QImage n(size(), QImage::Format_ARGB32_Premultiplied); n.fill(Qt::transparent);
    if (!img_.isNull()) { QPainter q(&n); q.drawImage(0, 0, img_); }
    img_ = n;
}
void Board::paintBg(QPainter &p, const QRect &r) const {
    static const char *B[] = {"#ffffff", "#ffffff", "#1e3a2f", "#161616"};
    p.fillRect(r, QColor(B[bg_]));
    if (bg_ == 1) { p.setPen(QColor("#e0e0e0")); for (int x = 0; x < r.width(); x += 30) p.drawLine(x, 0, x, r.height()); for (int y = 0; y < r.height(); y += 30) p.drawLine(0, y, r.width(), y); }
}
void Board::paintEvent(QPaintEvent *) { QPainter p(this); paintBg(p, rect()); p.drawImage(0, 0, img_); }
void Board::push() { undo_.append(img_); if (undo_.size() > 40) undo_.removeFirst(); redo_.clear(); }
void Board::undo() { if (undo_.isEmpty()) return; redo_.append(img_); img_ = undo_.takeLast(); update(); }
void Board::redo() { if (redo_.isEmpty()) return; undo_.append(img_); img_ = redo_.takeLast(); update(); }
void Board::mousePressEvent(QMouseEvent *e) {
    last_ = start_ = e->pos();
    if (tool_ == Text) {
        QString t = QInputDialog::getText(this, "Text", "Text to place:");
        if (t.isEmpty()) return;
        push(); QPainter q(&img_); q.setRenderHint(QPainter::Antialiasing); q.setPen(col_);
        QFont f = font(); f.setPointSize(size_ * 3 + 10); q.setFont(f); q.drawText(start_, t); update(); return;
    }
    push(); snap_ = img_;
}
void Board::mouseMoveEvent(QMouseEvent *e) {
    if (tool_ == Text) return;
    QPoint cur = e->pos();
    if (tool_ == Pen || tool_ == Marker || tool_ == Eraser) {
        QPainter q(&img_); q.setRenderHint(QPainter::Antialiasing);
        if (tool_ == Eraser) { q.setCompositionMode(QPainter::CompositionMode_Clear); q.setPen(QPen(Qt::black, size_ * 5, Qt::SolidLine, Qt::RoundCap)); }
        else if (tool_ == Marker) { QColor m = col_; m.setAlpha(90); q.setPen(QPen(m, size_ * 4, Qt::SolidLine, Qt::FlatCap)); }
        else q.setPen(QPen(col_, size_, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        q.drawLine(last_, cur); last_ = cur;
    } else {
        img_ = snap_; QPainter q(&img_); q.setRenderHint(QPainter::Antialiasing); q.setPen(QPen(col_, size_, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        QRect r = QRect(start_, cur).normalized();
        if (tool_ == Rect) q.drawRect(r); else if (tool_ == Ellipse) q.drawEllipse(r);
        else { q.drawLine(start_, cur);
            if (tool_ == Arrow) { double ang = std::atan2(double(cur.y() - start_.y()), double(cur.x() - start_.x())), L = 10 + size_ * 2;
                for (double s : {0.5, -0.5}) q.drawLine(cur, QPointF(cur.x() - L * std::cos(ang + s), cur.y() - L * std::sin(ang + s))); } }
    }
    update();
}
void Board::clearBoard() { push(); img_.fill(Qt::transparent); update(); }
void Board::insertPixmap(const QPixmap &pm) { push(); QPainter q(&img_); q.drawPixmap(20, 20, pm.scaledToWidth(qMin(pm.width(), width() / 2), Qt::SmoothTransformation)); update(); }
bool Board::exportPng(const QString &path) { QImage o(size(), QImage::Format_ARGB32); QPainter q(&o); paintBg(q, rect()); q.drawImage(0, 0, img_); q.end(); return o.save(path, "PNG"); }
QString Board::toBase64() const { QByteArray b; QBuffer buf(&b); buf.open(QIODevice::WriteOnly); img_.save(&buf, "PNG"); return QString::fromLatin1(b.toBase64()); }
void Board::fromBase64(const QString &s) {
    img_.fill(Qt::transparent); undo_.clear(); redo_.clear();
    QImage i; if (!s.isEmpty() && i.loadFromData(QByteArray::fromBase64(s.toLatin1()), "PNG")) { QPainter q(&img_); q.drawImage(0, 0, i); }
    update();
}

void StatChart::paintEvent(QPaintEvent *) {
    QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), dark_ ? QColor("#262626") : QColor("#ffffff"));
    QColor tx = dark_ ? QColor("#c6c6c6") : QColor("#525252");
    if (x_.size() < 2) { p.setPen(tx); p.drawText(rect(), Qt::AlignCenter, "Enter at least 2 values to see a chart"); return; }
    const int L = 44, B = 28, T = 12, R = 12; QRect a(L, T, width() - L - R, height() - T - B);
    double xmin = *std::min_element(x_.begin(), x_.end()), xmax = *std::max_element(x_.begin(), x_.end()); if (xmax == xmin) xmax = xmin + 1;
    p.setPen(tx); p.drawLine(a.bottomLeft(), a.bottomRight()); p.drawLine(a.bottomLeft(), a.topLeft());
    p.drawText(a.left(), height() - 8, QString::number(xmin, 'g', 5)); p.drawText(a.right() - 50, height() - 8, QString::number(xmax, 'g', 5));
    if (y_.size() == x_.size()) {                                   // scatter + least-squares line
        double ymin = *std::min_element(y_.begin(), y_.end()), ymax = *std::max_element(y_.begin(), y_.end()); if (ymax == ymin) ymax = ymin + 1;
        auto X = [&](double v) { return a.left() + (v - xmin) / (xmax - xmin) * a.width(); }; auto Y = [&](double v) { return a.bottom() - (v - ymin) / (ymax - ymin) * a.height(); };
        p.drawText(2, a.top() + 10, QString::number(ymax, 'g', 4)); p.drawText(2, a.bottom(), QString::number(ymin, 'g', 4));
        double n = x_.size(), sx = 0, sy = 0, sxy = 0, sxx = 0; for (int i = 0; i < n; ++i) { sx += x_[i]; sy += y_[i]; sxy += x_[i] * y_[i]; sxx += x_[i] * x_[i]; }
        double m = (n * sxy - sx * sy) / (n * sxx - sx * sx), c = (sy - m * sx) / n;
        p.setPen(QPen(QColor("#da1e28"), 2)); p.drawLine(QPointF(X(xmin), Y(m * xmin + c)), QPointF(X(xmax), Y(m * xmax + c)));
        p.setPen(Qt::NoPen); p.setBrush(QColor("#0f62fe")); for (int i = 0; i < n; ++i) p.drawEllipse(QPointF(X(x_[i]), Y(y_[i])), 4, 4);
        return;
    }
    int bins = qBound(3, int(std::ceil(std::sqrt(double(x_.size())))), 20); QVector<int> cnt(bins, 0);
    for (double v : x_) cnt[qMin(bins - 1, int((v - xmin) / (xmax - xmin) * bins))]++;
    int mx = *std::max_element(cnt.begin(), cnt.end()); double bw = double(a.width()) / bins;
    p.drawText(2, a.top() + 10, QString::number(mx));
    p.setPen(dark_ ? QColor("#262626") : Qt::white); p.setBrush(QColor("#0f62fe"));
    for (int i = 0; i < bins; ++i) { double hgt = double(cnt[i]) / mx * a.height(); p.drawRect(QRectF(a.left() + i * bw, a.bottom() - hgt, bw, hgt)); }
}
