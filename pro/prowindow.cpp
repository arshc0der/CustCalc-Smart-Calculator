#include "prowindow.h"
#include "prowidgets.h"
#include "expr.h"
#include "../custcalc.h"
#include <QApplication>
#include <QBoxLayout>
#include <QGridLayout>
#include <QFormLayout>
#include <QStackedWidget>
#include <QListWidget>
#include <QLineEdit>
#include <QLabel>
#include <QTextEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QComboBox>
#include <QTabWidget>
#include <QToolButton>
#include <QStatusBar>
#include <QFrame>
#include <QScrollArea>
#include <QPdfWriter>
#include <QPageSize>
#include <QTextDocument>
#include <QBuffer>
#include <QDateTime>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QMap>
#include <QPair>
#include <QSignalBlocker>
#include <QSlider>
#include <QButtonGroup>
#include <QFileDialog>
#include <QInputDialog>
#include <QMessageBox>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QSvgRenderer>
#include <QPainter>
#include <QPixmap>
#include <QRegularExpression>
#include <cmath>
#include <algorithm>
#include <functional>

static QPushButton *btn(const QString &t, const QString &kind = QString()) {
    auto *b = new QPushButton(t); if (!kind.isEmpty()) b->setProperty("kind", kind); b->setCursor(Qt::PointingHandCursor); return b;
}
static QString money(double v) { return std::isfinite(v) ? QLocale().toString(v, 'f', 2) : "—"; }

QIcon ProWindow::icon(const QString &name) const {
    QFile f(":/resources/pro/" + name + ".svg"); f.open(QIODevice::ReadOnly);
    QByteArray s = f.readAll().replace("currentColor", dark_ ? "#c6c6c6" : "#161616");
    QSvgRenderer r(s); QPixmap pm(40, 40); pm.fill(Qt::transparent); QPainter p(&pm); r.render(&p); return QIcon(pm);
}

ProWindow::ProWindow() {
    setWindowTitle("CustCalc Pro");
    setWindowIcon(QIcon(":/resources/pro/logo.svg"));
    resize(1280, 820); setMinimumSize(900, 600);               // fully resizable
    auto *root = new QWidget; auto *col = new QVBoxLayout(root); col->setContentsMargins(0, 0, 0, 0); col->setSpacing(0);
    auto *hdr = new QWidget; hdr->setObjectName("header"); hdr->setFixedHeight(48);
    auto *hl = new QHBoxLayout(hdr); hl->setContentsMargins(16, 0, 16, 0);
    auto *logo = new QLabel; logo->setPixmap(QPixmap(":/resources/pro/logo.svg").scaled(24, 24)); logo->setStyleSheet("background:transparent");
    auto *title = new QLabel("<b>CustCalc</b> Pro"); title->setObjectName("title");
    themeBtn_ = btn("Light / Dark", "ghost"); auto *pdfBtn = btn("Export PDF", "ghost"); hl->addWidget(logo); hl->addWidget(title); hl->addStretch(); hl->addWidget(pdfBtn); hl->addWidget(themeBtn_);
    connect(pdfBtn, &QPushButton::clicked, this, &ProWindow::exportPdf);
    col->addWidget(hdr);
    auto *body = new QHBoxLayout; body->setSpacing(0); col->addLayout(body, 1);
    nav_ = new QListWidget; nav_->setObjectName("nav"); nav_->setFixedWidth(210); nav_->setIconSize(QSize(20, 20));
    pages_ = new QStackedWidget; body->addWidget(nav_); body->addWidget(pages_, 1);
    for (QWidget *pg : {buildHome(), buildDashboard(), buildCalculator(), buildGraph(), buildStats(), buildLab(), buildFinance(), buildProgrammer(), buildConverter(), buildAI(), buildWorkspace()}) pages_->addWidget(pg);
    statusBar()->showMessage("CustCalc Pro 2.0  ·  Open source (MIT)  ·  Works offline  ·  Your data stays on this device");
    setCentralWidget(root);
    connect(themeBtn_, &QPushButton::clicked, this, [this] { applyTheme(!dark_); });
    connect(nav_, &QListWidget::currentRowChanged, this, [this](int r) {
        if (r == 11) {                                           // original CustCalc window (history + unit converter)
            if (!classic_) classic_ = new CustCalc; classic_->show(); classic_->raise(); nav_->setCurrentRow(lastRow_); return;
        }
        lastRow_ = r; pages_->setCurrentIndex(r);
        if (r == 0 && homeHist_ && hist_) { homeHist_->clear(); for (int i = 0; i < qMin(5, hist_->count()); ++i) homeHist_->addItem(hist_->item(i)->text()); }
    });
    QSettings s("CustCalc", "Pro"); applyTheme(s.value("dark", false).toBool());
    nav_->setCurrentRow(0);
}

