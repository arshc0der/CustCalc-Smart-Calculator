#include "prowidgets.h"
#include <QPainter>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QBuffer>
#include <QtMath>
#include <cmath>
#include <QRadialGradient>
#include <QLinearGradient>
#include <QPainterPath>
#include <algorithm>

GraphView::GraphView(bool s, QWidget *p) : QWidget(p), is3d_(s) {
    setMinimumHeight(260); setMouseTracking(true);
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
    if (!ranim_) { ranim_ = new QVariantAnimation(this); ranim_->setDuration(750); ranim_->setEasingCurve(QEasingCurve::OutCubic); connect(ranim_, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) { reveal_ = v.toDouble(); update(); }); }
    ranim_->stop(); ranim_->setStartValue(0.0); ranim_->setEndValue(1.0); ranim_->start();
    update();
}
void GraphView::resetView() { cx_ = cy_ = 0; scale_ = 40; az_ = 0.8; el_ = 0.9; zoom_ = 1; update(); }
void GraphView::mouseMoveEvent(QMouseEvent *e) {
    QPoint d = e->pos() - last_; last_ = e->pos(); hover_ = e->pos();
    if (!(e->buttons() & Qt::LeftButton)) { update(); return; }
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
    if (mode_ != 0 && !ex_.empty()) {          // polar r = f(theta) or parametric (x(t), y(t)); the parameter is typed as x
        cc::Ctx pc; pc.a = a_; const int N = 2000; const double T = (mode_ == 1 ? 4 : 2) * M_PI; QPolygonF poly; const int last = int(N * reveal_);
        for (int i = 0; i <= last; ++i) { double th = T * i / N; pc.x = th; double xx, yy;
            if (mode_ == 1) { double r = ex_[0]->eval(pc); xx = r * std::cos(th); yy = r * std::sin(th); } else { xx = ex_[0]->eval(pc); yy = ex_.size() > 1 ? ex_[1]->eval(pc) : 0.0; }
            if (std::isfinite(xx) && std::isfinite(yy)) poly << QPointF(X(xx), Y(yy)); }
        p.setPen(QPen(QColor("#0f62fe"), 2.4)); p.setBrush(Qt::NoBrush); p.drawPolyline(poly);
        p.setPen(txt); p.drawText(10, 16, mode_ == 1 ? "Polar: r = f(θ), type θ as x   (two turns)" : "Parametric: first box is x(t), second is y(t), type t as x"); return;
    }
    static const char *PAL[] = {"#0f62fe", "#da1e28", "#198038", "#8a3ffc", "#ff832b", "#009d9a"};
    cc::Ctx c; c.a = a_;
    for (size_t k = 0; k < ex_.size(); ++k) {
        p.setPen(QPen(QColor(PAL[k % 6]), 2.2));
        QPointF prev; bool pen = false;
        for (int px = 0; px <= int(W * reveal_); ++px) {
            c.x = cx_ + (px - W / 2.0) / scale_;
            double y = ex_[k]->eval(c);
            if (!std::isfinite(y) || (pen && std::fabs(Y(y) - prev.y()) > H * 2)) { pen = false; continue; }
            QPointF pt(px, Y(y));
            if (pen) p.drawLine(prev, pt);
            prev = pt; pen = true;
        }
    }
    if (!ex_.empty()) {                       // roots of the first function (sign changes) + live coordinate read-out under the cursor
        cc::Ctx rc; rc.a = a_; QStringList roots; double x0 = cx_ - W / 2.0 / scale_, step = 1.0 / scale_, xp = x0; rc.x = xp; double yp = ex_[0]->eval(rc);
        for (int i = 1; i <= W && roots.size() < 6; ++i) { double xn = x0 + i * step; rc.x = xn; double yn = ex_[0]->eval(rc);
            if (std::isfinite(yp) && std::isfinite(yn) && yp * yn < 0 && std::fabs(yn - yp) < H / scale_) { double xr = xp - yp * (xn - xp) / (yn - yp); roots << QString::number(xr, 'g', 5); p.setPen(Qt::NoPen); p.setBrush(QColor("#ff9500")); p.drawEllipse(QPointF(X(xr), Y(0)), 5, 5); }
            xp = xn; yp = yn; }
        p.setPen(txt); if (!roots.isEmpty()) p.drawText(10, 16, "Roots: x = " + roots.join(",  "));
        if (hover_.x() >= 0) { double hx = cx_ + (hover_.x() - W / 2.0) / scale_; rc.x = hx; double hy = ex_[0]->eval(rc);
            if (std::isfinite(hy)) { p.setPen(QPen(QColor("#ff9500"), 1, Qt::DashLine)); p.drawLine(QPointF(X(hx), 0), QPointF(X(hx), H)); p.setPen(Qt::NoPen); p.setBrush(QColor("#ff9500")); p.drawEllipse(QPointF(X(hx), Y(hy)), 5, 5);
                p.setPen(txt); p.drawText(QPointF(X(hx) + 8, Y(hy) - 8), QString("(%1, %2)").arg(hx, 0, 'g', 5).arg(hy, 0, 'g', 5)); } }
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

static double qpct(QVector<double> s, double q) { std::sort(s.begin(), s.end()); double i = q * (s.size() - 1); int lo = int(i); return lo + 1 < s.size() ? s[lo] + (i - lo) * (s[lo + 1] - s[lo]) : s[lo]; }
void DataChart::paintEvent(QPaintEvent *) {
    QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
    QColor bg = dark_ ? QColor("#262626") : QColor("#ffffff"), tx = dark_ ? QColor("#c6c6c6") : QColor("#525252"), gr = dark_ ? QColor("#393939") : QColor("#e0e0e0");
    static const char *PAL[] = {"#0f62fe", "#da1e28", "#198038", "#8a3ffc", "#ff832b", "#009d9a", "#ee5396", "#f1c21b"};
    p.fillRect(rect(), bg); p.setPen(tx); QFont f = font(); f.setBold(true); p.setFont(f); p.drawText(QRect(0, 4, width(), 22), Qt::AlignCenter, title_); f.setBold(false); p.setFont(f);
    if (ys_.isEmpty() || ys_[0].isEmpty()) { p.drawText(rect(), Qt::AlignCenter, "Select numeric X / Y columns in the side panel"); return; }
    QFontMetrics fm(f); int lx = 60;
    if (type_ != Pie) for (int i = 0; i < names_.size(); ++i) { p.fillRect(lx, 30, 10, 10, QColor(PAL[i % 8])); p.setPen(tx); p.drawText(lx + 14, 40, names_[i]); lx += fm.horizontalAdvance(names_[i]) + 36; }
    QRect a(60, 50, qMax(50, width() - 80), qMax(50, height() - 86)); const int n = ys_[0].size(), ns = ys_.size();
    if (type_ == Pie) {
        double tot = 0; for (double v : ys_[0]) tot += std::fabs(v); if (tot <= 0) return;
        int s = qMin(a.width(), a.height()); QRect pr(a.center().x() - s / 2, a.top(), s, s); double ang = 90 * 16;
        for (int i = 0; i < n; ++i) { double sp = -std::fabs(ys_[0][i]) / tot * 360 * 16 * prog_; p.setPen(bg); p.setBrush(QColor(PAL[i % 8])); p.drawPie(pr, int(ang), int(sp));
            double mid = (ang + sp / 2) / 16 * M_PI / 180; p.setPen(tx); p.drawText(QPointF(pr.center().x() + std::cos(mid) * s * 0.40 - 12, pr.center().y() - std::sin(mid) * s * 0.40), (i < xl_.size() ? xl_[i] : QString::number(i + 1)).left(8)); ang += sp; }
        return;
    }
    double lo = 1e300, hi = -1e300; for (const auto &s : ys_) for (double v : s) { lo = qMin(lo, v); hi = qMax(hi, v); }
    QVector<int> cnt; int bins = qBound(3, int(std::ceil(std::sqrt(double(n)))), 30);
    if (type_ == Histogram) { double mn = lo, mx = hi > lo ? hi : lo + 1; cnt = QVector<int>(bins, 0); for (double v : ys_[0]) cnt[qMin(bins - 1, int((v - mn) / (mx - mn) * bins))]++; lo = 0; hi = *std::max_element(cnt.begin(), cnt.end()); }
    else if (type_ == Bar || type_ == Area) lo = qMin(lo, 0.0);
    if (hi <= lo) hi = lo + 1;
    auto Y = [&](double v) { return a.bottom() - (v - lo) / (hi - lo) * a.height(); };
    for (int k = 0; k <= 5; ++k) { double v = lo + (hi - lo) * k / 5; p.setPen(gr); p.drawLine(QPointF(a.left(), Y(v)), QPointF(a.right(), Y(v))); p.setPen(tx); p.drawText(QRectF(0, Y(v) - 8, a.left() - 6, 16), Qt::AlignRight | Qt::AlignVCenter, QString::number(v, 'g', 4)); }
    p.setPen(tx); p.drawLine(a.bottomLeft(), a.bottomRight()); p.drawLine(a.bottomLeft(), a.topLeft());
    if (type_ == Histogram) { double bw = double(a.width()) / bins; p.setPen(bg); p.setBrush(QColor(PAL[0])); for (int i = 0; i < bins; ++i) { double hh = (a.bottom() - Y(cnt[i])) * prog_; p.drawRect(QRectF(a.left() + i * bw, a.bottom() - hh, bw, hh)); } return; }
    if (type_ == Box) {
        double slot = double(a.width()) / ns;
        for (int s = 0; s < ns; ++s) { double cx = a.left() + (s + 0.5) * slot, bw = slot * 0.35; QColor col(PAL[s % 8]); const auto &d = ys_[s];
            double mn = *std::min_element(d.begin(), d.end()), mx = *std::max_element(d.begin(), d.end()), q1 = qpct(d, .25), q2 = qpct(d, .5), q3 = qpct(d, .75);
            p.setPen(QPen(col, 2)); p.drawLine(QPointF(cx, Y(mn)), QPointF(cx, Y(q1))); p.drawLine(QPointF(cx, Y(q3)), QPointF(cx, Y(mx)));
            p.drawLine(QPointF(cx - bw / 2, Y(mn)), QPointF(cx + bw / 2, Y(mn))); p.drawLine(QPointF(cx - bw / 2, Y(mx)), QPointF(cx + bw / 2, Y(mx)));
            QColor fc = col; fc.setAlpha(70); p.setBrush(fc); p.drawRect(QRectF(cx - bw, Y(q3), bw * 2, Y(q1) - Y(q3))); p.setPen(QPen(tx, 2)); p.drawLine(QPointF(cx - bw, Y(q2)), QPointF(cx + bw, Y(q2)));
            p.setPen(tx); p.drawText(QRectF(cx - slot / 2, a.bottom() + 4, slot, 16), Qt::AlignCenter, s < names_.size() ? names_[s] : QString()); }
        return;
    }
    bool numX = type_ == Scatter && xn_.size() == n; double xlo = 0, xhi = n;
    if (numX) { xlo = *std::min_element(xn_.begin(), xn_.end()); xhi = *std::max_element(xn_.begin(), xn_.end()); if (xhi <= xlo) xhi = xlo + 1; }
    auto X = [&](int i) { return numX ? a.left() + (xn_[i] - xlo) / (xhi - xlo) * a.width() : a.left() + (i + 0.5) / n * a.width(); };
    auto YY = [&](double v) { double b0 = Y(qBound(lo, 0.0, hi)); return b0 + (Y(v) - b0) * prog_; };
    p.setPen(tx); int step = qMax(1, n / 10);
    if (numX) { p.drawText(a.left(), a.bottom() + 16, QString::number(xlo, 'g', 5)); p.drawText(a.right() - 40, a.bottom() + 16, QString::number(xhi, 'g', 5)); }
    else for (int i = 0; i < n; i += step) p.drawText(QRectF(X(i) - 30, a.bottom() + 4, 60, 16), Qt::AlignCenter, (i < xl_.size() ? xl_[i] : QString::number(i + 1)).left(8));
    for (int s = 0; s < ns; ++s) {
        QColor col(PAL[s % 8]); const auto &d = ys_[s];
        if (type_ == Bar) { double gw = double(a.width()) / n * 0.8, bw = gw / ns; p.setPen(Qt::NoPen); p.setBrush(col); for (int i = 0; i < n; ++i) p.drawRect(QRectF(X(i) - gw / 2 + s * bw, qMin(YY(d[i]), Y(0)), bw, std::fabs(YY(d[i]) - Y(0)))); }
        else if (type_ == Scatter) { p.setPen(Qt::NoPen); p.setBrush(col); for (int i = 0; i < n; ++i) p.drawEllipse(QPointF(X(i), YY(d[i])), 4, 4); }
        else { QPolygonF poly; for (int i = 0; i < n; ++i) poly << QPointF(X(i), YY(d[i]));
            if (type_ == Area) { QPolygonF ar = poly; ar << QPointF(X(n - 1), Y(0)) << QPointF(X(0), Y(0)); QColor fc = col; fc.setAlpha(80); p.setPen(Qt::NoPen); p.setBrush(fc); p.drawPolygon(ar); }
            p.setPen(QPen(col, 2.2)); p.setBrush(Qt::NoBrush); p.drawPolyline(poly); p.setBrush(col); for (const QPointF &pt : poly) p.drawEllipse(pt, 3, 3); }
    }
}

void HeroBanner::paintEvent(QPaintEvent *) {
    QPainter p(this); p.setRenderHint(QPainter::Antialiasing); QRectF r(rect()); QPainterPath path; path.addRoundedRect(r.adjusted(0.5, 0.5, -0.5, -0.5), 22, 22); p.setClipPath(path);
    QColor b = acc_; b.setHsv((b.hue() + 40) % 360, qMin(255, b.saturation() + 30), qMax(120, b.value() - 40)); QLinearGradient g(r.topLeft(), r.bottomRight()); g.setColorAt(0, acc_.lighter(115)); g.setColorAt(1, b); p.fillRect(r, g);
    p.setPen(Qt::NoPen); for (int i = 0; i < 5; ++i) { double x = r.width() * (0.12 + 0.2 * i) + std::sin(ph_ * 0.9 + i) * 40, y = r.height() * 0.5 + std::cos(ph_ * 0.7 + i * 1.7) * r.height() * 0.38; p.setBrush(QColor(255, 255, 255, 22 + 8 * i)); p.drawEllipse(QPointF(x, y), 36 + i * 20, 36 + i * 20); }
    QFont f = font(); f.setPointSize(21); f.setBold(true); p.setFont(f); p.setPen(Qt::white); p.drawText(QRectF(28, 16, r.width() - 56, 42), Qt::AlignLeft | Qt::AlignVCenter, "Your complete computational workspace");
    f.setPointSize(12); f.setBold(false); p.setFont(f); p.setPen(QColor(255, 255, 255, 225)); p.drawText(QRectF(28, 62, r.width() - 56, 30), Qt::AlignLeft | Qt::AlignVCenter, "200+ calculators   ·   graphs   ·   statistics   ·   science   ·   100% offline");
}
void VisualView::setVisual(const QString &name, const QVector<double> &v) {
    static const QStringList K{"Circle", "Rectangle", "Triangle (3 sides)", "Pythagoras", "Sphere", "Cylinder", "Cone", "Trapezoid", "Quadratic equation", "Projectile", "BMI", "Loan EMI", "Compound interest"};
    name_ = name; v_ = v; setVisible(K.contains(name)); update(); }
void VisualView::paintEvent(QPaintEvent *) {
    QPainter p(this); p.setRenderHint(QPainter::Antialiasing); const double W = width(), H = height();
    const QColor tx = dark_ ? QColor("#f5f5f7") : QColor("#1d1d1f"), t2 = dark_ ? QColor("#98989f") : QColor("#6e6e73"), card = dark_ ? QColor("#2c2c2e") : QColor("#ffffff"), bd = dark_ ? QColor("#3d3d40") : QColor("#d9d9de");
    QColor ac("#0a84ff"), fill = ac; fill.setAlpha(55); p.setPen(QPen(bd, 1)); p.setBrush(card); p.drawRoundedRect(QRectF(0.5, 0.5, W - 1, H - 1), 14, 14);
    auto txt = [&](const QString &s, QPointF pt) { p.save(); p.setPen(tx); p.drawText(pt, s); p.restore(); };
    auto V = [&](int i) { return i < v_.size() ? v_[i] : 0.0; }; auto num = [](double x) { return QString::number(x, 'g', 5); };
    const QRectF box(20, 14, W - 40, H - 28); const QPointF c = box.center(); const QString &n = name_;
    auto fit = [&](double wu, double hu) { return qMin(box.width() * 0.7 / qMax(wu, 1e-9), box.height() * 0.72 / qMax(hu, 1e-9)); };
    p.setPen(QPen(ac, 2.5)); p.setBrush(fill);
    if (n == "Circle") { double R = qMin(box.width(), box.height()) * 0.42; p.drawEllipse(c, R, R); p.setPen(QPen(t2, 1.5, Qt::DashLine)); p.drawLine(c, QPointF(c.x() + R, c.y())); txt("r = " + num(V(0)), QPointF(c.x() + R * 0.15, c.y() - 6)); }
    else if (n == "Rectangle") { double s = fit(V(0), V(1)); QRectF r(0, 0, V(0) * s, V(1) * s); r.moveCenter(c); p.drawRect(r); txt(num(V(0)), QPointF(c.x() - 10, r.bottom() + 16)); txt(num(V(1)), QPointF(r.right() + 8, c.y() + 4)); }
    else if (n == "Triangle (3 sides)") { double a = V(0), b = V(1), cs = V(2), x = cs > 0 ? (b * b + cs * cs - a * a) / (2 * cs) : 0, y2 = b * b - x * x;
        if (y2 <= 0 || cs <= 0) txt("These sides cannot form a triangle", QPointF(24, H / 2)); else { double y = std::sqrt(y2), mn = qMin(0.0, x), mx = qMax(cs, x), s = fit(mx - mn, y), ox = c.x() - (mn + mx) / 2 * s, oy = box.bottom() - 0.1 * box.height();
            QPointF A(ox, oy), B(ox + cs * s, oy), C(ox + x * s, oy - y * s); p.drawPolygon(QPolygonF() << A << B << C); txt(num(cs), QPointF((A.x() + B.x()) / 2 - 8, oy + 14)); txt(num(b), QPointF((A.x() + C.x()) / 2 - 22, (A.y() + C.y()) / 2)); txt(num(a), QPointF((B.x() + C.x()) / 2 + 6, (B.y() + C.y()) / 2)); } }
    else if (n == "Pythagoras") { double a = V(0), b = V(1), s = fit(a, b); QPointF P0(c.x() - a * s / 2, box.bottom() - 10), P1(P0.x() + a * s, P0.y()), P2(P0.x(), P0.y() - b * s); p.drawPolygon(QPolygonF() << P0 << P1 << P2); p.drawRect(QRectF(P0.x(), P0.y() - 10, 10, 10));
        txt("a = " + num(a), QPointF((P0.x() + P1.x()) / 2 - 20, P0.y() + 2 + 12)); txt("b = " + num(b), QPointF(P0.x() - 48, (P0.y() + P2.y()) / 2)); txt("c = " + num(std::sqrt(a * a + b * b)), QPointF((P1.x() + P2.x()) / 2 + 6, (P1.y() + P2.y()) / 2)); }
    else if (n == "Sphere") { double R = qMin(box.width(), box.height()) * 0.42; QRadialGradient g(c.x() - R * 0.3, c.y() - R * 0.3, R * 1.3); g.setColorAt(0, ac.lighter(170)); g.setColorAt(1, ac.darker(140)); p.setBrush(g); p.drawEllipse(c, R, R);
        p.setBrush(Qt::NoBrush); p.setPen(QPen(QColor(255, 255, 255, 140), 1.3, Qt::DashLine)); p.drawEllipse(c, R, R * 0.3); txt("r = " + num(V(0)), QPointF(c.x() + R + 8, c.y())); }
    else if (n == "Cylinder" || n == "Cone") { bool cone = n == "Cone"; double s = fit(2 * V(0), V(1) + V(0) * 0.7), rx = V(0) * s, ry = rx * 0.32, hh = V(1) * s; double top = c.y() - hh / 2, bot = c.y() + hh / 2;
        if (!cone) { p.drawEllipse(QPointF(c.x(), top), rx, ry); p.drawLine(QPointF(c.x() - rx, top), QPointF(c.x() - rx, bot)); p.drawLine(QPointF(c.x() + rx, top), QPointF(c.x() + rx, bot)); p.setBrush(Qt::NoBrush); p.drawArc(QRectF(c.x() - rx, bot - ry, 2 * rx, 2 * ry), 180 * 16, 180 * 16); }
        else { p.drawEllipse(QPointF(c.x(), bot), rx, ry); p.drawLine(QPointF(c.x(), top), QPointF(c.x() - rx, bot)); p.drawLine(QPointF(c.x(), top), QPointF(c.x() + rx, bot)); }
        txt("r = " + num(V(0)), QPointF(c.x() + rx * 0.2, (cone ? bot : top) + 4)); txt("h = " + num(V(1)), QPointF(c.x() + rx + 8, c.y())); }
    else if (n == "Trapezoid") { double a = V(0), b = V(1), h = V(2), s = fit(qMax(a, b), h); QPointF m(c.x(), c.y() + h * s / 2); p.drawPolygon(QPolygonF() << QPointF(m.x() - a * s / 2, m.y()) << QPointF(m.x() + a * s / 2, m.y()) << QPointF(m.x() + b * s / 2, m.y() - h * s) << QPointF(m.x() - b * s / 2, m.y() - h * s));
        txt(num(a), QPointF(m.x() - 8, m.y() + 15)); txt(num(b), QPointF(m.x() - 8, m.y() - h * s - 6)); txt("h = " + num(h), QPointF(m.x() + qMax(a, b) * s / 2 + 8, c.y())); }
    else if (n == "Quadratic equation") { double a = V(0), b = V(1), cc0 = V(2); if (a == 0) { txt("a must not be zero for a parabola", QPointF(24, H / 2)); }
        else { double xv = -b / (2 * a), disc = b * b - 4 * a * cc0, span = disc > 0 ? qMax(2.0, std::sqrt(disc) / std::fabs(a) * 1.6) : 4.0; QVector<QPointF> pts; double ymin = 1e300, ymax = -1e300; QVector<double> xs, ys;
            for (int i = 0; i <= 120; ++i) { double x = xv - span + 2 * span * i / 120, y = a * x * x + b * x + cc0; xs << x; ys << y; ymin = qMin(ymin, y); ymax = qMax(ymax, y); } ymin = qMin(ymin, 0.0); ymax = qMax(ymax, 0.0); if (ymax - ymin < 1e-9) ymax = ymin + 1;
            auto X = [&](double x) { return box.left() + (x - (xv - span)) / (2 * span) * box.width(); }; auto Y = [&](double y) { return box.bottom() - (y - ymin) / (ymax - ymin) * box.height(); };
            p.setPen(QPen(t2, 1)); p.drawLine(QPointF(box.left(), Y(0)), QPointF(box.right(), Y(0))); QPolygonF poly; for (int i = 0; i < xs.size(); ++i) poly << QPointF(X(xs[i]), Y(ys[i])); p.setPen(QPen(ac, 2.5)); p.setBrush(Qt::NoBrush); p.drawPolyline(poly);
            if (disc >= 0) { p.setPen(Qt::NoPen); p.setBrush(QColor("#ff9500")); for (double sg : {-1.0, 1.0}) { double r = (-b + sg * std::sqrt(disc)) / (2 * a); p.drawEllipse(QPointF(X(r), Y(0)), 5, 5); txt(num(r), QPointF(X(r) + 6, Y(0) - 8)); } } else txt("No real roots", QPointF(box.left() + 6, box.top() + 14)); } }
    else if (n == "Projectile") { double v0 = V(0), th = V(1) * M_PI / 180, g = 9.80665, R = v0 * v0 * std::sin(2 * th) / g, Hm = std::pow(v0 * std::sin(th), 2) / (2 * g), T = 2 * v0 * std::sin(th) / g;
        if (R <= 0 || Hm <= 0) txt("Use a speed above 0 and an angle between 0 and 90 degrees", QPointF(24, H / 2)); else { double s = qMin(box.width() * 0.9 / R, box.height() * 0.78 / Hm); QPolygonF poly; for (int i = 0; i <= 80; ++i) { double t = T * i / 80; poly << QPointF(box.left() + 10 + v0 * std::cos(th) * t * s, box.bottom() - 6 - (v0 * std::sin(th) * t - g * t * t / 2) * s); }
            p.setPen(QPen(t2, 1)); p.drawLine(QPointF(box.left(), box.bottom() - 6), QPointF(box.right(), box.bottom() - 6)); p.setPen(QPen(ac, 2.5)); p.setBrush(Qt::NoBrush); p.drawPolyline(poly); txt("Range " + num(R) + " m", QPointF(box.left() + 12, box.top() + 12)); txt("Peak " + num(Hm) + " m", QPointF(box.left() + 12, box.top() + 28)); } }
    else if (n == "BMI") { double w = V(0), h = V(1) / 100, bmi = h > 0 ? w / (h * h) : 0; const double B[] = {15, 18.5, 25, 30, 40}; const QColor C[] = {QColor("#5ac8fa"), QColor("#34c759"), QColor("#ff9f0a"), QColor("#ff3b30")};
        QRectF bar(box.left() + 6, c.y() - 4, box.width() - 12, 22); p.setPen(Qt::NoPen); for (int i = 0; i < 4; ++i) { double x0 = bar.left() + (B[i] - 15) / 25 * bar.width(), x1 = bar.left() + (B[i + 1] - 15) / 25 * bar.width(); p.setBrush(C[i]); p.drawRect(QRectF(x0, bar.top(), x1 - x0, bar.height())); }
        double mx = bar.left() + (qBound(15.0, bmi, 40.0) - 15) / 25 * bar.width(); p.setBrush(tx); p.drawPolygon(QPolygonF() << QPointF(mx, bar.top() - 2) << QPointF(mx - 7, bar.top() - 14) << QPointF(mx + 7, bar.top() - 14));
        QString cat = bmi < 18.5 ? "Underweight" : bmi < 25 ? "Healthy range" : bmi < 30 ? "Overweight" : "Obese"; txt("BMI " + QString::number(bmi, 'f', 1) + "  ·  " + cat, QPointF(bar.left(), bar.top() - 26)); txt("15", QPointF(bar.left(), bar.bottom() + 16)); txt("25", QPointF(bar.left() + 0.4 * bar.width() - 6, bar.bottom() + 16)); txt("40", QPointF(bar.right() - 14, bar.bottom() + 16)); }
    else if (n == "Loan EMI") { double P = V(0), i = V(1) / 1200, nm = V(2), emi = i ? P * i * std::pow(1 + i, nm) / (std::pow(1 + i, nm) - 1) : (nm > 0 ? P / nm : 0), total = emi * nm, frac = total > 0 ? (total - P) / total : 0; double R = qMin(box.width(), box.height()) * 0.36; QRectF rc(c.x() - R - box.width() * 0.18, c.y() - R, 2 * R, 2 * R);
        p.setBrush(Qt::NoBrush); p.setPen(QPen(ac, 20, Qt::SolidLine, Qt::FlatCap)); p.drawArc(rc, 90 * 16, -int(360 * 16 * (1 - frac))); p.setPen(QPen(QColor("#ff3b30"), 20, Qt::SolidLine, Qt::FlatCap)); p.drawArc(rc, 90 * 16 - int(360 * 16 * (1 - frac)), -int(360 * 16 * frac));
        txt("EMI", QPointF(rc.center().x() - 12, rc.center().y() - 2)); txt(QString::number(emi, 'f', 0), QPointF(rc.center().x() - 24, rc.center().y() + 16)); double lx = rc.right() + 24; p.setPen(Qt::NoPen); p.setBrush(ac); p.drawRect(QRectF(lx, c.y() - 22, 12, 12)); p.setBrush(QColor("#ff3b30")); p.drawRect(QRectF(lx, c.y() + 2, 12, 12));
        txt("Principal " + QString::number(P, 'f', 0), QPointF(lx + 20, c.y() - 11)); txt("Interest " + QString::number(total - P, 'f', 0), QPointF(lx + 20, c.y() + 13)); }
    else if (n == "Compound interest") { double P = V(0), r = V(1) / 100, t = qBound(0.1, V(2), 60.0), cn = qMax(1.0, V(3)), end = P * std::pow(1 + r / cn, cn * t); QPolygonF area; double top = qMax(end, P) * 1.05; if (top <= 0) top = 1;
        for (int k = 0; k <= 60; ++k) { double yrs = t * k / 60, a = P * std::pow(1 + r / cn, cn * yrs); area << QPointF(box.left() + 6 + k / 60.0 * (box.width() - 12), box.bottom() - 16 - a / top * (box.height() - 36)); }
        QPolygonF poly = area; poly << QPointF(box.right() - 6, box.bottom() - 16) << QPointF(box.left() + 6, box.bottom() - 16); p.setPen(Qt::NoPen); p.setBrush(fill); p.drawPolygon(poly); p.setPen(QPen(ac, 2.5)); p.setBrush(Qt::NoBrush); p.drawPolyline(area);
        p.setPen(QPen(t2, 1, Qt::DashLine)); double y0 = box.bottom() - 16 - P / top * (box.height() - 36); p.drawLine(QPointF(box.left() + 6, y0), QPointF(box.right() - 6, y0)); txt("Start " + QString::number(P, 'f', 0), QPointF(box.left() + 8, y0 - 6)); txt("After " + QString::number(t, 'g', 3) + " years: " + QString::number(end, 'f', 0), QPointF(box.left() + 8, box.top() + 12)); }
}