void ProWindow::applyTheme(bool dark) {
    dark_ = dark; QSettings("CustCalc", "Pro").setValue("dark", dark);
    // IBM Carbon tokens: white / g100 themes, blue 60 primary, square corners
    QString bg = dark ? "#161616" : "#f4f4f4", l1 = dark ? "#262626" : "#ffffff", l2 = dark ? "#393939" : "#e8e8e8",
            tx = dark ? "#f4f4f4" : "#161616", bd = dark ? "#393939" : "#e0e0e0", gb = dark ? "#6f6f6f" : "#393939";
    QString qss = R"(
QMainWindow,QWidget{background:@bg;color:@tx;font-family:"IBM Plex Sans","Segoe UI","Helvetica Neue",sans-serif;font-size:14px}
#header{background:#161616;border-bottom:1px solid #393939} #header QLabel{background:transparent;color:#f4f4f4;font-size:15px}
QPushButton{background:#0f62fe;color:#fff;border:none;border-radius:0;padding:10px 16px;text-align:left;min-height:20px}
QPushButton:hover{background:#0353e9} QPushButton:pressed{background:#002d9c}
QPushButton[kind="key"]{background:@l2;color:@tx;text-align:center;font-size:16px} QPushButton[kind="key"]:hover{background:@bd}
QPushButton[kind="op"]{background:@gb;color:#fff;text-align:center;font-size:16px} QPushButton[kind="eq"]{text-align:center;font-size:18px}
QPushButton[kind="ghost"]{background:transparent;border:1px solid #6f6f6f;color:#f4f4f4;padding:6px 14px}
QPushButton[kind="alt"]{background:transparent;border:1px solid #0f62fe;color:#0f62fe} QPushButton[kind="alt"]:hover{background:#0f62fe;color:#fff}
QPushButton:checked{background:#002d9c}
QLineEdit,QTextEdit,QPlainTextEdit,QComboBox,QListWidget#hist{background:@l2;color:@tx;border:none;border-bottom:1px solid @gb;border-radius:0;padding:8px}
QLineEdit:focus,QTextEdit:focus,QPlainTextEdit:focus,QComboBox:focus{border:2px solid #0f62fe}
QComboBox QAbstractItemView{background:@l1;color:@tx;selection-background-color:#0f62fe}
QListWidget#nav{background:@l1;border:none;border-right:1px solid @bd;padding:8px 0;outline:0}
QListWidget#nav::item{height:40px;padding-left:12px;border-left:3px solid transparent} QListWidget#nav::item:hover{background:@l2}
QListWidget#nav::item:selected{background:@l2;border-left:3px solid #0f62fe;color:@tx}
QTabWidget::pane{border:none} QTabBar::tab{background:@l2;color:@tx;padding:8px 16px;border:none} QTabBar::tab:selected{background:#0f62fe;color:#fff}
#res{font-family:"IBM Plex Mono",Consolas,monospace;font-size:38px;font-weight:300;color:#0f62fe;background:transparent}
#disp{font-family:"IBM Plex Mono",Consolas,monospace;font-size:26px}
QLabel#out{background:@l2;padding:12px;font-family:"IBM Plex Mono",Consolas,monospace;font-size:15px}
QToolButton{background:@l2;border:none;border-radius:0} QToolButton:hover{background:@bd} QToolButton:checked{background:#0f62fe}
QToolTip{background:#161616;color:#f4f4f4;border:1px solid #393939;padding:4px}
QSlider::groove:horizontal{height:4px;background:@gb} QSlider::handle:horizontal{background:#0f62fe;width:14px;margin:-6px 0}
QLabel h3{font-weight:400} QPushButton[kind="key"]{min-height:46px}
QPushButton[kind="tile"]{background:@l1;color:@tx;border:1px solid @bd;border-top:3px solid transparent;padding:16px;min-height:88px;text-align:left;font-size:14px}
QPushButton[kind="tile"]:hover{border-top:3px solid #0f62fe;background:@l2}
#h1{font-size:34px;font-weight:300;background:transparent} #sub{color:#8d8d8d;font-size:15px;background:transparent}
QStatusBar{background:@l1;color:#8d8d8d;border-top:1px solid @bd} QLabel[kind="h2"]{font-size:18px;font-weight:600}
QFrame#card{background:@l1;border:1px solid @bd} QFrame#card QLabel{background:transparent} #bodyw{background:transparent} QScrollArea{border:none;background:transparent}
QScrollBar:vertical{background:@bg;width:10px} QScrollBar::handle:vertical{background:@gb;min-height:24px}
)";
    qss.replace("@bg", bg).replace("@l1", l1).replace("@l2", l2).replace("@tx", tx).replace("@bd", bd).replace("@gb", gb);
    setStyleSheet(qss);
    const char *names[] = {"home", "dash", "calc", "graph", "stats", "lab", "fin", "prog", "conv", "ai", "pen", "classic"};
    const char *labels[] = {"Home", "My Dashboard", "Calculator", "Graph 2D / 3D", "Statistics", "Math Lab", "Finance", "Programmer", "Unit Converter", "AI Assistant", "Whiteboard", "Classic App"};
    int keep = nav_->currentRow(); QSignalBlocker blk(nav_); nav_->clear();
    for (int i = 0; i < 12; ++i) nav_->addItem(new QListWidgetItem(icon(names[i]), labels[i]));
    nav_->setCurrentRow(keep < 0 ? 0 : keep);
    for (auto &pr : iconBtns_) pr.first->setIcon(icon(pr.second));
    if (chart_) chart_->setDark(dark);
    for (auto *c : dashCards_) for (auto *g : c->findChildren<GraphView *>()) g->setDark(dark);
    if (g2_) { g2_->setDark(dark); g3_->setDark(dark); }
}

/* ---------------- Calculator ---------------- */
/* ---------------- Home dashboard ---------------- */
QWidget *ProWindow::buildHome() {
    auto *w = new QWidget; auto *v = new QVBoxLayout(w); v->setContentsMargins(32, 28, 32, 20); v->setSpacing(6);
    auto *t = new QLabel("Welcome to CustCalc Pro"); t->setObjectName("h1");
    auto *s = new QLabel("Calculate, graph, analyse data and teach — one fast, offline, open-source workspace."); s->setObjectName("sub");
    v->addWidget(t); v->addWidget(s); v->addSpacing(14);
    struct Tile { const char *ic, *title, *desc; int row; };
    const Tile tiles[] = {
        {"dash", "My Dashboard", "Pin several calculators, graphs and notes on one screen", 1},
        {"calc", "Calculator", "Basic, scientific, engineering and statistical modes with steps", 2},
        {"graph", "Graph 2D / 3D", "Plot up to four equations and 3D surfaces. Type, press Enter", 3},
        {"stats", "Statistics", "Summary, histogram, regression and normal distribution", 4},
        {"lab", "Math Lab", "Vectors, matrices, derivatives and integrals", 5},
        {"fin", "Finance", "EMI, loans, compound interest, SIP and tax", 6},
        {"prog", "Programmer", "Binary, hex, octal, bitwise and memory sizes", 7},
        {"conv", "Unit Converter", "Length, mass, temperature, data, speed, energy", 8},
        {"ai", "AI Assistant", "Ask in plain words, offline or with an online AI model", 9},
        {"pen", "Whiteboard", "Teach and create with pens, shapes, text and colors", 10}};
    auto *g = new QGridLayout; g->setSpacing(8);
    for (int i = 0; i < 10; ++i) {
        auto *b = new QPushButton(QString("%1\n%2").arg(tiles[i].title, tiles[i].desc)); b->setProperty("kind", "tile"); b->setIconSize(QSize(28, 28)); b->setCursor(Qt::PointingHandCursor);
        b->setIcon(icon(tiles[i].ic)); iconBtns_.append({b, tiles[i].ic}); int row = tiles[i].row; g->addWidget(b, i / 4, i % 4);
        connect(b, &QPushButton::clicked, this, [this, row] { nav_->setCurrentRow(row); });
    }
    v->addLayout(g); v->addSpacing(14);
    auto *h2 = new QLabel("Recent calculations"); h2->setProperty("kind", "h2"); v->addWidget(h2);
    homeHist_ = new QListWidget; homeHist_->setObjectName("hist"); homeHist_->setMaximumHeight(150);
    homeHist_->addItems(QSettings("CustCalc", "Pro").value("history").toStringList().mid(0, 5)); v->addWidget(homeHist_); v->addStretch();
    return w;
}

QWidget *ProWindow::buildCalculator() {
    auto *w = new QWidget; auto *h = new QHBoxLayout(w); h->setContentsMargins(16, 16, 16, 16); h->setSpacing(16);
    auto *left = new QVBoxLayout; h->addLayout(left, 2);
    auto *modes = new QComboBox; modes->addItems({"Basic", "Scientific", "Engineering", "Statistical"});
    disp_ = new QLineEdit; disp_->setObjectName("disp"); disp_->setPlaceholderText("Type an expression, e.g. 2x^2 + sin(pi/2). Constants: pi e g c h kB q NA");
    res_ = new QLabel("0"); res_->setObjectName("res"); res_->setAlignment(Qt::AlignRight | Qt::AlignVCenter); res_->setMinimumHeight(60);
    auto *tools = new QHBoxLayout; degBtn_ = btn("DEG", "alt"); degBtn_->setCheckable(true);
    auto *ocr = btn("Solve from image (OCR)", "alt"); tools->addWidget(degBtn_); tools->addWidget(ocr); tools->addStretch();
    left->addWidget(modes); left->addWidget(disp_); left->addWidget(res_); left->addLayout(tools);
    extra_ = new QGridLayout; extra_->setSpacing(2); left->addLayout(extra_);
    auto *pad = new QGridLayout; pad->setSpacing(2); left->addLayout(pad, 1);
    const char *keys[][3] = {{"AC","ac","key"},{"(","(","key"},{")",")","key"},{"⌫","bk","key"},{"7","7","key"},{"8","8","key"},{"9","9","key"},{"÷","/","op"},
        {"4","4","key"},{"5","5","key"},{"6","6","key"},{"×","*","op"},{"1","1","key"},{"2","2","key"},{"3","3","key"},{"−","-","op"},
        {"0","0","key"},{".",".","key"},{"=","eq","eq"},{"+","+","op"}};
    for (int i = 0; i < 20; ++i) {
        auto *b = btn(keys[i][0], keys[i][2]); b->setMinimumHeight(52); QString k = keys[i][1]; pad->addWidget(b, i / 4, i % 4);
        connect(b, &QPushButton::clicked, this, [this, k] {
            if (k == "ac") disp_->clear(); else if (k == "bk") disp_->backspace(); else if (k == "eq") { evalNow(true); return; } else disp_->insert(k);
            disp_->setFocus(); });
    }
    auto *right = new QVBoxLayout; h->addLayout(right, 1);
    right->addWidget(new QLabel("<h3>Step by step</h3>")); steps_ = new QTextEdit; steps_->setReadOnly(true); steps_->setPlaceholderText("Press = to see every step."); right->addWidget(steps_, 2);
    right->addWidget(new QLabel("<h3>History</h3>")); hist_ = new QListWidget; hist_->setObjectName("hist"); right->addWidget(hist_, 2);
    auto *clr = btn("Clear history", "alt"); right->addWidget(clr);
    QSettings s("CustCalc", "Pro"); hist_->addItems(s.value("history").toStringList());
    connect(modes, &QComboBox::currentTextChanged, this, &ProWindow::setMode); setMode("Scientific"); modes->setCurrentText("Scientific");
    connect(disp_, &QLineEdit::textChanged, this, [this] { evalNow(false); });
    connect(disp_, &QLineEdit::returnPressed, this, [this] { evalNow(true); });
    connect(degBtn_, &QPushButton::toggled, this, [this](bool on) { deg_ = on; degBtn_->setText(on ? "DEG ✓" : "DEG"); evalNow(false); });
    connect(ocr, &QPushButton::clicked, this, &ProWindow::solveFromImage);
    connect(hist_, &QListWidget::itemClicked, this, [this](QListWidgetItem *i) { disp_->setText(i->text().section(" = ", 0, 0)); });
    connect(clr, &QPushButton::clicked, this, [this] { hist_->clear(); QSettings("CustCalc", "Pro").remove("history"); });
    return w;
}
void ProWindow::setMode(const QString &m) {
    while (QLayoutItem *it = extra_->takeAt(0)) { delete it->widget(); delete it; }
    QStringList k;
    if (m == "Scientific") k = {"sin(","cos(","tan(","asin(","acos(","atan(","ln(","log(","sqrt(","^","!","pi","e","abs(","exp(","cbrt("};
    else if (m == "Engineering") k = {"g","c","h","kB","q","eps0","NA","Rg","sqrt(","^","pow(","1e"};
    else if (m == "Statistical") k = {"sum(","mean(","median(","stdev(","var(","min(","max(","nCr(","nPr(",",","fact("};
    for (int i = 0; i < k.size(); ++i) {
        auto *b = btn(k[i], "key"); QString t = k[i]; extra_->addWidget(b, i / 4, i % 4);
        connect(b, &QPushButton::clicked, this, [this, t] { disp_->insert(t); disp_->setFocus(); });
    }
}
void ProWindow::evalNow(bool commit) {
    QString s = disp_->text().trimmed();
    if (s.isEmpty()) { res_->setText("0"); res_->setStyleSheet(""); return; }
    cc::Expr e(s.toStdString()); std::vector<std::string> st; std::string err; double v = NAN;
    cc::Ctx c; c.deg = deg_; c.x = 0; c.y = 0; c.a = 1; if (commit) c.steps = &st;
    if (e.ok()) v = e.eval(c, &err); else err = e.error();
    if (!err.empty()) { res_->setStyleSheet("color:#da1e28;font-size:16px"); res_->setText(commit ? QString::fromStdString(err) : "…"); return; }
    res_->setStyleSheet(""); res_->setText(QString::fromStdString(cc::fmt(v)));
    if (!commit) return;
    QString out; int n = 1; for (auto &x : st) out += QString::number(n++) + ". " + QString::fromStdString(x) + "\n";
    steps_->setPlainText(out.isEmpty() ? "Nothing to reduce." : out + "\nResult: " + res_->text());
    hist_->insertItem(0, s + " = " + res_->text()); while (hist_->count() > 50) delete hist_->takeItem(50);
    QStringList l; for (int i = 0; i < hist_->count(); ++i) l << hist_->item(i)->text();
    QSettings("CustCalc", "Pro").setValue("history", l);
}
void ProWindow::solveFromImage() {
    QString f = QFileDialog::getOpenFileName(this, "Photo of an equation", QString(), "Images (*.png *.jpg *.jpeg *.bmp)");
    if (f.isEmpty()) return;
    QProcess p; p.start("tesseract", {f, "stdout", "--psm", "7"});      // requires Tesseract OCR installed
    if (!p.waitForStarted(3000) || !p.waitForFinished(20000)) { QMessageBox::information(this, "OCR", "Tesseract OCR was not found. Install it (https://github.com/tesseract-ocr/tesseract) and make sure 'tesseract' is on PATH."); return; }
    QString t = QString::fromUtf8(p.readAllStandardOutput()).trimmed();
    t.replace(QRegularExpression("[xX×]"), "*").replace("÷", "/").remove(QRegularExpression("[^0-9+\\-*/^().a-zA-Z, ]"));
    disp_->setText(t.trimmed()); evalNow(true);
}

/* ---------------- Graph ---------------- */
QWidget *ProWindow::buildGraph() {
    static const char *PAL[] = {"#0f62fe", "#da1e28", "#198038", "#8a3ffc"};
    auto *w = new QWidget; auto *v = new QVBoxLayout(w); v->setContentsMargins(16, 16, 16, 16);
    auto *eqs = new QGridLayout; QVector<QLineEdit *> f2; const char *def[] = {"sin(a*x)/x", "x^2/10", "", ""};
    for (int i = 0; i < 4; ++i) {
        auto *dot = new QLabel("■"); dot->setStyleSheet(QString("color:%1;background:transparent").arg(PAL[i]));
        auto *e = new QLineEdit(def[i]); e->setPlaceholderText(QString("y%1 = f(x)   — press Enter to plot").arg(i + 1)); f2 << e; eqs->addWidget(dot, i / 2, (i % 2) * 2); eqs->addWidget(e, i / 2, (i % 2) * 2 + 1);
    }
    auto *f3 = new QLineEdit("sin(sqrt(x^2+y^2))*2"); f3->setPlaceholderText("z = f(x, y)   — press Enter to plot");
    auto *row = new QHBoxLayout; auto *plot = btn("Plot (Enter)"); plot->setIcon(icon("plot")); iconBtns_.append({plot, "plot"});
    auto *an = btn("Animate a", "alt"), *ro = btn("Auto-rotate 3D", "alt"), *rs = btn("Reset view");
    an->setCheckable(true); ro->setCheckable(true);
    row->addWidget(new QLabel("3D z =")); row->addWidget(f3, 1); row->addWidget(plot); row->addWidget(an); row->addWidget(ro); row->addWidget(rs);
    v->addLayout(eqs); v->addLayout(row);
    auto *tabs = new QTabWidget; g2_ = new GraphView(false); g3_ = new GraphView(true);
    tabs->addTab(g2_, "2D plot (drag = pan, wheel = zoom)"); tabs->addTab(g3_, "3D surface (drag = rotate, wheel = zoom)"); v->addWidget(tabs, 1);
    auto go = [=] { QStringList l; for (auto *e : f2) l << e->text(); g2_->setFormulas(l); g3_->setFormulas({f3->text()}); };
    go();
    for (auto *e : f2) connect(e, &QLineEdit::returnPressed, this, go);
    connect(f3, &QLineEdit::returnPressed, this, [=] { go(); tabs->setCurrentIndex(1); });
    connect(plot, &QPushButton::clicked, this, go);
    connect(an, &QPushButton::toggled, this, [this](bool on) { g2_->setAnimate(on); g3_->setAnimate(on); });
    connect(ro, &QPushButton::toggled, this, [this](bool on) { g3_->setRotate(on); });
    connect(rs, &QPushButton::clicked, this, [this] { g2_->resetView(); g3_->resetView(); });
    return w;
}

/* ---------------- Statistics ---------------- */
static QVector<double> nums(const QString &t) { QVector<double> v; for (const QString &p : t.split(QRegularExpression("[\\s,;]+"), Qt::SkipEmptyParts)) { bool ok; double d = p.toDouble(&ok); if (ok) v << d; } return v; }
static double pct(QVector<double> s, double q) { std::sort(s.begin(), s.end()); double i = q * (s.size() - 1); int lo = int(i); return lo + 1 < s.size() ? s[lo] + (i - lo) * (s[lo + 1] - s[lo]) : s[lo]; }
static QString statText(const QVector<double> &x, const QVector<double> &y) {
    int n = x.size(); if (n < 2) return "Enter at least 2 numbers (space, comma or new line separated)";
    double sum = 0; for (double v : x) sum += v; double mean = sum / n, m2 = 0, m3 = 0; for (double v : x) { m2 += (v - mean) * (v - mean); m3 += std::pow(v - mean, 3); }
    double sd = std::sqrt(m2 / (n - 1)), sdp = std::sqrt(m2 / n), skew = m2 > 0 ? (m3 / n) / std::pow(m2 / n, 1.5) : 0;
    QMap<double, int> cnt; int best = 0; for (double v : x) best = qMax(best, ++cnt[v]); QStringList modes; if (best > 1) for (auto it = cnt.begin(); it != cnt.end(); ++it) if (it.value() == best) modes << QString::number(it.key());
    auto g = [](double v) { return QString::number(v, 'g', 8); };
    QString o = QString("n = %1     sum = %2\nmean = %3     median = %4\nmode = %5\nmin = %6     max = %7     range = %8\nQ1 = %9     Q3 = %10     IQR = %11\nvariance (sample) = %12\nstd dev (sample) = %13     (population) = %14\nstd error = %15     skewness = %16")
        .arg(n).arg(g(sum)).arg(g(mean)).arg(g(pct(x, .5))).arg(modes.isEmpty() ? "none" : modes.join(", ")).arg(g(pct(x, 0))).arg(g(pct(x, 1))).arg(g(pct(x, 1) - pct(x, 0)))
        .arg(g(pct(x, .25))).arg(g(pct(x, .75))).arg(g(pct(x, .75) - pct(x, .25))).arg(g(m2 / (n - 1))).arg(g(sd)).arg(g(sdp)).arg(g(sd / std::sqrt(double(n)))).arg(g(skew));
    if (y.size() == n) {
        double sy = 0, sxy = 0; for (int i = 0; i < n; ++i) sy += y[i]; double my = sy / n, syy = 0; for (int i = 0; i < n; ++i) { sxy += (x[i] - mean) * (y[i] - my); syy += (y[i] - my) * (y[i] - my); }
        if (m2 > 0 && syy > 0) { double m = sxy / m2, r = sxy / std::sqrt(m2 * syy); o += QString("\n\nRegression  y = %1 x + %2\ncorrelation r = %3     R² = %4").arg(g(m)).arg(g(my - m * mean)).arg(g(r)).arg(g(r * r)); }
    }
    return o;
}
QWidget *ProWindow::buildStats() {
    auto *w = new QWidget; auto *h = new QHBoxLayout(w); h->setContentsMargins(16, 16, 16, 16); h->setSpacing(16);
    auto *l = new QVBoxLayout; h->addLayout(l, 1);
    auto *dx = new QPlainTextEdit("12 15 11 18 20 15 9 14 17 15 22 13"), *dy = new QPlainTextEdit; dx->setMaximumHeight(90); dy->setMaximumHeight(70);
    dy->setPlaceholderText("Optional Y values (same count as X) for regression and scatter plot");
    auto *out = new QLabel; out->setObjectName("out"); out->setTextFormat(Qt::PlainText);
    statsOut_ = out; l->addWidget(new QLabel("<h3>Data set (X)</h3>")); l->addWidget(dx); l->addWidget(dy); l->addWidget(out); l->addStretch();
    auto *r = new QVBoxLayout; h->addLayout(r, 1); chart_ = new StatChart; r->addWidget(chart_, 1);
    auto *nf = new QFormLayout; auto *mu = new QLineEdit("0"), *sg = new QLineEdit("1"), *xv = new QLineEdit("1.96"); nf->addRow("Mean μ", mu); nf->addRow("Std dev σ", sg); nf->addRow("x", xv);
    auto *no = new QLabel; no->setObjectName("out"); r->addWidget(new QLabel("<h3>Normal distribution</h3>")); r->addLayout(nf); r->addWidget(no);
    auto upd = [=] { auto x = nums(dx->toPlainText()), y = nums(dy->toPlainText()); out->setText(statText(x, y)); chart_->setData(x, y.size() == x.size() ? y : QVector<double>()); };
    auto nupd = [=] { double m = mu->text().toDouble(), s = sg->text().toDouble(), x = xv->text().toDouble(); if (s <= 0) { no->setText("σ must be > 0"); return; }
        double z = (x - m) / s, cdf = 0.5 * (1 + std::erf(z / std::sqrt(2.0))); no->setText(QString("z = %1\npdf f(x) = %2\nP(X ≤ x) = %3\nP(X > x) = %4").arg(z, 0, 'g', 6).arg(std::exp(-z * z / 2) / (s * std::sqrt(2 * M_PI)), 0, 'g', 6).arg(cdf, 0, 'g', 6).arg(1 - cdf, 0, 'g', 6)); };
    connect(dx, &QPlainTextEdit::textChanged, this, upd); connect(dy, &QPlainTextEdit::textChanged, this, upd);
    for (auto *e : {mu, sg, xv}) connect(e, &QLineEdit::textChanged, this, nupd);
    upd(); nupd(); return w;
}

/* ---------------- Unit converter ---------------- */
QWidget *ProWindow::buildConverter() {
    typedef QList<QPair<QString, double>> UL;
    static const QMap<QString, UL> D = {
        {"Length", UL{{"m",1},{"km",1000},{"cm",.01},{"mm",.001},{"mile",1609.344},{"yard",.9144},{"foot",.3048},{"inch",.0254}}},
        {"Mass", UL{{"kg",1},{"g",.001},{"mg",1e-6},{"tonne",1000},{"pound",.45359237},{"ounce",.028349523}}},
        {"Time", UL{{"second",1},{"minute",60},{"hour",3600},{"day",86400},{"week",604800}}},
        {"Data", UL{{"byte",1},{"KB",1024},{"MB",1048576},{"GB",1073741824},{"TB",1099511627776.0}}},
        {"Speed", UL{{"m/s",1},{"km/h",.2777778},{"mph",.44704},{"knot",.5144444}}},
        {"Area", UL{{"m²",1},{"km²",1e6},{"hectare",1e4},{"acre",4046.8564},{"ft²",.09290304}}},
        {"Energy", UL{{"joule",1},{"kJ",1000},{"calorie",4.184},{"kcal",4184},{"kWh",3.6e6}}},
        {"Temperature", UL{{"°C",0},{"°F",0},{"K",0}}}};
    auto *w = new QWidget; auto *v = new QVBoxLayout(w); v->setContentsMargins(16, 16, 16, 16);
    auto *cat = new QComboBox; cat->addItems(D.keys()); auto *from = new QComboBox, *to = new QComboBox; auto *val = new QLineEdit("1"); auto *out = new QLabel; out->setObjectName("out");
    auto *sw = btn("Swap", "alt"); auto *row = new QHBoxLayout; row->addWidget(val, 2); row->addWidget(from, 1); row->addWidget(sw); row->addWidget(to, 1);
    v->addWidget(new QLabel("<h3>Unit converter</h3>")); v->addWidget(cat); v->addLayout(row); v->addWidget(out); v->addStretch();
    auto calc = [=] {
        double x = val->text().toDouble(), r = 0; QString c = cat->currentText(), a = from->currentText(), b = to->currentText();
        if (c == "Temperature") { double C = a == "°C" ? x : a == "°F" ? (x - 32) * 5 / 9 : x - 273.15; r = b == "°C" ? C : b == "°F" ? C * 9 / 5 + 32 : C + 273.15; }
        else { double ff = 0, tf = 1; for (const auto &p : D[c]) { if (p.first == a) ff = p.second; if (p.first == b) tf = p.second; } r = x * ff / tf; }
        out->setText(QString("%1 %2  =  %3 %4").arg(x).arg(a).arg(r, 0, 'g', 10).arg(b)); };
    auto fill = [=] { QSignalBlocker b1(from), b2(to); from->clear(); to->clear(); for (const auto &p : D[cat->currentText()]) { from->addItem(p.first); to->addItem(p.first); } to->setCurrentIndex(qMin(1, to->count() - 1)); calc(); };
    connect(cat, QOverload<int>::of(&QComboBox::currentIndexChanged), this, fill);
    connect(from, QOverload<int>::of(&QComboBox::currentIndexChanged), this, calc); connect(to, QOverload<int>::of(&QComboBox::currentIndexChanged), this, calc);
    connect(val, &QLineEdit::textChanged, this, calc);
    connect(sw, &QPushButton::clicked, this, [=] { int i = from->currentIndex(); from->setCurrentIndex(to->currentIndex()); to->setCurrentIndex(i); });
    fill(); return w;
}

/* ---------------- My Dashboard: several tools on one screen ---------------- */
void ProWindow::relayoutDash() {
    while (QLayoutItem *it = dashGrid_->takeAt(0)) delete it;
    for (int i = 0; i < dashCards_.size(); ++i) { dashCards_[i]->setMinimumHeight(260); dashGrid_->addWidget(dashCards_[i], i / 3, i % 3, Qt::AlignTop); }
    for (int c = 0; c < 3; ++c) dashGrid_->setColumnStretch(c, 1);
}
void ProWindow::addDashWidget(const QString &kind) {
    auto *card = new QFrame; card->setObjectName("card"); auto *cv = new QVBoxLayout(card); cv->setContentsMargins(12, 8, 12, 12);
    auto *bar = new QHBoxLayout; auto *t = new QLabel(kind); t->setProperty("kind", "h2"); auto *x = new QToolButton; x->setText("✕"); x->setToolTip("Remove from dashboard");
    bar->addWidget(t, 1); bar->addWidget(x); cv->addLayout(bar);
    auto *body = new QWidget; body->setObjectName("bodyw"); auto *b = new QVBoxLayout(body); b->setContentsMargins(0, 0, 0, 0); cv->addWidget(body, 1);
    auto field = [&](const QString &ph, const QString &d) { auto *e = new QLineEdit(d); e->setPlaceholderText(ph); b->addWidget(e); return e; };
    auto lab = [&] { auto *l = new QLabel; l->setObjectName("out"); l->setTextFormat(Qt::PlainText); l->setWordWrap(true); b->addWidget(l); return l; };
    if (kind == "Calculator") {
        auto *e = field("Type an expression, e.g. 2*(3+4)^2", ""); auto *r = lab();
        connect(e, &QLineEdit::textChanged, this, [=] { if (e->text().trimmed().isEmpty()) { r->clear(); return; } cc::Expr ex(e->text().toStdString()); std::string er; cc::Ctx c; c.deg = deg_; double v = NAN;
            if (ex.ok()) v = ex.eval(c, &er); else er = ex.error(); r->setText(er.empty() ? QString::fromStdString(cc::fmt(v)) : "…"); });
    } else if (kind == "Graph") {
        auto *e = field("f(x), press Enter", "sin(x)"); auto *g = new GraphView(false); g->setMinimumHeight(180); g->setDark(dark_); g->setFormulas({e->text()}); b->addWidget(g, 1);
        connect(e, &QLineEdit::returnPressed, this, [=] { g->setFormulas({e->text()}); });
    } else if (kind == "Loan EMI") {
        auto *p = field("Principal", "500000"), *r = field("Rate % p.a.", "9"), *y = field("Years", "5"); auto *o = lab();
        auto up = [=] { double P = p->text().toDouble(), i = r->text().toDouble() / 1200, n = y->text().toDouble() * 12, emi = i ? P * i * std::pow(1 + i, n) / (std::pow(1 + i, n) - 1) : P / n;
            o->setText(QString("EMI %1 / month\nInterest %2").arg(money(emi), money(emi * n - P))); };
        for (auto *e : {p, r, y}) connect(e, &QLineEdit::textChanged, this, up); up();
    } else if (kind == "Percentage") {
        auto *a = field("Percent", "15"), *v = field("Value", "240"); auto *o = lab();
        auto up = [=] { double A = a->text().toDouble(), V = v->text().toDouble(); o->setText(QString("%1% of %2 = %3\n%2 + %1% = %4\n%2 − %1% = %5\n%2 is %6% of ... (÷%1)").arg(A).arg(V).arg(A * V / 100).arg(V * (1 + A / 100)).arg(V * (1 - A / 100)).arg(A ? V / A * 100 : 0)); };
        for (auto *e : {a, v}) connect(e, &QLineEdit::textChanged, this, up); up();
    } else if (kind == "Statistics") {
        auto *d = new QPlainTextEdit("4 8 15 16 23 42"); d->setMaximumHeight(60); b->addWidget(d); auto *o = lab();
        connect(d, &QPlainTextEdit::textChanged, this, [=] { o->setText(statText(nums(d->toPlainText()), {})); }); o->setText(statText(nums(d->toPlainText()), {}));
    } else { auto *n = new QPlainTextEdit; n->setPlaceholderText("Notes…"); b->addWidget(n, 1); }
    dashCards_.append(card); dashKinds_.append(kind); QSettings("CustCalc", "Pro").setValue("dash", dashKinds_);
    connect(x, &QToolButton::clicked, this, [=] { int i = dashCards_.indexOf(card); if (i < 0) return; dashCards_.removeAt(i); dashKinds_.removeAt(i); card->hide(); card->deleteLater();
        QSettings("CustCalc", "Pro").setValue("dash", dashKinds_); relayoutDash(); });
    relayoutDash();
}
QWidget *ProWindow::buildDashboard() {
    auto *w = new QWidget; auto *v = new QVBoxLayout(w); v->setContentsMargins(16, 16, 16, 16);
    auto *top = new QHBoxLayout; auto *t = new QLabel("My Dashboard"); t->setObjectName("h1"); t->setStyleSheet("font-size:26px");
    auto *kind = new QComboBox; kind->addItems({"Calculator", "Graph", "Loan EMI", "Percentage", "Statistics", "Notes"}); kind->setFixedWidth(170);
    auto *add = btn("Add widget"); add->setIcon(icon("add")); iconBtns_.append({add, "add"});
    top->addWidget(t); top->addStretch(); top->addWidget(kind); top->addWidget(add); v->addLayout(top);
    auto *sc = new QScrollArea; sc->setWidgetResizable(true); auto *inner = new QWidget; inner->setObjectName("bodyw"); dashGrid_ = new QGridLayout(inner); dashGrid_->setSpacing(12); sc->setWidget(inner); v->addWidget(sc, 1);
    QSettings s("CustCalc", "Pro"); QStringList init = s.contains("dash") ? s.value("dash").toStringList() : QStringList{"Calculator", "Graph", "Loan EMI"};
    for (const QString &k : init) addDashWidget(k);
    connect(add, &QPushButton::clicked, this, [this, kind] { addDashWidget(kind->currentText()); });
    return w;
}

/* ---------------- AI assistant (offline smart parser + optional online model) ---------------- */
static QString nlExpr(QString s) {
    s = s.toLower().trimmed(); s.remove(QRegularExpression("^(what is|what's|calculate|compute|find|solve|evaluate)\\s+")); s.remove(QRegularExpression("[?=!.]+$"));
    struct R { const char *re, *to; };
    static const R rules[] = {
        {"(\\d+\\.?\\d*)\\s*(?:%|percent)\\s*of\\s*(.+)", "(\\1/100)*(\\2)"}, {"square root of\\s*(.+)", "sqrt(\\1)"}, {"cube root of\\s*(.+)", "cbrt(\\1)"},
        {"(?:natural log|ln) of\\s*(.+)", "ln(\\1)"}, {"(?:log|logarithm) of\\s*(.+)", "log(\\1)"}, {"factorial of\\s*(\\d+)", "fact(\\1)"},
        {"(?:average|mean) of\\s*(.+)", "mean(\\1)"}, {"sum of\\s*(.+)", "sum(\\1)"}, {"median of\\s*(.+)", "median(\\1)"}, {"(?:std|standard deviation) of\\s*(.+)", "stdev(\\1)"},
        {"(.+?)\\s+squared", "(\\1)^2"}, {"(.+?)\\s+cubed", "(\\1)^3"}, {"(.+?)\\s+to the power(?: of)?\\s+(.+)", "(\\1)^(\\2)"}};
    for (const R &r : rules) s.replace(QRegularExpression(r.re), r.to);
    s.replace(" and ", ",").replace(" plus ", "+").replace(" minus ", "-").replace(" multiplied by ", "*").replace(" times ", "*").replace(" divided by ", "/").replace(" over ", "/");
    return s;
}
QWidget *ProWindow::buildAI() {
    auto *w = new QWidget; auto *v = new QVBoxLayout(w); v->setContentsMargins(16, 16, 16, 16);
    auto *q = new QLineEdit; q->setPlaceholderText("Ask in plain words:  15% of 240  ·  square root of 144  ·  mean of 4, 8 and 12  ·  5 factorial…");
    auto *off = btn("Solve offline"), *on = btn("Ask AI (online)", "alt"); auto *row = new QHBoxLayout; row->addWidget(q, 1); row->addWidget(off); row->addWidget(on);
    auto *key = new QLineEdit; key->setEchoMode(QLineEdit::Password); key->setPlaceholderText("API key (kept in memory only)");
    auto *model = new QLineEdit("claude-sonnet-5-5"), *ep = new QLineEdit("https://api.anthropic.com/v1/messages");
    auto *cfg = new QHBoxLayout; cfg->addWidget(key, 2); cfg->addWidget(model, 1); cfg->addWidget(ep, 2);
    auto *out = new QTextEdit; out->setReadOnly(true); out->setPlaceholderText("Answers and worked steps appear here.");
    auto *note = new QLabel("Offline mode runs entirely on your device. Online mode sends only your question text to the endpoint you configure, using your own API key."); note->setObjectName("sub"); note->setWordWrap(true);
    v->addWidget(new QLabel("<h3>AI Math Assistant</h3>")); v->addLayout(row); v->addLayout(cfg); v->addWidget(note); v->addWidget(out, 1);
    auto solve = [=] {
        QString e = nlExpr(q->text()); cc::Expr ex(e.toStdString()); std::vector<std::string> st; cc::Ctx c; c.deg = deg_; c.steps = &st; std::string er; double r = NAN;
        if (ex.ok()) r = ex.eval(c, &er); else er = ex.error();
        if (!er.empty()) { out->setPlainText("I couldn't solve that offline (" + QString::fromStdString(er) + ").\nTry a form like “15% of 240” or “sqrt(144)”, or use Ask AI (online)."); return; }
        QString t = "Interpreted as:  " + e + "\n\n"; int n = 1; for (auto &x : st) t += QString::number(n++) + ". " + QString::fromStdString(x) + "\n";
        out->setPlainText(t + "\nAnswer:  " + QString::fromStdString(cc::fmt(r)));
    };
    connect(off, &QPushButton::clicked, this, solve); connect(q, &QLineEdit::returnPressed, this, solve);
    connect(on, &QPushButton::clicked, this, [=] {
        if (key->text().isEmpty() || q->text().trimmed().isEmpty()) { out->setPlainText("Enter a question and your API key first."); return; }
        out->setPlainText("Thinking…"); auto *nam = new QNetworkAccessManager(this); QNetworkRequest rq{QUrl(ep->text())};
        rq.setHeader(QNetworkRequest::ContentTypeHeader, "application/json"); rq.setRawHeader("x-api-key", key->text().toUtf8()); rq.setRawHeader("anthropic-version", "2023-06-01");
        QJsonObject body{{"model", model->text()}, {"max_tokens", 1024}, {"system", "You are a friendly maths and science tutor. Solve step by step, show the working, end with the final answer. Plain text, no markdown tables."},
                         {"messages", QJsonArray{QJsonObject{{"role", "user"}, {"content", q->text()}}}}};
        QNetworkReply *rep = nam->post(rq, QJsonDocument(body).toJson(QJsonDocument::Compact));
        connect(rep, &QNetworkReply::finished, this, [=] {
            QByteArray data = rep->readAll(); QJsonObject d = QJsonDocument::fromJson(data).object();
            if (d.isEmpty()) out->setPlainText("Network error: " + rep->errorString());
            else if (d.contains("error")) out->setPlainText("API error: " + d["error"].toObject()["message"].toString());
            else { QString t; for (const auto &c : d["content"].toArray()) t += c.toObject()["text"].toString(); out->setPlainText(t.isEmpty() ? QString::fromUtf8(data) : t); }
            rep->deleteLater(); nam->deleteLater(); });
    });
    return w;
}

/* ---------------- PDF report ---------------- */
void ProWindow::exportPdf() {
    QString f = QFileDialog::getSaveFileName(this, "Export PDF report", "CustCalc-report.pdf", "PDF (*.pdf)"); if (f.isEmpty()) return;
    auto img = [](const QPixmap &pm) { QByteArray b; QBuffer buf(&b); buf.open(QIODevice::WriteOnly); pm.save(&buf, "PNG"); return QString("<p><img width='620' src='data:image/png;base64,%1'/></p>").arg(QString::fromLatin1(b.toBase64())); };
    auto esc = [](const QString &t) { return t.toHtmlEscaped().replace("\n", "<br>"); };
    QString h = "<h1 style='color:#0f62fe'>CustCalc Pro report</h1><p>" + QDateTime::currentDateTime().toString() + "</p>";
    if (!steps_->toPlainText().isEmpty()) h += "<h2>Latest calculation</h2><p><b>" + esc(disp_->text()) + "</b></p><p>" + esc(steps_->toPlainText()) + "</p>";
    if (hist_->count()) { h += "<h2>History</h2><ul>"; for (int i = 0; i < qMin(50, hist_->count()); ++i) h += "<li>" + esc(hist_->item(i)->text()) + "</li>"; h += "</ul>"; }
    if (statsOut_ && !statsOut_->text().isEmpty()) h += "<h2>Statistics</h2><p>" + esc(statsOut_->text()) + "</p>" + img(chart_->grab());
    h += "<h2>Graph</h2>" + img(g2_->grab());
    if (!notes_->toPlainText().isEmpty()) h += "<h2>Notes</h2><p>" + esc(notes_->toPlainText()) + "</p>";
    h += "<h2>Whiteboard</h2>" + img(board_->grab());
    QTextDocument d; d.setHtml(h); QPdfWriter pdf(f); pdf.setPageSize(QPageSize(QPageSize::A4)); pdf.setPageMargins(QMarginsF(15, 15, 15, 15), QPageLayout::Millimeter); d.print(&pdf);
    QMessageBox::information(this, "PDF report", "Saved to:\n" + f);
}

/* ---------------- Finance ---------------- */
QWidget *ProWindow::buildFinance() {
    auto *w = new QWidget; auto *h = new QHBoxLayout(w); h->setContentsMargins(16, 16, 16, 16); h->setSpacing(16);
    auto mk = [&](const QString &t, QStringList lab, QStringList def, QLabel *&out, std::function<QString(QVector<double>)> fn) {
        auto *col = new QVBoxLayout; col->addWidget(new QLabel("<h3>" + t + "</h3>")); auto *form = new QFormLayout; col->addLayout(form);
        auto *edits = new QVector<QLineEdit *>; out = new QLabel; out->setObjectName("out"); out->setTextFormat(Qt::RichText); col->addWidget(out); col->addStretch(); h->addLayout(col, 1);
        QLabel *o = out;
        for (int i = 0; i < lab.size(); ++i) { auto *e = new QLineEdit(def[i]); form->addRow(lab[i], e); edits->append(e); }
        auto upd = [=] { QVector<double> v; for (auto *e : *edits) v << e->text().toDouble(); o->setText(fn(v)); };
        for (auto *e : *edits) connect(e, &QLineEdit::textChanged, this, upd); upd();
    };
    QLabel *a, *b, *c, *d;
    mk("Loan / EMI", {"Principal", "Rate % p.a.", "Years"}, {"1000000", "8.5", "20"}, a, [](QVector<double> v) {
        double r = v[1] / 1200, n = v[2] * 12, emi = r ? v[0] * r * std::pow(1 + r, n) / (std::pow(1 + r, n) - 1) : v[0] / n;
        return QString("EMI: <b>%1</b> / month<br>Total paid: %2<br>Total interest: %3").arg(money(emi), money(emi * n), money(emi * n - v[0])); });
    mk("Compound interest + SIP", {"Initial", "Monthly add", "Rate % p.a.", "Years", "Compounds / yr"}, {"10000", "500", "10", "15", "12"}, b, [](QVector<double> v) {
        double i = v[2] / 100 / v[4], bal = v[0]; int m = int(v[3] * 12);
        for (int k = 0; k < m; ++k) bal = bal * std::pow(1 + i, v[4] / 12) + v[1];
        double put = v[0] + v[1] * m; return QString("Future value: <b>%1</b><br>Invested: %2<br>Growth: %3").arg(money(bal), money(put), money(bal - put)); });
    mk("Tax / GST", {"Amount", "Tax %"}, {"5000", "18"}, c, [](QVector<double> v) {
        double t = v[1] / 100; return QString("Tax: <b>%1</b><br>Total with tax: %2<br>If tax-inclusive: %3 + %4 tax").arg(money(v[0] * t), money(v[0] * (1 + t)), money(v[0] / (1 + t)), money(v[0] - v[0] / (1 + t))); });
    Q_UNUSED(d);
    return w;
}

/* ---------------- Programmer ---------------- */
QWidget *ProWindow::buildProgrammer() {
    auto *w = new QWidget; auto *v = new QVBoxLayout(w); v->setContentsMargins(16, 16, 16, 16);
    auto *val = new QLineEdit("255"); auto *base = new QComboBox; base->addItems({"Decimal (10)", "Hex (16)", "Binary (2)", "Octal (8)"});
    auto *o1 = new QLabel; o1->setObjectName("out");
    auto *ba = new QLineEdit("12"), *bb = new QLineEdit("10"); auto *o2 = new QLabel; o2->setObjectName("out");
    auto *mem = new QLineEdit("1073741824"); auto *o3 = new QLabel; o3->setObjectName("out");
    for (QLabel *l : {o1, o2, o3}) l->setTextFormat(Qt::PlainText);
    auto *r1 = new QHBoxLayout; r1->addWidget(val, 2); r1->addWidget(base, 1);
    auto *r2 = new QHBoxLayout; r2->addWidget(new QLabel("A")); r2->addWidget(ba); r2->addWidget(new QLabel("B")); r2->addWidget(bb);
    v->addWidget(new QLabel("<h3>Number bases</h3>")); v->addLayout(r1); v->addWidget(o1);
    v->addWidget(new QLabel("<h3>Bitwise (decimal A, B)</h3>")); v->addLayout(r2); v->addWidget(o2);
    v->addWidget(new QLabel("<h3>Memory size (bytes)</h3>")); v->addWidget(mem); v->addWidget(o3); v->addStretch();
    auto upd = [=] {
        const int bs[] = {10, 16, 2, 8}; bool ok = false; qulonglong n = val->text().trimmed().toULongLong(&ok, bs[base->currentIndex()]);
        o1->setText(ok ? QString("DEC  %1\nHEX  %2\nOCT  %3\nBIN  %4").arg(n).arg(QString::number(n, 16).toUpper()).arg(QString::number(n, 8)).arg(QString::number(n, 2)) : "Invalid number for this base");
        bool oa, ob; qulonglong A = ba->text().toULongLong(&oa), B = bb->text().toULongLong(&ob);
        o2->setText(oa && ob ? QString("A AND B = %1\nA OR  B = %2\nA XOR B = %3\nA << 1  = %4\nA >> 1  = %5\nNOT A (64-bit) = %6").arg(A & B).arg(A | B).arg(A ^ B).arg(A << 1).arg(A >> 1).arg(~A) : "Enter whole numbers");
        bool om; double M = mem->text().toDouble(&om); QString s; const char *u[] = {"B","KB","MB","GB","TB","PB"};
        for (int i = 0; om && i < 6; ++i) s += QString::number(M / std::pow(1024, i), 'g', 8) + " " + u[i] + "\n"; o3->setText(om ? s.trimmed() : "Invalid");
    };
    for (auto *e : {val, ba, bb, mem}) connect(e, &QLineEdit::textChanged, this, upd);
    connect(base, QOverload<int>::of(&QComboBox::currentIndexChanged), this, upd); upd();
    return w;
}

/* ---------------- Workspace (projects, notes, whiteboard) ---------------- */
QString ProWindow::projectDir() const { QString d = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/projects"; QDir().mkpath(d); return d; }
QWidget *ProWindow::buildWorkspace() {
    auto *w = new QWidget; auto *v = new QVBoxLayout(w); v->setContentsMargins(16, 16, 16, 16);
    auto *top = new QHBoxLayout; proj_ = new QComboBox; auto *np = btn("New project", "alt"), *sv = btn("Save"); sv->setIcon(icon("save")); iconBtns_.append({sv, "save"});
    top->addWidget(new QLabel("Project:")); top->addWidget(proj_, 1); top->addWidget(np); top->addWidget(sv); v->addLayout(top);
    notes_ = new QPlainTextEdit; notes_->setPlaceholderText("Lesson notes, derivations, ideas…"); notes_->setMaximumHeight(80); v->addWidget(notes_);
    board_ = new Board;
    auto ib = [&](const QString &ic, const QString &tip, bool chk) { auto *b = new QToolButton; b->setToolTip(tip); b->setCheckable(chk); b->setIconSize(QSize(20, 20)); b->setFixedSize(40, 40); b->setIcon(icon(ic)); iconBtns_.append({b, ic}); return b; };
    auto *tb = new QHBoxLayout; tb->setSpacing(2); auto *grp = new QButtonGroup(this);
    const char *tn[] = {"pen", "marker", "eraser", "line", "arrow", "rect", "ellipse", "text"}, *tt[] = {"Pen", "Highlighter", "Eraser", "Line", "Arrow", "Rectangle", "Ellipse", "Text"};
    for (int i = 0; i < 8; ++i) { auto *b = ib(tn[i], tt[i], true); grp->addButton(b, i); tb->addWidget(b); connect(b, &QToolButton::clicked, this, [this, i] { board_->setTool(Board::Tool(i)); }); if (!i) b->setChecked(true); }
    tb->addSpacing(12);
    for (const char *c : {"#161616", "#0f62fe", "#da1e28", "#198038", "#ff832b", "#8a3ffc", "#f1c21b", "#ffffff"}) {
        auto *b = new QToolButton; b->setFixedSize(24, 24); b->setToolTip("Color"); b->setStyleSheet(QString("background:%1;border:2px solid #8d8d8d").arg(c)); tb->addWidget(b);
        connect(b, &QToolButton::clicked, this, [this, c] { board_->setColor(QColor(c)); });
    }
    auto *sz = new QSlider(Qt::Horizontal); sz->setRange(1, 20); sz->setValue(3); sz->setFixedWidth(90); sz->setToolTip("Size"); tb->addSpacing(8); tb->addWidget(sz);
    auto *bg = new QComboBox; bg->addItems({"White", "Grid", "Blackboard", "Dark"}); bg->setFixedWidth(120); tb->addWidget(bg); tb->addStretch();
    auto *un = ib("undo", "Undo", false), *re = ib("redo", "Redo", false), *im = ib("image", "Insert the current 2D graph", false), *ex = ib("save", "Export PNG", false), *cl = ib("trash", "Clear board", false);
    for (auto *b : {un, re, im, ex, cl}) tb->addWidget(b);
    v->addLayout(tb); v->addWidget(board_, 1);
    connect(sz, &QSlider::valueChanged, this, [this](int s) { board_->setSize(s); });
    connect(bg, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int i) { board_->setBackground(i); if (i >= 2) board_->setColor(Qt::white); });
    connect(un, &QToolButton::clicked, this, [this] { board_->undo(); }); connect(re, &QToolButton::clicked, this, [this] { board_->redo(); });
    connect(im, &QToolButton::clicked, this, [this] { board_->insertPixmap(g2_->grab()); });
    connect(ex, &QToolButton::clicked, this, [this] { QString f = QFileDialog::getSaveFileName(this, "Export board", "board.png", "PNG (*.png)"); if (!f.isEmpty() && !board_->exportPng(f)) QMessageBox::warning(this, "Export", "Could not save the file."); });
    connect(cl, &QToolButton::clicked, this, [this] { board_->clearBoard(); });
    for (const QString &f : QDir(projectDir()).entryList({"*.json"}, QDir::Files)) proj_->addItem(QFileInfo(f).baseName());
    connect(np, &QPushButton::clicked, this, [this] {
        QString n = QInputDialog::getText(this, "New project", "Project name:").trimmed().remove(QRegularExpression("[^\\w \\-]"));
        if (n.isEmpty()) return; if (proj_->findText(n) < 0) proj_->addItem(n); proj_->setCurrentText(n); notes_->clear(); board_->clearBoard(); saveProject(); });
    connect(sv, &QPushButton::clicked, this, &ProWindow::saveProject);
    connect(proj_, &QComboBox::currentTextChanged, this, &ProWindow::loadProject);
    if (proj_->count()) loadProject(proj_->currentText());
    return w;
}

/* ---------------- Math Lab: vectors, matrices, calculus ---------------- */
static QVector<double> vec(const QString &s) { QVector<double> v; for (const QString &p : s.split(',', Qt::SkipEmptyParts)) v << p.toDouble(); return v; }
static QString matInfo(const QString &s) {
    QVector<QVector<double>> A; for (const QString &r : s.split(';', Qt::SkipEmptyParts)) A << vec(r);
    int n = A.size(); if (!n) return "Rows separated by ;  values by ,   e.g. 1,2;3,4";
    for (auto &r : A) if (r.size() != n) return "Matrix must be square";
    QVector<QVector<double>> I(n, QVector<double>(n, 0)), T = I; for (int i = 0; i < n; ++i) { I[i][i] = 1; for (int j = 0; j < n; ++j) T[j][i] = A[i][j]; }
    double det = 1;
    for (int c = 0; c < n; ++c) {
        int p = c; for (int r = c + 1; r < n; ++r) if (std::fabs(A[r][c]) > std::fabs(A[p][c])) p = r;
        if (std::fabs(A[p][c]) < 1e-12) { det = 0; break; }
        if (p != c) { std::swap(A[p], A[c]); std::swap(I[p], I[c]); det = -det; }
        double d = A[c][c]; det *= d; for (int j = 0; j < n; ++j) { A[c][j] /= d; I[c][j] /= d; }
        for (int r = 0; r < n; ++r) if (r != c) { double f = A[r][c]; for (int j = 0; j < n; ++j) { A[r][j] -= f * A[c][j]; I[r][j] -= f * I[c][j]; } }
    }
    auto show = [](const QVector<QVector<double>> &M) { QString o; for (auto &r : M) { QStringList l; for (double x : r) l << QString::number(x, 'g', 6); o += "  [ " + l.join("  ") + " ]\n"; } return o; };
    return QString("det = %1\nTranspose:\n%2").arg(det, 0, 'g', 8).arg(show(T)) + (det == 0 ? "Not invertible (det = 0)" : "Inverse:\n" + show(I));
}
QWidget *ProWindow::buildLab() {
    auto *w = new QWidget; auto *h = new QHBoxLayout(w); h->setContentsMargins(16, 16, 16, 16); h->setSpacing(16);
    auto card = [&](const QString &t, QStringList lab, QStringList def, std::function<QString(QStringList)> fn) {
        auto *col = new QVBoxLayout; col->addWidget(new QLabel("<h3>" + t + "</h3>")); auto *form = new QFormLayout; col->addLayout(form);
        auto *out = new QLabel; out->setObjectName("out"); out->setTextFormat(Qt::PlainText); col->addWidget(out); col->addStretch(); h->addLayout(col, 1);
        auto *es = new QVector<QLineEdit *>; for (int i = 0; i < lab.size(); ++i) { auto *e = new QLineEdit(def[i]); form->addRow(lab[i], e); es->append(e); }
        auto upd = [=] { QStringList l; for (auto *e : *es) l << e->text(); out->setText(fn(l)); };
        for (auto *e : *es) connect(e, &QLineEdit::textChanged, this, upd); upd(); };
    card("Vectors (3D)", {"A", "B"}, {"1,2,3", "4,5,6"}, [](QStringList s) {
        auto a = vec(s[0]), b = vec(s[1]); if (a.size() != 3 || b.size() != 3) return QString("Enter 3 comma-separated values");
        double d = a[0]*b[0] + a[1]*b[1] + a[2]*b[2], la = std::sqrt(a[0]*a[0] + a[1]*a[1] + a[2]*a[2]), lb = std::sqrt(b[0]*b[0] + b[1]*b[1] + b[2]*b[2]);
        return QString("A · B = %1\nA × B = (%2, %3, %4)\n|A| = %5   |B| = %6\nangle = %7°").arg(d).arg(a[1]*b[2] - a[2]*b[1]).arg(a[2]*b[0] - a[0]*b[2]).arg(a[0]*b[1] - a[1]*b[0]).arg(la, 0, 'g', 8).arg(lb, 0, 'g', 8).arg(std::acos(d / (la * lb)) * 180 / M_PI, 0, 'g', 8); });
    card("Matrix (determinant / inverse)", {"Rows ; cols ,"}, {"2,1,1;1,3,2;1,0,0"}, [](QStringList s) { return matInfo(s[0]); });
    card("Calculus (numerical)", {"f(x)", "x₀", "from", "to"}, {"x^3 - 2x", "1", "0", "2"}, [](QStringList s) {
        cc::Expr e(s[0].toStdString()); if (!e.ok()) return QString::fromStdString(e.error());
        auto f = [&](double x) { cc::Ctx c; c.x = x; return e.eval(c); };
        double x0 = s[1].toDouble(), a = s[2].toDouble(), b = s[3].toDouble(), hh = 1e-4, n = 2000, st = (b - a) / n, I = f(a) + f(b);
        for (int i = 1; i < n; ++i) I += f(a + i * st) * (i % 2 ? 4 : 2);
        return QString("f(x₀) = %1\nf'(x₀) ≈ %2\nf''(x₀) ≈ %3\n∫ f dx from %4 to %5 ≈ %6").arg(f(x0)).arg((f(x0 + hh) - f(x0 - hh)) / (2 * hh), 0, 'g', 8)
            .arg((f(x0 + hh) - 2 * f(x0) + f(x0 - hh)) / (hh * hh), 0, 'g', 6).arg(a).arg(b).arg(I * st / 3, 0, 'g', 10); });
    return w;
}

void ProWindow::saveProject() {
    if (proj_->currentText().isEmpty()) return;
    QJsonObject o{{"notes", notes_->toPlainText()}, {"board", board_->toBase64()}, {"history", QJsonArray::fromStringList([&] { QStringList l; for (int i = 0; i < hist_->count(); ++i) l << hist_->item(i)->text(); return l; }())}};
    QFile f(projectDir() + "/" + proj_->currentText() + ".json"); if (f.open(QIODevice::WriteOnly)) f.write(QJsonDocument(o).toJson(QJsonDocument::Compact));
}
void ProWindow::loadProject(const QString &name) {
    QFile f(projectDir() + "/" + name + ".json"); if (!f.open(QIODevice::ReadOnly)) return;
    QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
    notes_->setPlainText(o["notes"].toString()); board_->fromBase64(o["board"].toString());
    hist_->clear(); for (const auto &v : o["history"].toArray()) hist_->addItem(v.toString());
}
