#include "prowindow.h"
#include "prowidgets.h"
#include "expr.h"
#include "glsurface.h"
#include "catalog.h"
#include "stats.h"
#include "numerics.h"
#include "chem.h"
#include "latex.h"
#include "devtools.h"
#include "sync.h"
#include <QCloseEvent>
#include <QGraphicsOpacityEffect>
#ifndef APP_VERSION
#define APP_VERSION "4.1.2"
#endif
#include <complex>
#include <QShortcut>
#include <QClipboard>
#include <QMouseEvent>
#include <QShowEvent>
#include <QGuiApplication>
#include <QScreen>
#include <QWindow>
#include <QSpinBox>
#include <QCryptographicHash>
#include <QUrl>
#include <QResizeEvent>
#include <cstring>
#include <QKeyEvent>
#include <QLinearGradient>
#include <QHash>
#include <QVariantAnimation>
#include <QPropertyAnimation>
#include <QElapsedTimer>
#include <QDialog>
#include <QDialogButtonBox>
#include <QTimer>
#include <QGraphicsDropShadowEffect>
#include <map>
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
#include <QCheckBox>
#include <QTableWidget>
#include <QHeaderView>
#include <QSplitter>
#include <QStyledItemDelegate>
#include <QTextStream>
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
#include <QSet>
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

static void soft(QWidget *w, int blur = 26, int dy = 6) { auto *e = new QGraphicsDropShadowEffect(w); e->setBlurRadius(blur); e->setOffset(0, dy); e->setColor(QColor(0, 0, 0, 38)); w->setGraphicsEffect(e); }

// iOS / macOS-Settings style icon: white glyph on a coloured rounded square
static QColor iconColor(const QString &n) {
    static const QHash<QString, QString> C = {{"home", "#007aff"}, {"dash", "#5856d6"}, {"calc", "#ff9500"}, {"graph", "#34c759"}, {"stats", "#ff2d55"}, {"lab", "#af52de"}, {"fin", "#30b0c7"},
        {"prog", "#636366"}, {"conv", "#00c7be"}, {"ai", "#bf5af2"}, {"pen", "#ff3b30"}, {"sheet", "#32ade6"}, {"hub", "#ff9f0a"}, {"classic", "#8e8e93"}, {"math", "#ff9500"}, {"geometry", "#5856d6"}, {"health", "#ff2d55"}, {"physics", "#007aff"}, {"electrical", "#ff9f0a"}, {"mechanical", "#8e8e93"}, {"chemistry", "#34c759"}, {"star", "#ff9f0a"},
        {"vector", "#5ac8fa"}, {"matrix", "#af52de"}, {"calculus", "#ff3b30"}, {"timer", "#ff9500"}, {"check", "#34c759"}, {"clock", "#007aff"}, {"steps", "#5856d6"}, {"history", "#8e8e93"}, {"goal", "#34c759"}, {"compare", "#5856d6"}, {"lock", "#636366"}, {"sci", "#5ac8fa"}, {"cloud", "#32ade6"}, {"dev", "#636366"}, {"loan", "#007aff"}, {"growth", "#34c759"}, {"tax", "#ff9500"}, {"schedule", "#5856d6"}, {"npv", "#af52de"}, {"infl", "#ff3b30"}};
    return QColor(C.value(n, "#007aff")); }
static QIcon appIcon(const QString &name, const QColor &c, int px) {
    QFile f(":/resources/pro/" + name + ".svg"); f.open(QIODevice::ReadOnly); QByteArray svg = f.readAll().replace("currentColor", "#ffffff");
    const int S = px * 4; QPixmap pm(S, S); pm.fill(Qt::transparent); QPainter p(&pm); p.setRenderHint(QPainter::Antialiasing);
    QLinearGradient g(0, 0, 0, S); g.setColorAt(0, c.lighter(118)); g.setColorAt(1, c); p.setBrush(g); p.setPen(Qt::NoPen); p.drawRoundedRect(QRectF(0, 0, S, S), S * 0.24, S * 0.24);
    QSvgRenderer r(svg); int m = int(S * 0.2); r.render(&p, QRectF(m, m, S - 2 * m, S - 2 * m)); p.end(); pm.setDevicePixelRatio(4); return QIcon(pm); }

// ---- responsive layout helpers ----
class ResizeWatcher : public QObject {                       // calls fn(width, height) whenever the watched widget is resized
public:
    ResizeWatcher(QWidget *w, std::function<void(int, int)> f) : QObject(w), fn_(std::move(f)) { w->installEventFilter(this); }
    bool eventFilter(QObject *o, QEvent *e) override { if (e->type() == QEvent::Resize) { auto *r = static_cast<QResizeEvent *>(e); fn_(r->size().width(), r->size().height()); } return QObject::eventFilter(o, e); }
private:
    std::function<void(int, int)> fn_;
};
static QHash<QWidget *, QVector<std::function<void(int)>>> g_resp;       // page -> callbacks that receive the available width
static void onWidth(QWidget *page, std::function<void(int)> f) { g_resp[page].append(std::move(f)); }
static QWidget *scrolled(QWidget *w) {                       // every page scrolls when the window is small
    auto *sa = new QScrollArea; sa->setWidgetResizable(true); sa->setFrameShape(QFrame::NoFrame); sa->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff); if (auto *l = w->layout()) l->setContentsMargins(28, 24, 28, 28); sa->setWidget(w);
    auto fs = g_resp.value(w); if (!fs.isEmpty()) new ResizeWatcher(sa, [fs](int sw, int) { for (const auto &f : fs) f(sw); });
    return sa; }
static void responsiveDir(QWidget *page, QBoxLayout *lay, int thr) { onWidth(page, [lay, thr](int w) { lay->setDirection(w < thr ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight); }); }
static void reflow(QGridLayout *g, const QVector<QWidget *> &ws, int cols) {
    quintptr sig = quintptr(cols) * 1000003u + quintptr(ws.size()); for (QWidget *w : ws) sig = sig * 131u + reinterpret_cast<quintptr>(w);
    if (g->count() == ws.size() && g->property("rf_sig").toULongLong() == qulonglong(sig)) return;       // nothing changed: skip the expensive re-layout
    while (g->count()) delete g->takeAt(0);                                                              // removes layout items only; the widgets are kept
    for (int i = 0; i < ws.size(); ++i) g->addWidget(ws[i], i / cols, i % cols);
    for (int c = 0; c < 8; ++c) g->setColumnStretch(c, c < cols ? 1 : 0);
    g->setProperty("rf_sig", qulonglong(sig)); }
struct ToolRow { QVector<QWidget *> btns; void addWidget(QWidget *w) { btns.append(w); } void addStretch() {} };      // lets a row of buttons wrap onto several lines
static QIcon catIcon(const QString &cat) {
    static const QHash<QString, QString> M = {{"Math", "math"}, {"Geometry", "geometry"}, {"Finance", "fin"}, {"Health", "health"}, {"Physics", "physics"}, {"Electrical", "electrical"},
        {"Mechanical", "mechanical"}, {"Chemistry", "chemistry"}, {"Statistics", "stats"}, {"Programmer", "prog"}, {"★ Favourites", "star"}};
    QString n = M.value(cat, "calc"); return appIcon(n, iconColor(n), 22); }
static QWidget *heading(const QString &t, const QString &ic) {
    auto *w = new QWidget; w->setObjectName("bodyw"); auto *h = new QHBoxLayout(w); h->setContentsMargins(0, 0, 0, 0); h->setSpacing(10);
    auto *i = new QLabel; i->setPixmap(appIcon(ic, iconColor(ic), 30).pixmap(30, 30)); auto *l = new QLabel("<b style='font-size:16px'>" + t + "</b>"); h->addWidget(i); h->addWidget(l, 1); return w; }

// ---- smooth show/hide (fade + grow) and reusable "tap a tile, get a card" pages (Finance, Math Lab, Science Lab)
static void fadeGrow(QWidget *w, bool show, std::function<void()> done) {
    auto *ef = new QGraphicsOpacityEffect(w); w->setGraphicsEffect(ef);
    auto *fa = new QPropertyAnimation(ef, "opacity", w); fa->setDuration(show ? 320 : 180); fa->setStartValue(show ? 0.0 : 1.0); fa->setEndValue(show ? 1.0 : 0.0); fa->setEasingCurve(show ? QEasingCurve::OutCubic : QEasingCurve::InCubic);
    if (show) { w->setVisible(true); int h = w->sizeHint().height(); w->setMaximumHeight(0); auto *ga = new QPropertyAnimation(w, "maximumHeight", w); ga->setDuration(380); ga->setStartValue(0); ga->setEndValue(qMax(h, 120)); ga->setEasingCurve(QEasingCurve::OutCubic);
        QObject::connect(ga, &QPropertyAnimation::finished, w, [w] { w->setMaximumHeight(QWIDGETSIZE_MAX); }); ga->start(QAbstractAnimation::DeleteWhenStopped); }
    QObject::connect(fa, &QPropertyAnimation::finished, w, [w, show, done] { w->setGraphicsEffect(nullptr); if (!show) w->setVisible(false); if (done) done(); });
    fa->start(QAbstractAnimation::DeleteWhenStopped); }
static void setCardOn(QWidget *c, bool on, std::function<void()> relayout) {
    QVariant cur = c->property("on"); if (!cur.isValid()) { c->setProperty("on", on); c->setVisible(on); return; }      // first pass: no animation
    if (cur.toBool() == on) return; c->setProperty("on", on); fadeGrow(c, on, relayout); }
struct CardPage { QWidget *page = nullptr; QGridLayout *grid = nullptr, *chipGrid = nullptr; std::shared_ptr<QVector<QWidget *>> cards, chips; std::shared_ptr<int> cw; std::shared_ptr<std::function<void(int)>> relay; };
static CardPage newCardPage(const QString &hint) {
    CardPage cp; cp.page = new QWidget; auto *v = new QVBoxLayout(cp.page); v->setContentsMargins(16, 16, 16, 16); v->setSpacing(12);
    auto *h = new QLabel(hint); h->setObjectName("sub"); h->setWordWrap(true); cp.chipGrid = new QGridLayout; cp.chipGrid->setSpacing(8); cp.grid = new QGridLayout; cp.grid->setSpacing(14); cp.grid->setAlignment(Qt::AlignTop);
    v->addWidget(h); v->addLayout(cp.chipGrid); v->addLayout(cp.grid); v->addStretch();
    cp.cards = std::make_shared<QVector<QWidget *>>(); cp.chips = std::make_shared<QVector<QWidget *>>(); cp.cw = std::make_shared<int>(1000); cp.relay = std::make_shared<std::function<void(int)>>(); return cp; }
static void addTextCard(CardPage &cp, const QString &title, const QString &ic, QStringList lab, QStringList def, std::function<QString(QStringList)> fn) {
    auto *card = new QFrame; card->setObjectName("card"); auto *col = new QVBoxLayout(card); col->setContentsMargins(16, 14, 16, 16); col->addWidget(heading(title, ic));
    auto *form = new QFormLayout; col->addLayout(form); auto *out = new QLabel; out->setObjectName("out"); out->setTextFormat(Qt::RichText); out->setWordWrap(true); col->addWidget(out); col->addStretch();
    auto *es = new QVector<QLineEdit *>; for (int i = 0; i < lab.size(); ++i) { auto *e = new QLineEdit(def[i]); form->addRow(lab[i], e); es->append(e); }
    auto upd = [=] { QStringList l; for (auto *e : *es) l << e->text(); out->setText(fn(l)); }; for (auto *e : *es) QObject::connect(e, &QLineEdit::textChanged, card, upd); upd();
    auto *chip = btn(title, "alt"); chip->setCheckable(true); chip->setIcon(appIcon(ic, iconColor(ic), 22)); chip->setIconSize(QSize(22, 22)); cp.chips->append(chip); cp.cards->append(card); }
static void finishCardPage(CardPage &cp, int defaultOn) {
    auto cards = cp.cards, chips = cp.chips; auto grid = cp.grid; auto chipGrid = cp.chipGrid; auto relay = cp.relay; auto cw = cp.cw;
    *relay = [=](int ww) { QVector<QWidget *> vis;
        for (int i = 0; i < cards->size(); ++i) { bool on = static_cast<QPushButton *>((*chips)[i])->isChecked(); setCardOn((*cards)[i], on, [relay, ww] { (*relay)(ww); }); if (on || (*cards)[i]->isVisible()) vis << (*cards)[i]; }
        reflow(grid, vis, qBound(1, ww / 400, 3)); reflow(chipGrid, *chips, qBound(1, ww / 215, 6)); };
    for (int i = 0; i < chips->size(); ++i) { auto *chip = static_cast<QPushButton *>((*chips)[i]); chip->setChecked(i < defaultOn); QObject::connect(chip, &QPushButton::toggled, cp.page, [=] { (*relay)(*cw); }); }
    onWidth(cp.page, [=](int ww) { *cw = ww; (*relay)(ww); }); (*relay)(*cw); }

QIcon ProWindow::icon(const QString &name) const {
    QFile f(":/resources/pro/" + name + ".svg"); f.open(QIODevice::ReadOnly);
    QByteArray s = f.readAll().replace("currentColor", iconCol_.toUtf8());
    QSvgRenderer r(s); QPixmap pm(40, 40); pm.fill(Qt::transparent); QPainter p(&pm); r.render(&p); return QIcon(pm);
}

ProWindow::ProWindow() {
    setWindowTitle("CustCalc");
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowMinMaxButtonsHint | Qt::WindowSystemMenuHint);       // our own title bar
    setWindowOpacity(0);                                                                                                // faded in by showEvent
    setWindowIcon(QIcon(":/resources/brand/app-tile-300.png"));
    resize(1280, 820); setMinimumSize(900, 600);               // fully resizable
    auto *root = new QWidget; auto *col = new QVBoxLayout(root); col->setContentsMargins(0, 0, 0, 0); col->setSpacing(0);
    auto *hdr = new QWidget; hdr->setObjectName("header"); titleBar_ = hdr; hdr->setFixedHeight(48);
    auto *hl = new QHBoxLayout(hdr); hl->setContentsMargins(16, 0, 0, 0);
    auto *logo = new QLabel; { QPixmap lp = QPixmap(":/resources/brand/app-tile-300.png").scaled(60, 60, Qt::KeepAspectRatio, Qt::SmoothTransformation); lp.setDevicePixelRatio(2); logo->setPixmap(lp); } logo->setStyleSheet("background:transparent");
    auto *title = new QLabel("<b>CustCalc</b>"); title->setObjectName("title");
    themeBtn_ = btn("Light / Dark", "ghost"); auto *pdfBtn = btn("Export PDF", "ghost"); auto *searchBtn = btn("Search tools and calculators          Ctrl+K", "ghost"); searchBtn->setMinimumWidth(340); searchBtn->setStyleSheet("text-align:left;border-radius:14px;"); connect(searchBtn, &QPushButton::clicked, this, [this] { spotlight(); }); auto *menuBtn = btn("☰", "ghost"); hl->addWidget(menuBtn); hl->addWidget(logo); hl->addWidget(title);
    connect(menuBtn, &QPushButton::clicked, this, [this] { setNav(!navCollapsed_); }); hl->addStretch(); hl->addWidget(searchBtn); hl->addStretch(); hl->addWidget(pdfBtn); hl->addWidget(themeBtn_);
    connect(pdfBtn, &QPushButton::clicked, this, &ProWindow::exportPdf);
    new ResizeWatcher(hdr, [=](int ww, int) { bool small = ww < 900; searchBtn->setText(small ? "Search" : "Search tools and calculators          Ctrl+K"); searchBtn->setMinimumWidth(small ? 90 : 340); pdfBtn->setVisible(ww >= 720); });
    auto *acc = new QComboBox; acc->addItems({"Blue", "Purple", "Green", "Pink", "Orange"}); acc->setToolTip("Accent colour"); hl->insertWidget(hl->count() - 2, acc);
    accentIdx_ = QSettings("CustCalc", "Pro").value("accent", 0).toInt(); acc->setCurrentIndex(accentIdx_);
    connect(acc, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int i) { accentIdx_ = i; QSettings("CustCalc", "Pro").setValue("accent", i); applyTheme(dark_); });
    auto mkWin = [&](const QString &ic, const QString &tip, const char *obj) { auto *b = new QToolButton; b->setObjectName(obj); b->setToolTip(tip); b->setIcon(icon(ic)); b->setIconSize(QSize(14, 14)); b->setFixedSize(46, 48); b->setAutoRaise(true); iconBtns_.append({b, ic}); return b; };
    auto *wMin = mkWin("win-min", "Minimise", "winMin"), *wMax = mkWin("win-max", "Maximise", "winMax"), *wClose = mkWin("win-close", "Close", "winClose"); winMax_ = wMax;
    hl->addSpacing(8); hl->addWidget(wMin); hl->addWidget(wMax); hl->addWidget(wClose);
    connect(wMin, &QToolButton::clicked, this, [this] { fadeTo(0, 140, [this] { wasMin_ = true; showMinimized(); }); });
    connect(wMax, &QToolButton::clicked, this, [this] { toggleMax(); });
    connect(wClose, &QToolButton::clicked, this, [this] { close(); });
    col->addWidget(hdr);
    auto *body = new QHBoxLayout; body->setSpacing(0); col->addLayout(body, 1);
    nav_ = new QListWidget; nav_->setObjectName("nav"); nav_->setFixedWidth(210); nav_->setIconSize(QSize(24, 24));
    pages_ = new QStackedWidget; body->addWidget(nav_); body->addWidget(pages_, 1);
    for (QWidget *pg : {buildHome(), buildDashboard(), buildCalculator(), buildGraph(), buildStats(), buildLab(), buildFinance(), buildProgrammer(), buildConverter(), buildAI(), buildWorkspace(), buildSheet(), buildHub(), buildSciLab(), buildDevTools(), buildCloud()}) pages_->addWidget(scrolled(pg));
    fade_ = new FadeOverlay(pages_);
    statusBar()->showMessage("CustCalc 2.0  ·  Open source (MIT)  ·  Works offline  ·  Your data stays on this device");
    setCentralWidget(root);
    connect(themeBtn_, &QPushButton::clicked, this, [this] {
        appearance_ = (appearance_ + 1) % 3; QSettings("CustCalc", "Pro").setValue("appearance", appearance_);
        themeBtn_->setText(QStringList{"Appearance: System", "Appearance: Light", "Appearance: Dark"}[appearance_]);
        bool d = appearance_ == 2 || (appearance_ == 0 && qApp->palette().window().color().lightness() < 128);
        if (fade_) { fade_->setColor(bgCol_); fade_->play(); } applyTheme(d); });
    connect(nav_, &QListWidget::currentRowChanged, this, [this](int r) {
        if (r == 16) {                                           // original CustCalc window (history + unit converter)
            if (!classic_) classic_ = new CustCalc; classic_->move(x() + 70, y() + 70); classic_->show(); classic_->raise(); nav_->setCurrentRow(lastRow_); return;
        }
        lastRow_ = r; pages_->setCurrentIndex(r); if (fade_) { fade_->setColor(bgCol_); fade_->play(); }
        if (r == 0 && homeHist_ && hist_) { homeHist_->clear(); for (int i = 0; i < qMin(5, hist_->count()); ++i) homeHist_->addItem(hist_->item(i)->text()); }
    });
    QSettings s("CustCalc", "Pro"); appearance_ = s.value("appearance", 0).toInt();
    themeBtn_->setText(QStringList{"Appearance: System", "Appearance: Light", "Appearance: Dark"}[appearance_]);
    applyTheme(appearance_ == 2 || (appearance_ == 0 && qApp->palette().window().color().lightness() < 128));
    { QRect g = QSettings("CustCalc", "Pro").value("geo").toRect(); if (g.isValid() && g.width() >= 900 && g.height() >= 600 && QGuiApplication::primaryScreen()->availableGeometry().intersects(g)) setGeometry(g); }
    qApp->installEventFilter(this);
    { int lt = QSettings("CustCalc", "Pro").value("lastTab", 0).toInt(); nav_->setCurrentRow(lt >= 0 && lt < nav_->count() - 1 ? lt : 0); } updateStatus();
    for (int i = 0; i < 9; ++i) { auto *sc = new QShortcut(QKeySequence(QString("Ctrl+%1").arg(i + 1)), this); connect(sc, &QShortcut::activated, this, [this, i] { nav_->setCurrentRow(i); }); }
    auto *ks = new QShortcut(QKeySequence("Ctrl+K"), this); connect(ks, &QShortcut::activated, this, [this] { spotlight(); });
    auto *f1 = new QShortcut(QKeySequence(Qt::Key_F1), this); connect(f1, &QShortcut::activated, this, [this] { showTour(3); });
    if (!QSettings("CustCalc", "Pro").value("tourDone", false).toBool()) QTimer::singleShot(700, this, [this] { showTour(0); });
}

void ProWindow::setNav(bool c) {
    navCollapsed_ = c; nav_->setFixedWidth(c ? 58 : 210);
    for (int i = 0; i < nav_->count(); ++i) nav_->item(i)->setText(c ? QString() : nav_->item(i)->data(Qt::UserRole).toString());
}
void ProWindow::resizeEvent(QResizeEvent *e) {
    QMainWindow::resizeEvent(e); if (!nav_) return;
    bool narrow = width() < 1050; if (narrow != lastNarrow_) { lastNarrow_ = narrow; setNav(narrow); }       // sidebar collapses to icons on small windows
}
void ProWindow::applyTheme(bool dark) {
    dark_ = dark; QSettings("CustCalc", "Pro").setValue("dark", dark);
    // Apple-inspired: neutral grays, hairline separators, system accent colours, generous radii, SF-style type
    struct Pal { const char *ac, *hv, *pr; };
    static const Pal PAL[] = {{"#2478f0", "#1b63f2", "#0b4fe2"}, {"#af52de", "#9a3fcb", "#8133b0"}, {"#34c759", "#2ab04e", "#209a40"}, {"#ff2d55", "#e6204a", "#c8173c"}, {"#ff9500", "#e68600", "#c97400"}};
    const Pal &pl = PAL[qBound(0, accentIdx_, 4)]; QColor acc(pl.ac);
    const QString bg = dark ? "#1c1c1e" : "#f5f5f7", side = dark ? "#242426" : "#ebebf0", card = dark ? "#2c2c2e" : "#ffffff", inp = dark ? "#3a3a3c" : "#efeff4",
                  bd = dark ? "#3d3d40" : "#d9d9de", tx = dark ? "#f5f5f7" : "#1d1d1f", t2 = dark ? "#98989f" : "#6e6e73", sel = dark ? "rgba(255,255,255,13%)" : "rgba(0,0,0,7%)";
    bgCol_ = QColor(bg); iconCol_ = tx; if (sweep_) sweep_->setDark(dark);
    QString acs = QString("rgba(%1,%2,%3,%4%)").arg(acc.red()).arg(acc.green()).arg(acc.blue()).arg(dark ? 24 : 13);
    QString qss = R"(
QMainWindow,QWidget{background:@bg;color:@tx;font-family:"SF Pro Text","-apple-system","Helvetica Neue","Segoe UI",sans-serif;font-size:14px}
QLabel{background:transparent}
#header{background:@side;border-bottom:1px solid @bd} #header QLabel{font-size:15px;font-weight:600}
#header QComboBox{background:transparent;border:1px solid @bd;border-radius:8px;padding:4px 10px;min-width:64px}
QPushButton{background:@ac;color:#fff;border:none;border-radius:9px;padding:8px 16px;min-height:20px;font-weight:500}
QPushButton:hover{background:@ach} QPushButton:pressed,QPushButton:checked{background:@acp} QPushButton:disabled{background:@inp;color:@t2}
QPushButton[kind="key"]{background:@card;color:@tx;border:1px solid @bd;border-radius:14px;font-size:20px;font-weight:400;min-height:50px}
QPushButton[kind="key"]:hover{background:@inp} QPushButton[kind="key"]:pressed{background:@bd}
QPushButton[kind="op"],QPushButton[kind="eq"]{background:@ac;color:#fff;border-radius:14px;font-size:22px;font-weight:500;min-height:50px}
QPushButton[kind="op"]:hover,QPushButton[kind="eq"]:hover{background:@ach}
QPushButton[kind="ghost"]{background:transparent;border:1px solid @bd;color:@tx;padding:5px 12px;font-weight:400;border-radius:8px} QPushButton[kind="ghost"]:hover{background:@sel}
QPushButton[kind="alt"]{background:@acs;color:@ac;border:none;font-weight:500} QPushButton[kind="alt"]:hover,QPushButton[kind="alt"]:checked{background:@ac;color:#fff}
QPushButton[kind="tile"]{background:@card;color:@tx;border:1px solid @bd;border-radius:18px;padding:16px;min-height:96px;text-align:left;font-weight:400}
QPushButton[kind="tile"]:hover{border:1px solid @ac}
QLineEdit,QTextEdit,QPlainTextEdit,QComboBox,QListWidget#hist{background:@inp;color:@tx;border:1px solid transparent;border-radius:9px;padding:7px 11px}
QLineEdit:focus,QTextEdit:focus,QPlainTextEdit:focus,QComboBox:focus{border:1px solid @ac;background:@card}
QComboBox::drop-down{border:none;width:22px}
QComboBox QAbstractItemView{background:@card;color:@tx;border:1px solid @bd;selection-background-color:@ac;selection-color:#fff;padding:4px}
QListWidget#nav{background:@side;border:none;border-right:1px solid @bd;padding:8px;outline:0}
QListWidget#nav::item{height:38px;padding-left:6px;margin:1px 2px;border-radius:8px;color:@tx} QListWidget#nav::item:hover{background:@sel}
QListWidget#nav::item:selected{background:@acs;color:@ac;font-weight:600}
QListWidget#hist::item{padding:8px;border-radius:8px} QListWidget#hist::item:selected{background:@ac;color:#fff}
QTabWidget::pane{border:none;background:transparent} QTabWidget#insp::pane{background:@card;border-radius:14px;border:1px solid @bd}
QTabBar::tab{background:@inp;color:@t2;padding:6px 16px;border-radius:8px;margin:2px 3px 8px 0} QTabBar::tab:hover{color:@tx} QTabBar::tab:selected{background:@card;color:@tx;border:1px solid @bd;font-weight:600}
#res{font-family:"SF Mono","Menlo","Cascadia Mono","Consolas",monospace;font-size:46px;font-weight:200;color:@tx}
#disp{font-family:"SF Mono","Menlo","Cascadia Mono","Consolas",monospace;font-size:22px}
QLabel#out{background:@inp;border-radius:12px;padding:14px;font-family:"SF Mono","Menlo","Cascadia Mono","Consolas",monospace;font-size:13px}
QFrame#card{background:@card;border:1px solid @bd;border-radius:16px} #bodyw{background:transparent} QScrollArea{border:none;background:transparent}
#h1{font-size:34px;font-weight:700} #sub{color:@t2;font-size:16px} QLabel[kind="h2"]{font-size:17px;font-weight:600}
QToolButton{background:@card;border:1px solid @bd;border-radius:8px;color:@tx} QToolButton:hover{background:@inp} QToolButton:checked{background:@ac;border-color:@ac}
QToolTip{background:@card;color:@tx;border:1px solid @bd;padding:5px}
QSlider::groove:horizontal{height:4px;background:@bd;border-radius:2px} QSlider::handle:horizontal{background:#fff;border:1px solid @bd;width:18px;height:18px;margin:-8px 0;border-radius:9px}
QCheckBox{spacing:8px} QCheckBox::indicator{width:18px;height:18px;border:1px solid @bd;border-radius:5px;background:@card} QCheckBox::indicator:checked{background:@ac;border-color:@ac}
QTableWidget{background:@card;color:@tx;gridline-color:@bd;border:1px solid @bd;border-radius:10px;selection-background-color:@acs;selection-color:@tx}
QHeaderView::section{background:@inp;color:@t2;border:none;border-right:1px solid @bd;border-bottom:1px solid @bd;padding:5px;font-weight:500} QTableCornerButton::section{background:@inp;border:none}
QMainWindow{border:1px solid @bd}
QToolButton#winMin,QToolButton#winMax,QToolButton#winClose{background:transparent;border:none;border-radius:0}
QToolButton#winMin:hover,QToolButton#winMax:hover{background:@sel} QToolButton#winClose:hover{background:#e81123}
QSplitter::handle{background:transparent} QStatusBar{background:@side;color:@t2;border-top:1px solid @bd;font-size:12px}
QScrollBar:vertical{background:transparent;width:10px;margin:2px} QScrollBar::handle:vertical{background:rgba(128,128,134,55%);border-radius:4px;min-height:32px} QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0}
QScrollBar:horizontal{background:transparent;height:10px;margin:2px} QScrollBar::handle:horizontal{background:rgba(128,128,134,55%);border-radius:4px;min-width:32px} QScrollBar::add-line:horizontal,QScrollBar::sub-line:horizontal{width:0}
#spot{background:@card;border:1px solid @bd;border-radius:18px} QLineEdit#spotIn{background:transparent;border:none;border-bottom:1px solid @bd;border-radius:0;font-size:22px;padding:14px 16px}
QListWidget#spotList{background:transparent;border:none;font-size:15px;outline:0} QListWidget#spotList::item{padding:10px 14px;margin:2px 8px;border-radius:10px} QListWidget#spotList::item:selected{background:@ac;color:#fff}
)";
    qss.replace("@acs", acs).replace("@ach", pl.hv).replace("@acp", pl.pr).replace("@ac", pl.ac).replace("@bg", bg).replace("@side", side).replace("@sel", sel).replace("@card", card)
       .replace("@inp", inp).replace("@bd", bd).replace("@tx", tx).replace("@t2", t2);
    setStyleSheet(qss);
    const char *names[] = {"home", "dash", "calc", "graph", "stats", "lab", "fin", "prog", "conv", "ai", "pen", "sheet", "hub", "sci", "dev", "cloud", "classic"};
    const char *labels[] = {"Home", "My Dashboard", "Calculator", "Graph 2D / 3D", "Statistics", "Math Lab", "Finance", "Programmer", "Unit Converter", "AI Assistant", "Whiteboard", "Data Sheet", "Calculator Hub", "Science Lab", "Developer Tools", "Cloud & Backup", "Classic App"};
    int keep = nav_->currentRow(); QSignalBlocker blk(nav_); nav_->clear();
    for (int i = 0; i < 17; ++i) { auto *it = new QListWidgetItem(appIcon(names[i], iconColor(names[i]), 24), navCollapsed_ ? QString() : QString(labels[i])); it->setData(Qt::UserRole, QString(labels[i])); it->setToolTip(labels[i]); nav_->addItem(it); }
    nav_->setCurrentRow(keep < 0 ? 0 : keep);
    for (auto &pr : iconBtns_) pr.first->setIcon(icon(pr.second));
    if (chart_) chart_->setDark(dark);
    if (dchart_) dchart_->setDark(dark);
    if (amortPie_) amortPie_->setDark(dark);
    if (visual_) visual_->setDark(dark);
    if (hero_) hero_->setAccent(acc);
    if (gl_) gl_->setDark(dark);
    for (auto *c : dashCards_) for (auto *g : c->findChildren<GraphView *>()) g->setDark(dark);
    if (g2_) { g2_->setDark(dark); g3_->setDark(dark); }
}

/* ---------------- Calculator ---------------- */
/* ---------------- Home dashboard ---------------- */
QWidget *ProWindow::buildHome() {
    auto *w = new QWidget; auto *v = new QVBoxLayout(w); v->setContentsMargins(32, 28, 32, 20); v->setSpacing(6);
    auto *t = new QLabel(QTime::currentTime().hour() < 12 ? "Good morning" : QTime::currentTime().hour() < 18 ? "Good afternoon" : "Good evening"); t->setObjectName("h1");
    auto *s = new QLabel("Calculate, graph, analyse data and teach — one fast, offline, open-source workspace."); s->setObjectName("sub");
    v->addWidget(t); v->addWidget(s); hero_ = new HeroBanner; hero_->setAccent(QColor("#2478f0")); v->addWidget(hero_); v->addSpacing(14);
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
        {"pen", "Whiteboard", "Teach and create with pens, shapes, text and colors", 10},
        {"sheet", "Data Sheet", "Excel-like grid: import CSV, formulas, clean data, 7 chart types", 11},
        {"hub", "Calculator Hub", "60+ calculators: finance, health, physics, electrical, chemistry, statistics", 12},
        {"sci", "Science Lab", "Root finder, ODE solver, limits, ANOVA, chemistry and more", 13},
        {"dev", "Developer Tools", "Regex, checksums, encoding, timestamps, colours, chmod", 14},
        {"cloud", "Cloud & Backup", "Back up, restore and sync devices with a folder or WebDAV", 15}};
    auto *g = new QGridLayout; g->setSpacing(10); QVector<QWidget *> tilesV;
    for (int i = 0; i < 15; ++i) {
        auto *b = new QPushButton; b->setProperty("kind", "tile"); b->setCursor(Qt::PointingHandCursor); b->setMinimumHeight(108);
        auto *hl2 = new QHBoxLayout(b); hl2->setContentsMargins(20, 18, 20, 18); hl2->setSpacing(16);
        auto *ic = new QLabel; ic->setPixmap(appIcon(tiles[i].ic, iconColor(tiles[i].ic), 44).pixmap(44, 44)); ic->setFixedSize(44, 44);
        auto *tv2 = new QVBoxLayout; tv2->setSpacing(5); auto *tl = new QLabel(tiles[i].title); tl->setStyleSheet("font-weight:600;font-size:15px"); auto *dl = new QLabel(tiles[i].desc); dl->setWordWrap(true); dl->setStyleSheet("color:#8e8e93;font-size:12px");
        for (QWidget *l : {static_cast<QWidget *>(ic), static_cast<QWidget *>(tl), static_cast<QWidget *>(dl)}) l->setAttribute(Qt::WA_TransparentForMouseEvents);
        tv2->addWidget(tl); tv2->addWidget(dl); tv2->addStretch(); hl2->addWidget(ic, 0, Qt::AlignTop); hl2->addLayout(tv2, 1);
        tilesV.append(b); int row = tiles[i].row; g->addWidget(b, i / 3, i % 3); connect(b, &QPushButton::clicked, this, [this, row] { nav_->setCurrentRow(row); });
    }
    onWidth(w, [g, tilesV](int ww) { reflow(g, tilesV, qBound(1, ww / 330, 4)); });
    v->addLayout(g); v->addSpacing(14);
    auto *h2 = new QLabel("Recent calculations"); h2->setProperty("kind", "h2"); v->addWidget(h2);
    homeHist_ = new QListWidget; homeHist_->setObjectName("hist"); homeHist_->setMaximumHeight(150);
    homeHist_->addItems(QSettings("CustCalc", "Pro").value("history").toStringList().mid(0, 5)); v->addWidget(homeHist_); v->addStretch();
    return w;
}

QWidget *ProWindow::buildCalculator() {
    auto *w = new QWidget; auto *h = new QHBoxLayout(w); h->setContentsMargins(16, 16, 16, 16); h->setSpacing(16); responsiveDir(w, h, 1250);
    auto *left = new QVBoxLayout; h->addLayout(left, 2);
    auto *modes = new QComboBox; modes->addItems({"Basic", "Scientific", "Engineering", "Statistical"});
    disp_ = new QLineEdit; disp_->setObjectName("disp"); disp_->setPlaceholderText("Type an expression, e.g. 2x^2 + sin(pi/2)"); disp_->setToolTip("Constants: pi e g c h kB q NA   ·   variables: ans (last result), mem (memory)");
    res_ = new QLabel("0"); res_->setObjectName("res"); res_->setAlignment(Qt::AlignRight | Qt::AlignVCenter); res_->setMinimumHeight(60);
    ToolRow toolRow; auto *tools = &toolRow; auto *tg = new QGridLayout; tg->setSpacing(6); degBtn_ = btn("DEG", "alt"); degBtn_->setCheckable(true);
    auto *ocr = btn("Solve from image (OCR)", "alt"); tools->addWidget(degBtn_); tools->addWidget(ocr);
    for (const char *m : {"MC", "MR", "M+", "M−", "Ans"}) { auto *mb = btn(m, "ghost"); tools->addWidget(mb); QString k = m;
        connect(mb, &QPushButton::clicked, this, [this, k] { bool ok = false; double r = res_->text().toDouble(&ok);
            if (k == "MC") mem_ = 0; else if (k == "MR") disp_->insert("mem"); else if (k == "Ans") disp_->insert("ans"); else if (ok) mem_ += (k == "M+" ? r : -r);
            updateStatus(); disp_->setFocus(); }); }
    auto *cp = btn("Copy result", "ghost"); tools->addWidget(cp); connect(cp, &QPushButton::clicked, this, [this] { QApplication::clipboard()->setText(res_->text()); statusBar()->showMessage("Result copied to the clipboard", 2500); });
    auto *tx = btn("Copy LaTeX", "ghost"); tools->addWidget(tx); connect(tx, &QPushButton::clicked, this, [this] { QApplication::clipboard()->setText(QString::fromStdString(cc::to_latex(disp_->text().toStdString()))); statusBar()->showMessage("LaTeX copied to the clipboard", 2500); });
    auto *mdb = btn("Export .md", "ghost"); tools->addWidget(mdb); connect(mdb, &QPushButton::clicked, this, [this] { QString f = QFileDialog::getSaveFileName(this, "Export history", "history.md", "Markdown (*.md)"); if (f.isEmpty()) return;
        QFile file(f); if (!file.open(QIODevice::WriteOnly)) return; QTextStream o(&file); o << "# CustCalc history\n\n"; for (int i = 0; i < hist_->count(); ++i) o << "- `" << hist_->item(i)->text() << "`\n"; });
    tools->addStretch(); { auto tb = toolRow.btns; reflow(tg, tb, 4); onWidth(w, [tg, tb](int ww) { reflow(tg, tb, qBound(2, ((ww >= 1250 ? ww - 440 : ww) - 70) / 118, 9)); }); }
    left->addWidget(modes); left->addWidget(disp_); left->addWidget(res_); left->addLayout(tg);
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
    right->addWidget(heading("Step by step", "steps")); steps_ = new QTextEdit; steps_->setReadOnly(true); steps_->setPlaceholderText("Press = to see every step."); right->addWidget(steps_, 2);
    right->addWidget(heading("History", "history")); auto *hs = new QLineEdit; hs->setPlaceholderText("Search history…"); right->addWidget(hs);
    hist_ = new QListWidget; hist_->setObjectName("hist"); right->addWidget(hist_, 2);
    connect(hs, &QLineEdit::textChanged, this, [this](const QString &q) { for (int i = 0; i < hist_->count(); ++i) hist_->item(i)->setHidden(!q.isEmpty() && !hist_->item(i)->text().contains(q, Qt::CaseInsensitive)); });
    auto *clr = btn("Clear history", "alt"); right->addWidget(clr);
    QSettings s("CustCalc", "Pro"); hist_->addItems(s.value("history").toStringList());
    connect(modes, &QComboBox::currentTextChanged, this, &ProWindow::setMode); setMode("Scientific"); modes->setCurrentText("Scientific");
    connect(disp_, &QLineEdit::textChanged, this, [this] { evalNow(false); });
    connect(disp_, &QLineEdit::returnPressed, this, [this] { evalNow(true); });
    connect(degBtn_, &QPushButton::toggled, this, [this](bool on) { deg_ = on; degBtn_->setText(on ? "DEG ✓" : "DEG"); evalNow(false); updateStatus(); });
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
void ProWindow::updateStatus() {
    statusBar()->showMessage(QString("Angle: %1   ·   Ans: %2   ·   Memory: %3   ·   Offline ready   ·   Ctrl+K to search   ·   v" APP_VERSION).arg(deg_ ? "DEG" : "RAD", QString::fromStdString(cc::fmt(lastRes_)), QString::fromStdString(cc::fmt(mem_))));
}
void ProWindow::evalNow(bool commit) {
    QString s = disp_->text().trimmed();
    if (s.isEmpty()) { res_->setText("0"); res_->setStyleSheet(""); return; }
    std::map<std::string, double> vars{{"ans", lastRes_}, {"mem", mem_}};                 // reusable variables: ans (last result), mem (memory)
    cc::Expr e(s.toStdString()); std::vector<std::string> st; std::string err; double v = NAN;
    cc::Ctx c; c.deg = deg_; c.x = 0; c.y = 0; c.a = 1; c.vars = &vars; if (commit) c.steps = &st;
    if (e.ok()) v = e.eval(c, &err); else err = e.error();
    if (err.empty() && !e.ok()) err = "Invalid expression";
    if (err.empty() && std::isnan(v)) err = "Undefined result (check the domain, e.g. sqrt of a negative number)";
    else if (err.empty() && std::isinf(v)) err = "Result is infinite (division by zero or overflow)";
    if (err == "Unexpected end") err = "Incomplete expression";
    if (!err.empty()) { res_->setStyleSheet("color:#ff3b30;font-size:16px;font-weight:400"); res_->setText(commit ? QString::fromStdString(err) : "…"); return; }
    res_->setStyleSheet(""); const QString fin = QString::fromStdString(cc::fmt(v));
    if (commit && std::fabs(v) < 1e15) {
        if (!resAnim_) { resAnim_ = new QVariantAnimation(this); resAnim_->setDuration(380); resAnim_->setEasingCurve(QEasingCurve::OutCubic); }
        resAnim_->stop(); resAnim_->disconnect(this); const double from = lastRes_;
        connect(resAnim_, &QVariantAnimation::valueChanged, this, [this, from, v](const QVariant &t) { res_->setText(QString::number(from + (v - from) * t.toDouble(), 'g', 10)); });
        connect(resAnim_, &QVariantAnimation::finished, this, [this, fin] { res_->setText(fin); });
        resAnim_->setStartValue(0.0); resAnim_->setEndValue(1.0); resAnim_->start();
    } else res_->setText(fin);
    if (!commit) return;
    lastRes_ = v; updateStatus();
    QString out; int n = 1; for (auto &x : st) out += QString::number(n++) + ". " + QString::fromStdString(x) + "\n";
    steps_->setPlainText(out.isEmpty() ? "Nothing to reduce." : out + "\nResult: " + fin);
    hist_->insertItem(0, s + " = " + fin); while (hist_->count() > 50) delete hist_->takeItem(50);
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
    auto *w = new QWidget; auto *v = new QVBoxLayout(w); v->setContentsMargins(24, 20, 24, 20); v->setSpacing(10);
    auto *eqGrid = new QGridLayout; eqGrid->setHorizontalSpacing(10); eqGrid->setVerticalSpacing(6); QVector<QLineEdit *> f2; QVector<QWidget *> eqCells; const char *def[] = {"sin(a*x)/x", "x^2/10", "", ""};
    for (int i = 0; i < 4; ++i) { auto *cell = new QWidget; cell->setObjectName("bodyw"); auto *ch = new QHBoxLayout(cell); ch->setContentsMargins(0, 0, 0, 0); auto *dot = new QLabel("■"); dot->setStyleSheet(QString("color:%1").arg(PAL[i]));
        auto *e = new QLineEdit(def[i]); e->setPlaceholderText(QString("y%1 = f(x)   (press Enter)").arg(i + 1)); ch->addWidget(dot); ch->addWidget(e, 1); f2 << e; eqCells << cell; }
    reflow(eqGrid, eqCells, 2); f2first_ = f2[0];
    auto *f3 = new QLineEdit("sin(sqrt(x^2+y^2))*2"); f3->setPlaceholderText("z = f(x, y)   (press Enter)"); auto *r3 = new QHBoxLayout; r3->addWidget(new QLabel("3D  z =")); r3->addWidget(f3, 1);
    auto *plot = btn("Plot  (Enter)"); auto *gm = new QComboBox; gm->addItems({"y = f(x)", "Polar  r = f(x)", "Parametric  x(t), y(t)"});
    auto *asl = new QSlider(Qt::Horizontal); asl->setRange(-50, 50); asl->setValue(10); asl->setToolTip("Parameter a (drag to explore)");
    auto *aBox = new QWidget; aBox->setObjectName("bodyw"); auto *ah = new QHBoxLayout(aBox); ah->setContentsMargins(0, 0, 0, 0); ah->addWidget(new QLabel("a")); ah->addWidget(asl, 1);
    auto *an = btn("Animate a", "alt"), *ro = btn("Auto-rotate 3D", "alt"), *rs = btn("Reset view"), *exg = btn("Export PNG", "alt"); an->setCheckable(true); ro->setCheckable(true);
    QVector<QWidget *> ctrls{plot, gm, aBox, an, ro, rs, exg}; auto *cg = new QGridLayout; cg->setSpacing(8); reflow(cg, ctrls, 4);
    auto *tabs = new QTabWidget; tabs->setMinimumHeight(420); g2_ = new GraphView(false); g3_ = new GraphView(true); gl_ = new GLSurface;
    tabs->addTab(g2_, "2D plot"); tabs->addTab(gl_, "3D surface (OpenGL)"); tabs->addTab(g3_, "3D wireframe");
    auto *tip = new QLabel("2D: drag to pan, scroll to zoom   ·   3D: drag to rotate, scroll to zoom   ·   press Enter in any box to plot"); tip->setObjectName("sub"); tip->setWordWrap(true);
    v->addLayout(eqGrid); v->addLayout(r3); v->addLayout(cg); v->addWidget(tabs, 1); v->addWidget(tip);
    auto go = [=] { QStringList l; for (auto *e : f2) l << e->text(); g2_->setFormulas(l); g3_->setFormulas({f3->text()}); gl_->setFormulas({f3->text()}); };
    go();
    for (auto *e : f2) connect(e, &QLineEdit::returnPressed, this, [=] { go(); tabs->setCurrentIndex(0); });
    connect(f3, &QLineEdit::returnPressed, this, [=] { go(); tabs->setCurrentIndex(1); }); connect(plot, &QPushButton::clicked, this, go);
    connect(an, &QPushButton::toggled, this, [this](bool on) { g2_->setAnimate(on); g3_->setAnimate(on); gl_->setAnimate(on); });
    connect(ro, &QPushButton::toggled, this, [this](bool on) { g3_->setRotate(on); gl_->setRotate(on); });
    connect(rs, &QPushButton::clicked, this, [this] { g2_->resetView(); g3_->resetView(); gl_->resetView(); });
    connect(gm, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int m) { g2_->setMode(m); });
    connect(asl, &QSlider::valueChanged, this, [this](int val) { g2_->setParam(val / 10.0); g3_->setParam(val / 10.0); });
    connect(exg, &QPushButton::clicked, this, [this, tabs] { QString f = QFileDialog::getSaveFileName(this, "Export graph", "graph.png", "PNG (*.png)"); if (!f.isEmpty()) tabs->currentWidget()->grab().save(f, "PNG"); });
    connect(gl_, &GLSurface::failed, this, [this, tabs] { tabs->setCurrentIndex(2); statusBar()->showMessage("OpenGL could not start on this graphics driver, so the software 3D view is shown instead", 8000); }, Qt::QueuedConnection);
    onWidth(w, [=](int ww) { reflow(cg, ctrls, qBound(2, ww / 170, 7)); reflow(eqGrid, eqCells, ww > 900 ? 2 : 1); });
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
static QString ttestText(const QVector<double> &x, const QVector<double> &y, double mu0) {
    cc::TTest r; QString kind; std::vector<double> a(x.begin(), x.end()), b(y.begin(), y.end());
    if (y.size() >= 2) { r = cc::ttest_welch(a, b); kind = "Welch two-sample t-test (X vs Y)"; } else { r = cc::ttest_one(a, mu0); kind = QString("One-sample t-test (H0: mean = %1)").arg(mu0); }
    if (!r.ok) return "Enter at least 2 values with some variation";
    return QString("%1\nt = %2     df = %3\np-value (two-tailed) = %4\nMean difference = %5\n%6").arg(kind).arg(r.t, 0, 'g', 6).arg(r.df, 0, 'g', 6).arg(r.p, 0, 'g', 4).arg(r.diff, 0, 'g', 6)
        .arg(r.p < 0.05 ? "Significant at the 5% level (reject H0)" : "Not significant at the 5% level");
}
static void addStatCards(CardPage &cp) {                // regression, correlation, z/F/chi-square/ANOVA, non-parametric tests, bootstrap, outliers
    auto mk = [&cp](const QString &title, const QString &ic, QStringList lab, QStringList def, std::function<QString(QStringList)> fn) { addTextCard(cp, title, ic, lab, def, fn); };
    mk("ANOVA (one-way)", "stats", {"Groups, separated by ;"}, {"6 8 4 5 3 4; 8 12 9 11 6 8; 13 9 11 8 7 12"}, [](QStringList s) {
        std::vector<std::vector<double>> g; for (const QString &p : s[0].split(';', Qt::SkipEmptyParts)) { auto d = nums(p); g.emplace_back(d.begin(), d.end()); } auto a = cc::anova_oneway(g);
        if (!a.ok) return QString("Enter at least two groups (separated by ;) with 2+ values each and some spread");
        return QString("F(%1, %2) = <b>%3</b><br>p-value = <b>%4</b><br>SS between = %5, SS within = %6<br>%7").arg(a.df1).arg(a.df2).arg(a.F, 0, 'g', 6).arg(a.p, 0, 'g', 4).arg(a.ssb, 0, 'g', 6).arg(a.ssw, 0, 'g', 6)
            .arg(QString(a.p < 0.05 ? "Group means differ significantly (5% level)" : "No significant difference (5% level)")); });
    mk("Chi-square test", "stats", {"Observed counts", "Expected (blank = equal)"}, {"18 22 20 40", ""}, [](QStringList s) {
        auto o = nums(s[0]), e = nums(s[1]); if (o.size() < 2) return QString("Enter at least two observed counts"); double tot = 0; for (double x : o) tot += x; if (e.isEmpty()) e = QVector<double>(o.size(), tot / o.size());
        if (e.size() != o.size()) return QString("Observed and expected lists need the same length"); double c = 0; for (int i = 0; i < o.size(); ++i) { if (e[i] <= 0) return QString("Expected values must be positive"); c += (o[i] - e[i]) * (o[i] - e[i]) / e[i]; }
        double df = o.size() - 1, p = cc::chi2_p(c, df); return QString("χ² = <b>%1</b>, df = %2<br>p-value = <b>%3</b><br>%4").arg(c, 0, 'g', 6).arg(df).arg(p, 0, 'g', 4).arg(QString(p < 0.05 ? "Observed differs from expected (5% level)" : "Consistent with expected (5% level)")); });
    mk("Bootstrap CI (mean)", "npv", {"Data", "Resamples"}, {"4.1 5.0 5.9 4.7 5.3 6.2 4.4 5.6 5.1 4.9", "5000"}, [](QStringList s) {
        auto d = nums(s[0]); if (d.size() < 3) return QString("Enter at least 3 values"); std::vector<double> x(d.begin(), d.end()); double lo, hi, m = 0; cc::bootstrap_mean_ci(x, qBound(200, s[1].toInt(), 100000), 12345, lo, hi);
        for (double t : x) m += t; m /= x.size(); return QString("Mean = %1<br>95&#37; bootstrap CI: <b>%2 to %3</b>").arg(m, 0, 'g', 6).arg(lo, 0, 'g', 6).arg(hi, 0, 'g', 6); });
    mk("Multiple regression", "growth", {"Variables x1; x2; ...; y  (last one is y)"}, {"1 2 3 4 5 6; 2 1 4 3 6 5; 3 4 8 9 14 13"}, [](QStringList s) {
        std::vector<std::vector<double>> cols; for (const QString &p : s[0].split(';', Qt::SkipEmptyParts)) { auto d = nums(p); cols.emplace_back(d.begin(), d.end()); }
        if (cols.size() < 2) return QString("Enter at least one predictor and the y values, separated by ;");
        std::vector<double> y = cols.back(); cols.pop_back(); auto r = cc::ols(cols, y); if (!r.ok) return QString("Not enough data, or the predictors are linearly dependent");
        QString t = QString("y = <b>%1</b>").arg(r.beta[0], 0, 'g', 6); for (size_t j = 1; j < r.beta.size(); ++j) t += QString(" %1 <b>%2</b>·x%3").arg(QString(r.beta[j] < 0 ? "−" : "+")).arg(std::fabs(r.beta[j]), 0, 'g', 6).arg(int(j));
        return t + QString("<br>R² = <b>%1</b>  (n = %2)").arg(r.r2, 0, 'g', 6).arg(int(y.size())); });
    mk("Correlation test", "stats", {"X values", "Y values"}, {"1 2 3 4 5 6 7 8", "2.1 3.9 6.2 7.8 10.1 12.2 13.8 16.1"}, [](QStringList s) {
        auto x = nums(s[0]), y = nums(s[1]); auto c = cc::corr_test(std::vector<double>(x.begin(), x.end()), std::vector<double>(y.begin(), y.end()));
        if (!c.ok) return QString("Enter two lists of equal length (3+ values) with some variation");
        return QString("r = <b>%1</b>, R² = %2<br>t = %3, df = %4<br>p-value = <b>%5</b><br>%6").arg(c.r, 0, 'g', 6).arg(c.r * c.r, 0, 'g', 6).arg(c.t, 0, 'g', 6).arg(c.df).arg(c.p, 0, 'g', 4)
            .arg(QString(c.p < 0.05 ? "Significant linear correlation (5% level)" : "No significant correlation (5% level)")); });
    mk("z-test (known σ)", "npv", {"Sample mean", "Hypothesised mean", "Std dev σ", "Sample size n"}, {"52", "50", "8", "64"}, [](QStringList s) {
        double m = s[0].toDouble(), m0 = s[1].toDouble(), sd = s[2].toDouble(), n = s[3].toDouble(); if (sd <= 0 || n < 1) return QString("σ must be above 0 and n at least 1");
        double z = (m - m0) / (sd / std::sqrt(n)), p = cc::z_p_two_tailed(z);
        return QString("z = <b>%1</b><br>p-value (two-tailed) = <b>%2</b><br>%3").arg(z, 0, 'g', 6).arg(p, 0, 'g', 4).arg(QString(p < 0.05 ? "Reject H0 at the 5% level" : "Do not reject H0 at the 5% level")); });
    mk("Mann–Whitney U test", "stats", {"Group 1", "Group 2"}, {"1.83 0.50 1.62 2.48 1.68 1.88 1.55 3.06 1.30", "0.878 0.647 0.598 2.05 1.06 1.29 1.06 3.14 1.29"}, [](QStringList s) {
        auto a = nums(s[0]), b = nums(s[1]); auto m = cc::mann_whitney(std::vector<double>(a.begin(), a.end()), std::vector<double>(b.begin(), b.end())); if (!m.ok) return QString("Enter two groups with at least 2 values each");
        return QString("U₁ = %1, U₂ = %2<br>z = %3<br>p-value (two-tailed, normal approximation) = <b>%4</b><br>%5").arg(m.u1).arg(m.u2).arg(m.z, 0, 'g', 5).arg(m.p, 0, 'g', 4).arg(QString(m.p < 0.05 ? "The groups differ (5% level)" : "No significant difference (5% level)")); });
    mk("F-test (two variances)", "stats", {"Sample 1", "Sample 2"}, {"20.7 21.5 19.8 22.9 20.1 23.4 21.0 19.5", "20.9 21.1 20.8 21.4 21.0 20.6 21.2"}, [](QStringList s) {
        auto a = nums(s[0]), b = nums(s[1]); auto f = cc::f_test_variances(std::vector<double>(a.begin(), a.end()), std::vector<double>(b.begin(), b.end())); if (!f.ok) return QString("Enter two samples with at least 2 values and some spread");
        return QString("F(%1, %2) = <b>%3</b><br>p-value (two-sided) = <b>%4</b><br>%5").arg(f.df1).arg(f.df2).arg(f.F, 0, 'g', 6).arg(f.p, 0, 'g', 4).arg(QString(f.p < 0.05 ? "The variances differ (5% level)" : "The variances are similar (5% level)")); });
    mk("Outlier detector", "chart", {"Data", "IQR multiplier"}, {"12 14 13 15 14 13 98 14 12 15", "1.5"}, [](QStringList s) {
        auto d = nums(s[0]); if (d.size() < 4) return QString("Enter at least 4 values"); std::vector<double> x(d.begin(), d.end()); double k = s[1].toDouble() > 0 ? s[1].toDouble() : 1.5, q1 = cc::percentile_lin(x, .25), q3 = cc::percentile_lin(x, .75); auto o = cc::outliers_iqr(x, k);
        QString t = QString("Q1 = %1, Q3 = %2<br>Fences: %3 to %4<br>").arg(q1, 0, 'g', 6).arg(q3, 0, 'g', 6).arg(q1 - k * (q3 - q1), 0, 'g', 6).arg(q3 + k * (q3 - q1), 0, 'g', 6);
        if (o.empty()) return t + "No outliers found"; t += "<b>Outliers:</b> "; for (double v : o) t += QString::number(v, 'g', 8) + "  "; return t; });
    mk("Wilcoxon signed-rank test", "stats", {"Before", "After (paired)"}, {"125 115 130 140 140 115 140 125 140 135", "110 122 125 120 140 124 123 137 135 145"}, [](QStringList s) {
        auto a = nums(s[0]), b = nums(s[1]); if (a.size() != b.size()) return QString("The two lists must have the same length (paired data)");
        auto w = cc::wilcoxon_signed(std::vector<double>(a.begin(), a.end()), std::vector<double>(b.begin(), b.end())); if (!w.ok) return QString("Needs at least 6 non-zero differences");
        return QString("n = %1 non-zero pairs, W = <b>%2</b><br>z = %3<br>p-value (two-tailed, normal approximation) = <b>%4</b><br>%5").arg(w.n).arg(w.w).arg(w.z, 0, 'g', 5).arg(w.p, 0, 'g', 4).arg(QString(w.p < 0.05 ? "The paired samples differ (5% level)" : "No significant difference (5% level)")); });
}
QWidget *ProWindow::buildStats() {
    auto cp = newCardPage("Tap a tile to show or hide a tool. Paste numbers separated by spaces, commas or new lines; every card updates as you type.");
    {   auto *card = new QFrame; card->setObjectName("card"); auto *col = new QVBoxLayout(card); col->setContentsMargins(16, 14, 16, 16); col->addWidget(heading("Data summary", "stats"));
        auto *dx = new QPlainTextEdit("12 15 11 18 20 15 9 14 17 15 22 13"), *dy = new QPlainTextEdit; dx->setMaximumHeight(80); dy->setMaximumHeight(60); dy->setPlaceholderText("Optional Y values (same count as X): adds regression and a scatter plot");
        auto *out = new QLabel; out->setObjectName("out"); out->setTextFormat(Qt::PlainText); out->setWordWrap(true); statsOut_ = out; chart_ = new StatChart; chart_->setMinimumHeight(230); chart_->setDark(dark_);
        col->addWidget(dx); col->addWidget(dy); col->addWidget(chart_); col->addWidget(out);
        auto upd = [=] { auto x = nums(dx->toPlainText()), y = nums(dy->toPlainText()); out->setText(statText(x, y)); chart_->setData(x, y.size() == x.size() ? y : QVector<double>()); };
        connect(dx, &QPlainTextEdit::textChanged, card, upd); connect(dy, &QPlainTextEdit::textChanged, card, upd); upd();
        auto *chip = btn("Data summary", "alt"); chip->setCheckable(true); chip->setIcon(appIcon("stats", iconColor("stats"), 22)); chip->setIconSize(QSize(22, 22)); cp.chips->append(chip); cp.cards->append(card); }
    auto mk = [&cp](const QString &title, const QString &ic, QStringList lab, QStringList def, std::function<QString(QStringList)> fn) { addTextCard(cp, title, ic, lab, def, fn); };
    mk("Normal distribution", "growth", {"Mean μ", "Std dev σ", "x"}, {"0", "1", "1.96"}, [](QStringList s) {
        double m = s[0].toDouble(), sd = s[1].toDouble(), x = s[2].toDouble(); if (sd <= 0) return QString("σ must be above 0"); double z = (x - m) / sd, cdf = 0.5 * (1 + std::erf(z / std::sqrt(2.0)));
        return QString("z = <b>%1</b><br>pdf f(x) = %2<br>P(X ≤ x) = <b>%3</b><br>P(X &gt; x) = %4").arg(z, 0, 'g', 6).arg(std::exp(-z * z / 2) / (sd * std::sqrt(2 * M_PI)), 0, 'g', 6).arg(cdf, 0, 'g', 6).arg(1 - cdf, 0, 'g', 6); });
    mk("t-test (one or two samples)", "npv", {"Sample X", "Sample Y (optional)", "Hypothesised mean"}, {"12 15 11 18 20 15 9 14 17 15 22 13", "", "15"}, [](QStringList s) { return ttestText(nums(s[0]), nums(s[1]), s[2].toDouble()).toHtmlEscaped().replace("\n", "<br>"); });
    mk("Binomial probability", "chart", {"Trials n", "Successes k", "Probability p"}, {"10", "3", "0.5"}, [](QStringList s) {
        int n = s[0].toInt(), k = s[1].toInt(); double p = s[2].toDouble(); if (n < 1 || n > 1000 || k < 0 || k > n || p < 0 || p > 1) return QString("Use 1 ≤ n ≤ 1000, 0 ≤ k ≤ n and 0 ≤ p ≤ 1");
        auto pm = [&](int j) { double lp = std::lgamma(n + 1.0) - std::lgamma(j + 1.0) - std::lgamma(n - j + 1.0); lp += (j == 0) ? 0.0 : (p > 0 ? j * std::log(p) : -1e300); lp += (n - j == 0) ? 0.0 : (p < 1 ? (n - j) * std::log(1 - p) : -1e300); return std::exp(lp); };
        double cum = 0; for (int j = 0; j <= k; ++j) cum += pm(j); return QString("P(X = %1) = <b>%2</b><br>P(X ≤ %1) = %3<br>P(X ≥ %1) = %4<br>mean = %5, std dev = %6").arg(k).arg(pm(k), 0, 'g', 6).arg(cum, 0, 'g', 6).arg(1 - cum + pm(k), 0, 'g', 6).arg(n * p, 0, 'g', 6).arg(std::sqrt(n * p * (1 - p)), 0, 'g', 6); });
    mk("Poisson probability", "chart", {"Mean rate λ", "Events k"}, {"4", "2"}, [](QStringList s) {
        double lam = s[0].toDouble(); int k = s[1].toInt(); if (lam < 0 || lam > 1000 || k < 0 || k > 5000) return QString("Use 0 ≤ λ ≤ 1000 and 0 ≤ k ≤ 5000");
        auto pm = [&](int j) { return lam == 0 ? (j == 0 ? 1.0 : 0.0) : std::exp(-lam + j * std::log(lam) - std::lgamma(j + 1.0)); }; double cum = 0; for (int j = 0; j <= k; ++j) cum += pm(j);
        return QString("P(X = %1) = <b>%2</b><br>P(X ≤ %1) = %3<br>P(X ≥ %1) = %4").arg(k).arg(pm(k), 0, 'g', 6).arg(cum, 0, 'g', 6).arg(1 - cum + pm(k), 0, 'g', 6); });
    addStatCards(cp);
    finishCardPage(cp, 3); return cp.page;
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
        {"Force", UL{{"newton",1},{"kN",1000},{"kgf",9.80665},{"lbf",4.448222},{"dyne",1e-5}}},
        {"Torque", UL{{"N·m",1},{"kgf·m",9.80665},{"lbf·ft",1.355818},{"lbf·in",0.1129848}}},
        {"Density", UL{{"kg/m³",1},{"g/cm³",1000},{"lb/ft³",16.01846},{"g/mL",1000}}},
        {"Frequency", UL{{"Hz",1},{"kHz",1e3},{"MHz",1e6},{"GHz",1e9},{"RPM",1.0/60}}},
        {"Cooking", UL{{"millilitre",1e-6},{"litre",1e-3},{"teaspoon (US)",4.928922e-6},{"tablespoon (US)",1.478676e-5},{"cup (US)",2.365882e-4},{"fl oz (US)",2.957353e-5}}},
        {"Typography", UL{{"point",1},{"pica",12},{"pixel (96 dpi)",0.75},{"millimetre",2.834646},{"inch",72}}},
        {"Pressure", UL{{"pascal",1},{"kPa",1000},{"bar",1e5},{"psi",6894.757},{"atm",101325},{"mmHg",133.322}}},
        {"Power", UL{{"watt",1},{"kW",1000},{"horsepower",745.7},{"BTU/h",0.29307}}},
        {"Volume", UL{{"litre",1},{"mL",.001},{"m³",1000},{"US gallon",3.785412},{"cup (US)",.2365882},{"fl oz (US)",.0295735}}},
        {"Angle", UL{{"degree",1},{"radian",57.29578},{"gradian",0.9},{"turn",360}}},
        {"Temperature", UL{{"°C",0},{"°F",0},{"K",0}}}};
    auto *w = new QWidget; auto *v = new QVBoxLayout(w); v->setContentsMargins(16, 16, 16, 16);
    auto *cat = new QComboBox; cat->addItems(D.keys()); auto *from = new QComboBox, *to = new QComboBox; auto *val = new QLineEdit("1"); auto *out = new QLabel; out->setObjectName("out");
    auto *sw = btn("Swap", "alt"); auto *row = new QHBoxLayout; auto *prec = new QSpinBox; prec->setRange(3, 15); prec->setValue(10); prec->setPrefix("Digits: ");
    row->addWidget(val, 2); row->addWidget(from, 1); row->addWidget(sw); row->addWidget(to, 1); row->addWidget(prec);
    v->addWidget(heading("Unit converter", "conv")); v->addWidget(cat); v->addLayout(row); auto *all = new QLabel; all->setObjectName("out"); all->setTextFormat(Qt::PlainText); v->addWidget(out); v->addWidget(new QLabel("<b>The same value in every unit</b>")); v->addWidget(all); v->addStretch();
    auto calc = [=] {
        double x = val->text().toDouble(), r = 0; QString tbl; QString c = cat->currentText(), a = from->currentText(), b = to->currentText();
        if (c == "Temperature") { double C = a == "°C" ? x : a == "°F" ? (x - 32) * 5 / 9 : x - 273.15; r = b == "°C" ? C : b == "°F" ? C * 9 / 5 + 32 : C + 273.15; for (const QString &u : {QString("°C"), QString("°F"), QString("K")}) { double tv = u == "°C" ? C : u == "°F" ? C * 9 / 5 + 32 : C + 273.15; tbl += QString("%1  %2\n").arg(QString::number(tv, 'g', prec->value()), -24).arg(u); } }
        else { double ff = 0, tf = 1; for (const auto &p : D[c]) { if (p.first == a) ff = p.second; if (p.first == b) tf = p.second; } r = x * ff / tf; for (const auto &p : D[c]) tbl += QString("%1  %2\n").arg(QString::number(x * ff / p.second, 'g', prec->value()), -24).arg(p.first); }
        out->setText(QString("%1 %2  =  %3 %4").arg(x).arg(a).arg(r, 0, 'g', prec->value()).arg(b)); all->setText(tbl.trimmed()); };
    auto fill = [=] { QSignalBlocker b1(from), b2(to); from->clear(); to->clear(); for (const auto &p : D[cat->currentText()]) { from->addItem(p.first); to->addItem(p.first); } to->setCurrentIndex(qMin(1, to->count() - 1)); calc(); };
    connect(cat, QOverload<int>::of(&QComboBox::currentIndexChanged), this, fill);
    connect(from, QOverload<int>::of(&QComboBox::currentIndexChanged), this, calc); connect(to, QOverload<int>::of(&QComboBox::currentIndexChanged), this, calc);
    connect(val, &QLineEdit::textChanged, this, calc); connect(prec, QOverload<int>::of(&QSpinBox::valueChanged), this, calc);
    connect(sw, &QPushButton::clicked, this, [=] { int i = from->currentIndex(); from->setCurrentIndex(to->currentIndex()); to->setCurrentIndex(i); });
    fill(); return w;
}

/* ---------------- My Dashboard: several tools on one screen ---------------- */
void ProWindow::relayoutDash() {
    while (QLayoutItem *it = dashGrid_->takeAt(0)) delete it;
    for (int i = 0; i < dashCards_.size(); ++i) { dashGrid_->addWidget(dashCards_[i], i / dashCols_, i % dashCols_, Qt::AlignTop); }
    for (int c = 0; c < 8; ++c) dashGrid_->setColumnStretch(c, c < dashCols_ ? 1 : 0);
}
void ProWindow::addDashWidget(const QString &kind) {
    auto *card = new QFrame; card->setObjectName("card"); auto *cv = new QVBoxLayout(card); cv->setContentsMargins(12, 8, 12, 12);
    auto *bar = new QHBoxLayout; auto *t = new QLabel(kind); t->setProperty("kind", "h2"); auto *x = new QToolButton; x->setText("✕"); x->setToolTip("Remove from dashboard");
    static const QHash<QString, QString> KI = {{"Calculator", "calc"}, {"Graph", "graph"}, {"Loan EMI", "loan"}, {"Percentage", "tax"}, {"Statistics", "stats"}, {"Notes", "pen"}, {"Hub calculator", "hub"}, {"Stopwatch", "timer"}, {"Checklist", "check"}, {"Clock", "clock"}};
    auto *ic0 = new QLabel; ic0->setPixmap(appIcon(KI.value(kind, "calc"), iconColor(KI.value(kind, "calc")), 22).pixmap(22, 22)); bar->addWidget(ic0); bar->addWidget(t, 1); bar->addWidget(x); cv->addLayout(bar);
    auto *body = new QWidget; body->setObjectName("bodyw"); auto *b = new QVBoxLayout(body); b->setContentsMargins(0, 0, 0, 0); cv->addWidget(body, 1);
    auto field = [&](const QString &ph, const QString &d) { auto *e = new QLineEdit(d); e->setPlaceholderText(ph); b->addWidget(e); return e; };
    auto lab = [&] { auto *l = new QLabel; l->setObjectName("out"); l->setTextFormat(Qt::PlainText); l->setWordWrap(true); b->addWidget(l); return l; };
    if (kind == "Calculator") {
        auto *e = field("Type an expression, e.g. 2*(3+4)^2", ""); auto *r = lab(); r->setText("Result appears here");
        connect(e, &QLineEdit::textChanged, this, [=] { if (e->text().trimmed().isEmpty()) { r->setText("Result appears here"); return; } cc::Expr ex(e->text().toStdString()); std::string er; cc::Ctx c; c.deg = deg_; double v = NAN;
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
    } else if (kind == "Hub calculator") { b->addWidget(miniHub(), 1);
    } else if (kind == "Stopwatch") {
        auto *l = new QLabel("00:00.0"); l->setAlignment(Qt::AlignCenter); l->setStyleSheet("font-size:38px;font-weight:300"); auto *tm = new QTimer(l); auto el = std::make_shared<QElapsedTimer>(); auto acc = std::make_shared<qint64>(0);
        auto *run = btn("Start"), *rs = btn("Reset", "alt"); auto *rw = new QHBoxLayout; rw->addWidget(run); rw->addWidget(rs); b->addWidget(l); b->addLayout(rw); b->addStretch();
        auto show = [=] { qint64 ms = *acc + (tm->isActive() ? el->elapsed() : 0); l->setText(QString("%1:%2.%3").arg(ms / 60000, 2, 10, QChar('0')).arg(ms / 1000 % 60, 2, 10, QChar('0')).arg(ms / 100 % 10)); };
        connect(tm, &QTimer::timeout, l, show);
        connect(run, &QPushButton::clicked, l, [=] { if (tm->isActive()) { *acc += el->elapsed(); tm->stop(); run->setText("Start"); } else { el->restart(); tm->start(100); run->setText("Pause"); } show(); });
        connect(rs, &QPushButton::clicked, l, [=] { *acc = 0; el->restart(); show(); });
    } else if (kind == "Checklist") {
        auto *e = field("Add a task, press Enter", ""); auto *lst = new QListWidget; lst->setObjectName("hist"); b->addWidget(lst, 1);
        connect(e, &QLineEdit::returnPressed, this, [=] { if (e->text().trimmed().isEmpty()) return; auto *it = new QListWidgetItem(e->text().trimmed()); it->setFlags(it->flags() | Qt::ItemIsUserCheckable); it->setCheckState(Qt::Unchecked); lst->addItem(it); e->clear(); });
    } else if (kind == "Clock") {
        auto *l = new QLabel; l->setAlignment(Qt::AlignCenter); l->setStyleSheet("font-size:40px;font-weight:300"); auto *d = new QLabel; d->setAlignment(Qt::AlignCenter); b->addWidget(l); b->addWidget(d); b->addStretch(); auto *tm = new QTimer(l);
        auto up = [=] { l->setText(QTime::currentTime().toString("HH:mm:ss")); d->setText(QDate::currentDate().toString("dddd, d MMMM yyyy")); }; connect(tm, &QTimer::timeout, l, up); tm->start(1000); up();
    } else { auto *n = new QPlainTextEdit; n->setPlaceholderText("Notes…"); b->addWidget(n, 1); }
    dashCards_.append(card); dashKinds_.append(kind); QSettings("CustCalc", "Pro").setValue("dash", dashKinds_);
    connect(x, &QToolButton::clicked, this, [=] {
        int i = dashCards_.indexOf(card); if (i < 0) return; lastRemoved_ = kind; dashCards_.removeAt(i); dashKinds_.removeAt(i); QSettings("CustCalc", "Pro").setValue("dash", dashKinds_);
        card->setMinimumHeight(0); auto *an = new QPropertyAnimation(card, "maximumHeight", card); an->setDuration(240); an->setStartValue(card->height()); an->setEndValue(0); an->setEasingCurve(QEasingCurve::InCubic);
        connect(an, &QPropertyAnimation::finished, this, [=] { card->hide(); card->deleteLater(); relayoutDash(); }); an->start(); });
    relayoutDash();
    card->setMinimumHeight(0); card->setMaximumHeight(0);                          // pop-in animation
    auto *an = new QPropertyAnimation(card, "maximumHeight", card); an->setDuration(420); an->setStartValue(0); an->setEndValue(330); an->setEasingCurve(QEasingCurve::OutBack);
    connect(an, &QPropertyAnimation::finished, card, [card] { card->setMinimumHeight(260); card->setMaximumHeight(QWIDGETSIZE_MAX); });
    QTimer::singleShot(qMin(int(dashCards_.size()), 6) * 70, an, [an] { an->start(QAbstractAnimation::DeleteWhenStopped); });
}
QWidget *ProWindow::buildDashboard() {
    auto *w = new QWidget; auto *v = new QVBoxLayout(w); v->setContentsMargins(16, 16, 16, 16);
    auto *top = new QHBoxLayout; auto *t = new QLabel("My Dashboard"); t->setObjectName("h1"); t->setStyleSheet("font-size:26px");
    const QStringList kinds{"Calculator", "Graph", "Loan EMI", "Percentage", "Statistics", "Notes", "Hub calculator", "Stopwatch", "Checklist", "Clock"};
    auto *kind = new QComboBox; kind->addItems(kinds); kind->setFixedWidth(170);
    auto *add = btn("Add widget"); add->setIcon(icon("add")); iconBtns_.append({add, "add"});
    top->addWidget(t); top->addStretch(); auto *many = btn("Add several…", "alt"), *undo = btn("Undo remove", "alt"), *reset = btn("Reset", "alt");
    top->addWidget(kind); top->addWidget(add); top->addWidget(many); top->addWidget(undo); auto *ex2 = btn("Export", "alt"), *im2 = btn("Import", "alt"); top->addWidget(reset); top->addWidget(ex2); top->addWidget(im2); v->addLayout(top);
    auto *sc = new QScrollArea; sc->setWidgetResizable(true); sc->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff); auto *inner = new QWidget; inner->setObjectName("bodyw"); dashGrid_ = new QGridLayout(inner); dashGrid_->setSpacing(12); sc->setWidget(inner); v->addWidget(sc, 1); onWidth(w, [this](int ww) { int c = qBound(1, ww / 340, 4); if (c != dashCols_) { dashCols_ = c; relayoutDash(); } });
    QSettings s("CustCalc", "Pro"); QStringList init = s.contains("dash") ? s.value("dash").toStringList() : QStringList{"Calculator", "Graph", "Loan EMI"};
    for (const QString &k : init) addDashWidget(k);
    connect(add, &QPushButton::clicked, this, [this, kind] { QString k = kind->currentText();
        if (dashKinds_.contains(k) && QMessageBox::question(this, "Duplicate widget", QString("You already have a %1 widget. Add another one?").arg(k)) != QMessageBox::Yes) return; addDashWidget(k); });
    connect(ex2, &QPushButton::clicked, this, [this] { QString f = QFileDialog::getSaveFileName(this, "Export dashboard", "dashboard.json", "JSON (*.json)"); if (f.isEmpty()) return;
        QFile file(f); if (file.open(QIODevice::WriteOnly)) file.write(QJsonDocument(QJsonObject{{"widgets", QJsonArray::fromStringList(dashKinds_)}}).toJson()); });
    connect(im2, &QPushButton::clicked, this, [this] { QString f = QFileDialog::getOpenFileName(this, "Import dashboard", QString(), "JSON (*.json)"); if (f.isEmpty()) return;
        QFile file(f); if (!file.open(QIODevice::ReadOnly)) return; QJsonArray arr = QJsonDocument::fromJson(file.readAll()).object()["widgets"].toArray(); if (arr.isEmpty()) return;
        for (auto *c : dashCards_) { c->hide(); c->deleteLater(); } dashCards_.clear(); dashKinds_.clear(); for (const auto &v : arr) addDashWidget(v.toString()); });
    connect(many, &QPushButton::clicked, this, [this, kinds] {
        QDialog dlg(this); dlg.setWindowTitle("Add several widgets"); auto *dv = new QVBoxLayout(&dlg); QVector<QCheckBox *> cbs;
        for (const QString &k : kinds) { auto *cb = new QCheckBox(k); dv->addWidget(cb); cbs << cb; }
        auto *bb = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel); dv->addWidget(bb); connect(bb, &QDialogButtonBox::accepted, &dlg, &QDialog::accept); connect(bb, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        if (dlg.exec() == QDialog::Accepted) for (auto *cb : cbs) if (cb->isChecked()) addDashWidget(cb->text()); });
    connect(undo, &QPushButton::clicked, this, [this] { if (!lastRemoved_.isEmpty()) { addDashWidget(lastRemoved_); lastRemoved_.clear(); } });
    connect(reset, &QPushButton::clicked, this, [this] { for (auto *c : dashCards_) { c->hide(); c->deleteLater(); } dashCards_.clear(); dashKinds_.clear(); for (const QString &k : {"Calculator", "Graph", "Loan EMI"}) addDashWidget(k); });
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
    auto *off = btn("Solve offline"), *on = btn("Ask AI (online)", "alt"), *toCalc = btn("Send to Calculator", "alt"), *toGraph = btn("Plot it", "alt"); auto *row = new QHBoxLayout; row->addWidget(q, 1); row->addWidget(off); row->addWidget(on); row->addWidget(toCalc); row->addWidget(toGraph);
    auto *key = new QLineEdit; key->setEchoMode(QLineEdit::Password); key->setPlaceholderText("API key (kept in memory only)");
    auto *model = new QLineEdit("claude-sonnet-5-5"), *ep = new QLineEdit("https://api.anthropic.com/v1/messages");
    auto *cfg = new QHBoxLayout; cfg->addWidget(key, 2); cfg->addWidget(model, 1); cfg->addWidget(ep, 2);
    auto *out = new QTextEdit; out->setReadOnly(true); out->setPlaceholderText("Answers and worked steps appear here.");
    auto *note = new QLabel("Offline mode runs entirely on your device. Online mode sends only your question text to the endpoint you configure, using your own API key."); note->setObjectName("sub"); note->setWordWrap(true);
    v->addWidget(heading("AI Math Assistant", "ai")); v->addLayout(row); v->addLayout(cfg); v->addWidget(note); v->addWidget(out, 1);
    auto solve = [=] {
        QString e = nlExpr(q->text()); cc::Expr ex(e.toStdString()); std::vector<std::string> st; cc::Ctx c; c.deg = deg_; c.steps = &st; std::string er; double r = NAN;
        if (ex.ok()) r = ex.eval(c, &er); else er = ex.error();
        if (!er.empty()) { out->setPlainText("I couldn't solve that offline (" + QString::fromStdString(er) + ").\nTry a form like “15% of 240” or “sqrt(144)”, or use Ask AI (online)."); return; }
        QString t = "Interpreted as:  " + e + "\n\n"; int n = 1; for (auto &x : st) t += QString::number(n++) + ". " + QString::fromStdString(x) + "\n";
        out->setPlainText(t + "\nAnswer:  " + QString::fromStdString(cc::fmt(r)));
    };
    connect(off, &QPushButton::clicked, this, solve); connect(q, &QLineEdit::returnPressed, this, solve);
    connect(toCalc, &QPushButton::clicked, this, [=] { nav_->setCurrentRow(2); disp_->setText(nlExpr(q->text())); evalNow(true); });
    connect(toGraph, &QPushButton::clicked, this, [=] { nav_->setCurrentRow(3); if (f2first_) { f2first_->setText(nlExpr(q->text())); emit f2first_->returnPressed(); } });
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

/* ---------------- Data Sheet (research): grid, CSV, formulas, charts ---------------- */
class SheetDelegate : public QStyledItemDelegate {          // shows the formula (not its result) when editing
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void setEditorData(QWidget *e, const QModelIndex &i) const override {
        QString f = i.data(Qt::UserRole).toString();
        if (!f.isEmpty()) if (auto *le = qobject_cast<QLineEdit *>(e)) { le->setText(f); return; }
        QStyledItemDelegate::setEditorData(e, i); }
};
static QString colName(int c) { QString s; for (++c; c > 0; c = (c - 1) / 26) s.prepend(QChar('A' + (c - 1) % 26)); return s; }
static int colIdx(const QString &s) { int c = 0; for (QChar ch : s.toUpper()) c = c * 26 + (ch.unicode() - 'A' + 1); return c - 1; }
static void fixHeaders(QTableWidget *t) { QStringList l; for (int j = 0; j < t->columnCount(); ++j) l << colName(j); t->setHorizontalHeaderLabels(l); }
static QVector<QStringList> parseCsv(const QString &t) {
    QVector<QStringList> rows; QStringList row; QString cur; bool q = false; QString first = t.section('\n', 0, 0);
    QChar d = ','; int best = first.count(','); if (first.count(';') > best) { d = ';'; best = first.count(';'); } if (first.count('\t') > best) d = '\t';
    for (int i = 0; i < t.size(); ++i) { QChar c = t[i];
        if (q) { if (c == '"') { if (i + 1 < t.size() && t[i + 1] == '"') { cur += '"'; ++i; } else q = false; } else cur += c; }
        else if (c == '"') q = true; else if (c == d) { row << cur; cur.clear(); }
        else if (c == '\n' || c == '\r') { if (c == '\r' && i + 1 < t.size() && t[i + 1] == '\n') ++i; row << cur; cur.clear(); if (!(row.size() == 1 && row[0].isEmpty())) rows << row; row.clear(); }
        else cur += c; }
    if (!cur.isEmpty() || !row.isEmpty()) { row << cur; rows << row; } return rows;
}
static QString rep(const QString &s, const QRegularExpression &re, const std::function<QString(const QRegularExpressionMatch &)> &fn) {
    QString out; int last = 0; auto it = re.globalMatch(s);
    while (it.hasNext()) { auto m = it.next(); out += s.mid(last, m.capturedStart() - last) + fn(m); last = m.capturedEnd(); }
    return out + s.mid(last);
}
static QString formulaValue(const QString &f, const std::function<double(int, int)> &val) {
    QString s = f.mid(1);
    s = rep(s, QRegularExpression("\\b([A-Za-z]{1,2})(\\d+):([A-Za-z]{1,2})(\\d+)\\b"), [&](const QRegularExpressionMatch &m) {
        int c1 = colIdx(m.captured(1)), c2 = colIdx(m.captured(3)), r1 = m.captured(2).toInt() - 1, r2 = m.captured(4).toInt() - 1; QStringList v;
        for (int r = qMin(r1, r2); r <= qMax(r1, r2); ++r) for (int c = qMin(c1, c2); c <= qMax(c1, c2); ++c) v << QString::number(val(r, c), 'g', 15); return v.join(","); });
    s = rep(s, QRegularExpression("\\b([A-Za-z]{1,2})(\\d+)\\b"), [&](const QRegularExpressionMatch &m) { return "(" + QString::number(val(m.captured(2).toInt() - 1, colIdx(m.captured(1))), 'g', 15) + ")"; });
    cc::Expr e(s.toLower().toStdString()); std::string er; cc::Ctx c; double v = e.ok() ? e.eval(c, &er) : NAN; if (!e.ok() || !er.empty()) return "#ERR";
    return QString::fromStdString(cc::fmt(v));
}
void ProWindow::recalcSheet() {
    QSignalBlocker b(sheet_);
    for (int pass = 0; pass < 3; ++pass) for (int i = 0; i < sheet_->rowCount(); ++i) for (int j = 0; j < sheet_->columnCount(); ++j) {
        auto *it = sheet_->item(i, j); if (!it) continue; QString f = it->data(Qt::UserRole).toString();
        if (f.startsWith("=")) it->setText(formulaValue(f, [this](int r, int c) { auto *x = sheet_->item(r, c); return x ? x->text().toDouble() : 0.0; })); }
}
QVector<QStringList> ProWindow::sheetRows() const {
    int R = 0, C = 0; for (int i = 0; i < sheet_->rowCount(); ++i) for (int j = 0; j < sheet_->columnCount(); ++j) { auto *it = sheet_->item(i, j); if (it && !it->text().isEmpty()) { R = i + 1; C = qMax(C, j + 1); } }
    QVector<QStringList> o; for (int i = 0; i < R; ++i) { QStringList r; for (int j = 0; j < C; ++j) { auto *it = sheet_->item(i, j); QString f = it ? it->data(Qt::UserRole).toString() : QString(); r << (f.isEmpty() ? (it ? it->text() : QString()) : f); } o << r; }
    return o;
}
void ProWindow::setSheetRows(const QVector<QStringList> &rows) {
    { QSignalBlocker b(sheet_); sheet_->clearContents(); int C = 0; for (const auto &r : rows) C = qMax(C, int(r.size()));
      sheet_->setRowCount(qMax(200, rows.size() + 30)); sheet_->setColumnCount(qMax(26, C + 4)); fixHeaders(sheet_);
      for (int i = 0; i < rows.size(); ++i) for (int j = 0; j < rows[i].size(); ++j) { auto *it = new QTableWidgetItem(rows[i][j]); if (rows[i][j].startsWith("=")) it->setData(Qt::UserRole, rows[i][j]); sheet_->setItem(i, j, it); } }
    recalcSheet(); refreshCols(); refreshChart();
}
void ProWindow::refreshCols() {
    QSignalBlocker b1(xcol_), b2(ycols_); int C = 0; for (int i = 0; i < sheet_->rowCount(); ++i) for (int j = 0; j < sheet_->columnCount(); ++j) { auto *it = sheet_->item(i, j); if (it && !it->text().isEmpty()) C = qMax(C, j + 1); }
    xcol_->clear(); ycols_->clear(); xcol_->addItem("Row number", -1);
    for (int j = 0; j < C; ++j) { auto *h = sheet_->item(0, j); QString n = hdr_->isChecked() && h && !h->text().isEmpty() ? h->text() : colName(j); xcol_->addItem(n, j); auto *li = new QListWidgetItem(n); li->setData(Qt::UserRole, j); ycols_->addItem(li); }
    if (C >= 2) { xcol_->setCurrentIndex(1); ycols_->item(1)->setSelected(true); } else if (C == 1) ycols_->item(0)->setSelected(true);
}
void ProWindow::refreshChart() {
    QVector<int> ys; for (auto *li : ycols_->selectedItems()) ys << li->data(Qt::UserRole).toInt(); std::sort(ys.begin(), ys.end());
    int xc = xcol_->currentData().toInt(), r0 = hdr_->isChecked() ? 1 : 0; QVector<QVector<double>> data(ys.size()); QStringList xl, names; QVector<double> xn; bool xnum = true;
    for (int r = r0; r < sheet_->rowCount(); ++r) {
        QVector<double> row; bool ok = !ys.isEmpty();
        for (int c : ys) { auto *it = sheet_->item(r, c); bool k = false; double v = 0; if (it && !it->text().isEmpty()) v = it->text().toDouble(&k); if (!k) { ok = false; break; } row << v; }
        if (!ok) continue; for (int i = 0; i < row.size(); ++i) data[i] << row[i];
        QString xt; if (xc >= 0) { auto *it = sheet_->item(r, xc); xt = it ? it->text() : QString(); } else xt = QString::number(r - r0 + 1);
        bool k = false; double xv = xt.toDouble(&k); if (!k) xnum = false; xl << xt; xn << xv;
    }
    if (!xnum) xn.clear();
    for (int c : ys) { auto *h = sheet_->item(0, c); names << (hdr_->isChecked() && h && !h->text().isEmpty() ? h->text() : colName(c)); }
    dchart_->setData(DataChart::Type(ctype_->currentIndex()), ctitle_->text(), names, data, xl, xn);
    QString cs; int col = sheet_->currentColumn(); if (col >= 0) { QVector<double> v; for (int r = r0; r < sheet_->rowCount(); ++r) { auto *it = sheet_->item(r, col); bool k = false; if (it) { double d = it->text().toDouble(&k); if (k) v << d; } } cs = "Column " + colName(col) + "\n\n" + statText(v, {}); }
    colStat_->setText(cs);
}
void ProWindow::sheetOpen() {
    QString f = QFileDialog::getOpenFileName(this, "Open CSV", QString(), "Data (*.csv *.tsv *.txt)"); if (f.isEmpty()) return;
    QFile file(f); if (!file.open(QIODevice::ReadOnly)) { QMessageBox::warning(this, "Open", "Could not read the file."); return; }
    setSheetRows(parseCsv(QString::fromUtf8(file.readAll())));
}
void ProWindow::sheetSave() {
    QString f = QFileDialog::getSaveFileName(this, "Save CSV", "data.csv", "CSV (*.csv)"); if (f.isEmpty()) return;
    QFile file(f); if (!file.open(QIODevice::WriteOnly)) return; QTextStream o(&file);
    int R = 0, C = 0; for (int i = 0; i < sheet_->rowCount(); ++i) for (int j = 0; j < sheet_->columnCount(); ++j) { auto *it = sheet_->item(i, j); if (it && !it->text().isEmpty()) { R = i + 1; C = qMax(C, j + 1); } }
    for (int i = 0; i < R; ++i) { QStringList l; for (int j = 0; j < C; ++j) { auto *it = sheet_->item(i, j); QString t = it ? it->text() : QString(); if (t.contains(QRegularExpression("[,\"\n]"))) t = "\"" + t.replace("\"", "\"\"") + "\""; l << t; } o << l.join(",") << "\n"; }
}
QWidget *ProWindow::buildSheet() {
    auto *w = new QWidget; auto *v = new QVBoxLayout(w); v->setContentsMargins(16, 16, 16, 16);
    sheet_ = new QTableWidget(200, 26); sheet_->setItemDelegate(new SheetDelegate(sheet_)); fixHeaders(sheet_); sheet_->horizontalHeader()->setDefaultSectionSize(96);
    fbar_ = new QLineEdit; fbar_->setPlaceholderText("fx   Type a value or formula such as =SUM(A2:A10)  or  =B2*1.5 + mean(C2:C9), then press Enter");
    hdr_ = new QCheckBox("First row is header"); hdr_->setChecked(true); auto *sidec = new QCheckBox("Side panel"); sidec->setChecked(true);
    auto tb = [&](const QString &t, const QString &ic) { auto *b = btn(t, "alt"); if (!ic.isEmpty()) { b->setIcon(icon(ic)); iconBtns_.append({b, ic}); } return b; };
    auto *bo = tb("Open CSV", "open"), *bs = tb("Save CSV", "save"), *br = tb("+ Rows", ""), *bc = tb("+ Column", ""), *bu = tb("Sort ↑", "sort"), *bd = tb("Sort ↓", "sort"), *bcl = tb("Clean", "clean"), *bdd = tb("Remove duplicates", ""), *bsm = tb("Sample data", "chart");
    auto *row = new QGridLayout; row->setSpacing(6); QVector<QWidget *> tbs{bo, bs, br, bc, bu, bd, bcl, bdd, bsm, hdr_, sidec}; reflow(row, tbs, 6); onWidth(w, [row, tbs](int ww) { reflow(row, tbs, qBound(2, ww / 140, 11)); });
    dchart_ = new DataChart; auto *sp = new QSplitter(Qt::Vertical); auto *top = new QWidget; auto *tv = new QVBoxLayout(top); tv->setContentsMargins(0, 0, 0, 0); tv->addWidget(fbar_); tv->addWidget(sheet_);
    sp->addWidget(top); sp->addWidget(dchart_); sp->setStretchFactor(0, 3); sp->setStretchFactor(1, 2);
    // side inspector
    auto *insp = new QTabWidget; insp->setObjectName("insp"); insp->setMinimumWidth(300); insp->setMaximumWidth(300); insp->setMinimumHeight(280);
    auto *cp = new QWidget; auto *cf = new QVBoxLayout(cp); ctype_ = new QComboBox; ctype_->addItems({"Line", "Area", "Bar", "Scatter", "Histogram", "Pie", "Box plot"});
    xcol_ = new QComboBox; ycols_ = new QListWidget; ycols_->setSelectionMode(QAbstractItemView::MultiSelection); ycols_->setObjectName("hist"); ctitle_ = new QLineEdit("Data chart"); auto *ex = btn("Export chart PNG", "alt");
    cf->addWidget(new QLabel("Chart type")); cf->addWidget(ctype_); cf->addWidget(new QLabel("X axis / labels")); cf->addWidget(xcol_); cf->addWidget(new QLabel("Y series (click to select several)")); cf->addWidget(ycols_, 1); cf->addWidget(new QLabel("Title")); cf->addWidget(ctitle_); cf->addWidget(ex);
    colStat_ = new QLabel; colStat_->setObjectName("out"); colStat_->setAlignment(Qt::AlignTop); colStat_->setTextFormat(Qt::PlainText); colStat_->setWordWrap(true);
    auto *hp = new QLabel("<b>Formulas</b><br>=SUM(A2:A9)<br>=mean(B2:B20)<br>=A2*B2+10<br>=sqrt(C3)<br>stdev, median, min, max, var…<br><br><b>Tips</b><br>• Select a column to see its statistics.<br>• Pick several Y series for grouped bars or multi-line charts.<br>• Clean trims spaces and deletes empty rows."); hp->setWordWrap(true); hp->setAlignment(Qt::AlignTop);
    insp->addTab(cp, "Chart"); insp->addTab(colStat_, "Column stats"); insp->addTab(hp, "Help");
    auto *main = new QHBoxLayout; main->addWidget(sp, 1); main->addWidget(insp); sp->setMinimumHeight(480); v->addLayout(row); v->addLayout(main, 1);
    onWidth(w, [main, insp](int ww) { bool narrow = ww < 1050; main->setDirection(narrow ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight); insp->setMinimumWidth(narrow ? 0 : 300); insp->setMaximumWidth(narrow ? QWIDGETSIZE_MAX : 300); });
    connect(sidec, &QCheckBox::toggled, insp, &QWidget::setVisible);
    connect(sheet_, &QTableWidget::itemChanged, this, [this](QTableWidgetItem *it) { { QSignalBlocker b(sheet_); QString t = it->text(); it->setData(Qt::UserRole, t.startsWith("=") ? QVariant(t) : QVariant()); } recalcSheet(); refreshChart(); });
    connect(sheet_, &QTableWidget::currentCellChanged, this, [this](int r, int c) { auto *it = sheet_->item(r, c); fbar_->setText(it ? (it->data(Qt::UserRole).toString().isEmpty() ? it->text() : it->data(Qt::UserRole).toString()) : QString()); refreshChart(); });
    connect(fbar_, &QLineEdit::returnPressed, this, [this] { int r = sheet_->currentRow(), c = sheet_->currentColumn(); if (r < 0) return; auto *it = sheet_->item(r, c); if (!it) { it = new QTableWidgetItem; sheet_->setItem(r, c, it); } it->setText(fbar_->text()); });
    connect(ctype_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] { refreshChart(); }); connect(xcol_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] { refreshChart(); });
    connect(ycols_, &QListWidget::itemSelectionChanged, this, [this] { refreshChart(); }); connect(ctitle_, &QLineEdit::textChanged, this, [this] { refreshChart(); });
    connect(hdr_, &QCheckBox::toggled, this, [this] { refreshCols(); refreshChart(); });
    connect(bo, &QPushButton::clicked, this, &ProWindow::sheetOpen); connect(bs, &QPushButton::clicked, this, &ProWindow::sheetSave);
    connect(br, &QPushButton::clicked, this, [this] { sheet_->setRowCount(sheet_->rowCount() + 50); });
    connect(bc, &QPushButton::clicked, this, [this] { sheet_->setColumnCount(sheet_->columnCount() + 1); fixHeaders(sheet_); });
    connect(ex, &QPushButton::clicked, this, [this] { QString f = QFileDialog::getSaveFileName(this, "Export chart", "chart.png", "PNG (*.png)"); if (!f.isEmpty()) dchart_->grab().save(f, "PNG"); });
    auto sortBy = [this](bool asc) { auto rows = sheetRows(); int c = sheet_->currentColumn(), s = hdr_->isChecked() ? 1 : 0; if (c < 0 || rows.size() <= s) return;
        std::stable_sort(rows.begin() + s, rows.end(), [=](const QStringList &a, const QStringList &b) { QString x = c < a.size() ? a[c] : QString(), y = c < b.size() ? b[c] : QString(); bool o1, o2; double dx = x.toDouble(&o1), dy = y.toDouble(&o2);
            bool less = (o1 && o2) ? dx < dy : x.toLower() < y.toLower(); bool gt = (o1 && o2) ? dx > dy : x.toLower() > y.toLower(); return asc ? less : gt; }); setSheetRows(rows); };
    connect(bu, &QPushButton::clicked, this, [=] { sortBy(true); }); connect(bd, &QPushButton::clicked, this, [=] { sortBy(false); });
    connect(bcl, &QPushButton::clicked, this, [this] { QVector<QStringList> o; for (QStringList r : sheetRows()) { bool any = false; for (QString &c : r) { c = c.trimmed(); any |= !c.isEmpty(); } if (any) o << r; } setSheetRows(o); });
    connect(bdd, &QPushButton::clicked, this, [this] { QVector<QStringList> o; QSet<QString> seen; for (const auto &r : sheetRows()) { QString k = r.join('\x1f'); if (!seen.contains(k)) { seen.insert(k); o << r; } } setSheetRows(o); });
    connect(bsm, &QPushButton::clicked, this, [this] { QVector<QStringList> d{{"Dose (mg)", "Response A", "Response B", "Group", "", "Mean A", "Mean B"}}; const double na[] = {1.2, -0.8, 0.5, -1.1, 0.9, -0.4, 1.4, -0.6, 0.3, -1.0, 0.7, 0.2};
        for (int i = 0; i < 12; ++i) { double dose = 5 * (i + 1); QStringList r{QString::number(dose), QString::number(2 + 0.8 * dose + 3 * na[i], 'f', 2), QString::number(5 + 0.5 * dose - 2 * na[i], 'f', 2), i % 2 ? "B" : "A"};
            if (i == 0) r << "" << "=mean(B2:B13)" << "=mean(C2:C13)"; d << r; }
        setSheetRows(d); });
    bsm->click(); return w;
}

/* ---------------- Calculator Hub: catalog-driven calculators grouped by category ---------------- */
struct CalcDef { QString cat, name; QStringList flab, fid, fdef, olab, oexp; };
static const QVector<CalcDef> &catalog() {
    static QVector<CalcDef> v; if (!v.isEmpty()) return v;
    for (const char *s : CALC_CATALOG) {
        QStringList p = QString::fromUtf8(s).split('|'); if (p.size() < 4) continue; CalcDef d; d.cat = p[0]; d.name = p[1];
        for (const QString &f : p[2].split(',')) { QString rest = f.section(':', 1); d.flab << f.section(':', 0, 0); d.fid << rest.section('=', 0, 0); d.fdef << rest.section('=', 1); }
        for (const QString &o : p[3].split(';')) { d.olab << o.section('=', 0, 0); d.oexp << o.section('=', 1); }
        v << d; }
    return v;
}
QWidget *ProWindow::buildHub() {
    auto *w = new QWidget; auto *h = new QHBoxLayout(w); h->setContentsMargins(16, 16, 16, 16); h->setSpacing(12); responsiveDir(w, h, 900);
    auto *cats = new QListWidget; cats->setObjectName("hist"); cats->setFixedWidth(160); auto *search = new QLineEdit; search->setPlaceholderText("Search all calculators…");
    auto *list = new QListWidget; list->setObjectName("hist"); list->setFixedWidth(250); hubSearch_ = search; hubList_ = list; list->setIconSize(QSize(22, 22)); list->setFixedWidth(270);
    QStringList cs{"★ Favourites"}; for (const auto &d : catalog()) if (!cs.contains(d.cat)) cs << d.cat;
    for (const QString &c : cs) { auto *ci = new QListWidgetItem(catIcon(c), c); cats->addItem(ci); } cats->setIconSize(QSize(22, 22));
    auto *mid = new QVBoxLayout; mid->addWidget(search); mid->addWidget(list, 1);
    auto *title = new QLabel; auto *formW = new QWidget; auto *form = new QFormLayout(formW); auto *out = new QLabel; out->setObjectName("out"); out->setTextFormat(Qt::PlainText); out->setWordWrap(true);
    auto *fav = btn("☆  Add to favourites", "alt"); auto *right = new QVBoxLayout; right->addWidget(title); right->addWidget(fav); right->addWidget(formW); auto *swl = new QHBoxLayout; auto *vin = new QComboBox, *vout = new QComboBox; swl->addWidget(new QLabel("What-if: vary")); swl->addWidget(vin, 1); swl->addWidget(new QLabel("watch")); swl->addWidget(vout, 1);
    sweep_ = new DataChart; sweep_->setMinimumHeight(230); sweep_->setDark(dark_); visual_ = new VisualView; visual_->setDark(dark_); auto *vis = visual_; right->addWidget(out); right->addWidget(vis); right->addLayout(swl); right->addWidget(sweep_, 1); auto *sweep = sweep_;
    h->addWidget(cats); h->addLayout(mid); h->addLayout(right, 1);
    auto edits = std::make_shared<QVector<QLineEdit *>>(); auto cur = std::make_shared<int>(-1); auto favs = std::make_shared<QStringList>(QSettings("CustCalc", "Pro").value("favs").toStringList());
    auto refill = [=] {
        list->clear(); QString q = search->text().trimmed().toLower(); const auto &c = catalog();
        for (int i = 0; i < c.size(); ++i) {
            bool m = q.isEmpty() ? (cats->currentItem() && (cats->currentItem()->text() == "★ Favourites" ? favs->contains(c[i].name) : c[i].cat == cats->currentItem()->text())) : (c[i].name.toLower().contains(q) || c[i].cat.toLower().contains(q));
            if (m) { auto *it = new QListWidgetItem(q.isEmpty() ? c[i].name : c[i].name + "   ·   " + c[i].cat); it->setIcon(catIcon(c[i].cat)); it->setData(Qt::UserRole, i); list->addItem(it); } } };
    auto calc = [=] {
        if (*cur < 0) return; const CalcDef &d = catalog()[*cur]; std::map<std::string, double> m;
        for (int k = 0; k < d.fid.size() && k < edits->size(); ++k) m[d.fid[k].toStdString()] = (*edits)[k]->text().toDouble();
        cc::Ctx c; c.vars = &m; QString t;
        for (int o = 0; o < d.olab.size(); ++o) { cc::Expr e(d.oexp[o].toStdString()); std::string er; double v = e.ok() ? e.eval(c, &er) : NAN; t += d.olab[o] + ":   " + (e.ok() && er.empty() ? QString::fromStdString(cc::fmt(v)) : QString("—")) + "\n"; }
        out->setText(t.trimmed());
        { QVector<double> vals; for (int k = 0; k < d.fid.size() && k < edits->size(); ++k) vals << (*edits)[k]->text().toDouble(); vis->setVisual(d.name, vals); }
        int fi = vin->currentIndex(), oi = vout->currentIndex();
        if (fi >= 0 && oi >= 0 && fi < d.fid.size() && oi < d.oexp.size() && fi < edits->size()) {              // what-if sweep: -50% .. +50% of the chosen input
            cc::Expr e(d.oexp[oi].toStdString()); double base = (*edits)[fi]->text().toDouble(), last = 0; QVector<double> ys; QStringList xl;
            for (int k = 0; k <= 40; ++k) { double xv = base != 0 ? base * (0.5 + k / 40.0) : -5 + k * 0.25; auto m2 = m; m2[d.fid[fi].toStdString()] = xv; cc::Ctx c2; c2.vars = &m2; std::string er;
                double v = e.ok() ? e.eval(c2, &er) : NAN; if (!std::isfinite(v)) v = last; last = v; ys << v; xl << QString::number(xv, 'g', 4); }
            sweep->setData(DataChart::Line, "What if " + d.flab[fi] + " changes (-50% to +50%)", QStringList{d.olab[oi]}, QVector<QVector<double>>{ys}, xl, QVector<double>()); } };
    auto show = [=](int i) {
        *cur = i; const CalcDef &d = catalog()[i]; fav->setText(favs->contains(d.name) ? "★  Remove from favourites" : "☆  Add to favourites"); while (form->rowCount()) form->removeRow(0); edits->clear();
        title->setText("<h3>" + d.name + "</h3><span style='color:#8d8d8d'>" + d.cat + "</span>");
        for (int k = 0; k < d.flab.size(); ++k) { auto *e = new QLineEdit(d.fdef[k]); form->addRow(d.flab[k], e); edits->append(e); connect(e, &QLineEdit::textChanged, w, calc); }
        { QSignalBlocker b1(vin), b2(vout); vin->clear(); vout->clear(); vin->addItems(d.flab); vout->addItems(d.olab); }
        calc(); };
    connect(cats, &QListWidget::currentRowChanged, w, [=] { refill(); if (list->count()) list->setCurrentRow(0); });
    connect(search, &QLineEdit::textChanged, w, [=] { refill(); if (list->count()) list->setCurrentRow(0); });
    connect(list, &QListWidget::currentItemChanged, w, [=](QListWidgetItem *it) { if (it) show(it->data(Qt::UserRole).toInt()); });
    connect(vin, QOverload<int>::of(&QComboBox::currentIndexChanged), w, [=] { calc(); }); connect(vout, QOverload<int>::of(&QComboBox::currentIndexChanged), w, [=] { calc(); });
    connect(fav, &QPushButton::clicked, w, [=] { if (*cur < 0) return; const QString n = catalog()[*cur].name; if (favs->contains(n)) favs->removeAll(n); else favs->append(n);
        QSettings("CustCalc", "Pro").setValue("favs", *favs); fav->setText(favs->contains(n) ? "★  Remove from favourites" : "☆  Add to favourites");
        if (cats->currentItem() && cats->currentItem()->text() == "★ Favourites") refill(); });
    cats->setCurrentRow(1); return w;
}
QWidget *ProWindow::miniHub() {                                       // any catalog calculator inside a dashboard card
    auto *w = new QWidget; w->setObjectName("bodyw"); auto *v = new QVBoxLayout(w); v->setContentsMargins(0, 0, 0, 0);
    auto *pick = new QComboBox; const auto &cat = catalog(); for (int i = 0; i < cat.size(); ++i) pick->addItem(cat[i].cat + " · " + cat[i].name, i);
    auto *formW = new QWidget; formW->setObjectName("bodyw"); auto *form = new QFormLayout(formW); auto *out = new QLabel; out->setObjectName("out"); out->setWordWrap(true); out->setTextFormat(Qt::PlainText);
    v->addWidget(pick); v->addWidget(formW); v->addWidget(out); v->addStretch(); auto edits = std::make_shared<QVector<QLineEdit *>>();
    auto calc = [=] { const CalcDef &d = catalog()[pick->currentData().toInt()]; std::map<std::string, double> m;
        for (int k = 0; k < d.fid.size() && k < edits->size(); ++k) m[d.fid[k].toStdString()] = (*edits)[k]->text().toDouble();
        cc::Ctx c; c.vars = &m; QString t; for (int o = 0; o < d.olab.size(); ++o) { cc::Expr e(d.oexp[o].toStdString()); std::string er; double r = e.ok() ? e.eval(c, &er) : NAN; t += d.olab[o] + ": " + (e.ok() && er.empty() ? QString::fromStdString(cc::fmt(r)) : QString("—")) + "\n"; }
        out->setText(t.trimmed()); };
    auto build = [=] { const CalcDef &d = catalog()[pick->currentData().toInt()]; while (form->rowCount()) form->removeRow(0); edits->clear();
        for (int k = 0; k < d.flab.size(); ++k) { auto *e = new QLineEdit(d.fdef[k]); form->addRow(d.flab[k], e); edits->append(e); connect(e, &QLineEdit::textChanged, w, calc); } calc(); };
    connect(pick, QOverload<int>::of(&QComboBox::currentIndexChanged), w, build); build(); return w;
}

/* ---------------- Spotlight-style search (Ctrl+K): tools, calculators, and inline maths ---------------- */
class SpotFilter : public QObject {
public:
    SpotFilter(QListWidget *l, QObject *p) : QObject(p), list_(l) {}
    bool eventFilter(QObject *o, QEvent *e) override {
        if (e->type() == QEvent::KeyPress) { int k = static_cast<QKeyEvent *>(e)->key();
            if (k == Qt::Key_Down || k == Qt::Key_Up) { list_->setCurrentRow(qBound(0, list_->currentRow() + (k == Qt::Key_Down ? 1 : -1), list_->count() - 1)); return true; } }
        return QObject::eventFilter(o, e); }
private:
    QListWidget *list_;
};
void ProWindow::openCalculator(int idx) {
    nav_->setCurrentRow(12); hubSearch_->setText(catalog()[idx].name);
    for (int i = 0; i < hubList_->count(); ++i) if (hubList_->item(i)->data(Qt::UserRole).toInt() == idx) { hubList_->setCurrentRow(i); break; }
}
void ProWindow::spotlight() {
    auto *dlg = new QDialog(this, Qt::Popup | Qt::FramelessWindowHint); dlg->setAttribute(Qt::WA_DeleteOnClose); dlg->setAttribute(Qt::WA_TranslucentBackground); dlg->resize(640, 440);
    auto *lay = new QVBoxLayout(dlg); lay->setContentsMargins(18, 18, 18, 18); auto *box = new QFrame; box->setObjectName("spot"); lay->addWidget(box); soft(box, 44, 10);
    auto *bl = new QVBoxLayout(box); bl->setContentsMargins(6, 6, 6, 10); bl->setSpacing(2);
    auto *in = new QLineEdit; in->setObjectName("spotIn"); in->setPlaceholderText("Search tools and calculators, or type maths like 15% of 240"); auto *list = new QListWidget; list->setObjectName("spotList");
    bl->addWidget(in); bl->addWidget(list, 1); in->installEventFilter(new SpotFilter(list, dlg));
    auto fill = [=] {
        list->clear(); QString q = in->text().trimmed(), ql = q.toLower();
        auto add = [&](const QString &t, const QString &data) { auto *it = new QListWidgetItem(t); it->setData(Qt::UserRole, data); list->addItem(it); };
        if (!q.isEmpty()) { QString ex = nlExpr(q); cc::Expr e(ex.toStdString()); std::string er; cc::Ctx c; c.deg = deg_; double v = e.ok() ? e.eval(c, &er) : NAN;
            if (e.ok() && er.empty() && std::isfinite(v) && ex.contains(QRegularExpression("[0-9]"))) add("=   " + QString::fromStdString(cc::fmt(v)) + "        " + q, "math:" + ex); }
        for (int i = 0; i < nav_->count(); ++i) { QString n = nav_->item(i)->data(Qt::UserRole).toString(); if (ql.isEmpty() || n.toLower().contains(ql)) add("Open   " + n, "tab:" + QString::number(i)); }
        if (QString("welcome tour guide help").contains(ql) || ql.isEmpty()) add("Show the welcome tour", "tour:0"); if (QString("keyboard shortcuts keys help").contains(ql) || ql.isEmpty()) add("Keyboard shortcuts", "tour:3"); if (QString("about version").contains(ql) || ql.isEmpty()) add(QString("About CustCalc  v") + QString(APP_VERSION), "about:0");
        if (!ql.isEmpty()) { int shown = 0; const auto &cat = catalog(); for (int i = 0; i < cat.size() && shown < 8; ++i)
            if (cat[i].name.toLower().contains(ql) || cat[i].cat.toLower().contains(ql)) { add("Calculator   " + cat[i].name + "     " + cat[i].cat, "calc:" + QString::number(i)); ++shown; } }
        if (list->count()) list->setCurrentRow(0); };
    auto go = [=] { auto *it = list->currentItem(); if (!it) return; QString d = it->data(Qt::UserRole).toString(); dlg->accept();
        if (d.startsWith("tab:")) nav_->setCurrentRow(d.mid(4).toInt()); else if (d.startsWith("calc:")) openCalculator(d.mid(5).toInt());
        else if (d.startsWith("tour:")) showTour(d.mid(5).toInt()); else if (d == "about:0") { QMessageBox box(this); box.setWindowTitle("About CustCalc"); box.setIconPixmap(QPixmap(":/resources/brand/app-tile-300.png").scaled(96, 96, Qt::KeepAspectRatio, Qt::SmoothTransformation)); box.setText(QString("<b>CustCalc %1</b><br>Open-source, offline calculator and workspace.<br>Built with Qt %2<br>MIT licence").arg(QString(APP_VERSION), QString::fromLatin1(qVersion()))); box.exec(); } else if (d.startsWith("math:")) { nav_->setCurrentRow(2); disp_->setText(d.mid(5)); evalNow(true); } };
    connect(in, &QLineEdit::textChanged, dlg, fill); connect(in, &QLineEdit::returnPressed, dlg, go); connect(list, &QListWidget::itemClicked, dlg, [=](QListWidgetItem *) { go(); });
    fill(); dlg->move(mapToGlobal(QPoint(width() / 2 - 320, 80))); dlg->show(); in->setFocus();
}

/* ---------------- Science Lab: numerical methods, chemistry, advanced statistics ---------------- */
QWidget *ProWindow::buildSciLab() {
    auto cp = newCardPage("Tap a tile to show or hide a tool. Open as many as you like; every card updates as you type.");
    auto mk = [&cp](const QString &title, const QString &ic, QStringList lab, QStringList def, std::function<QString(QStringList)> fn) { addTextCard(cp, title, ic, lab, def, fn); };
    mk("Root finder", "graph", {"f(x)", "Bracket from", "Bracket to", "Newton start"}, {"x^3 - 2x - 5", "2", "3", "2"}, [](QStringList s) {
        cc::Expr e(s[0].toStdString()); if (!e.ok()) return QString::fromStdString(e.error());
        double b = cc::root_bisect(e, s[1].toDouble(), s[2].toDouble()), n = cc::root_newton(e, s[3].toDouble());
        return QString("Bisection: <b>%1</b><br>Newton: <b>%2</b><br>f(root) = %3").arg(std::isnan(b) ? QString("no sign change in the bracket") : QString::number(b, 'g', 12), std::isnan(n) ? QString("no convergence") : QString::number(n, 'g', 12), std::isnan(n) ? QString("-") : QString::number(cc::fx(e, n), 'g', 3)); });
    mk("Limit", "calculus", {"f(x)", "x approaches"}, {"sin(x)/x", "0"}, [](QStringList s) {
        cc::Expr e(s[0].toStdString()); if (!e.ok()) return QString::fromStdString(e.error()); auto L = cc::limit_at(e, s[1].toDouble());
        return QString("From the left: %1<br>From the right: %2<br>%3").arg(L.left, 0, 'g', 8).arg(L.right, 0, 'g', 8).arg(QString(L.exists ? "<b>The limit exists</b>" : "The two sides disagree or diverge: no finite limit")); });
    mk("Interpolation (Lagrange)", "plot", {"Points  x,y; x,y; ...", "Evaluate at x"}, {"0,1; 1,3; 2,9", "3"}, [](QStringList s) {
        std::vector<double> xs, ys; for (const QString &p : s[0].split(';', Qt::SkipEmptyParts)) { auto q = p.split(',', Qt::SkipEmptyParts); if (q.size() == 2) { xs.push_back(q[0].toDouble()); ys.push_back(q[1].toDouble()); } }
        if (xs.size() < 2) return QString("Enter at least two points"); for (size_t i = 0; i < xs.size(); ++i) for (size_t j = i + 1; j < xs.size(); ++j) if (xs[i] == xs[j]) return QString("x values must all be different");
        return QString("P(%1) = <b>%2</b><br>Polynomial degree %3").arg(s[1]).arg(cc::lagrange(xs, ys, s[1].toDouble()), 0, 'g', 10).arg(int(xs.size()) - 1); });
    mk("ODE solver (RK4)", "growth", {"dy/dx = f(x, y)", "x0", "y0", "x end", "Steps"}, {"x + y", "0", "1", "1", "100"}, [](QStringList s) {
        cc::Expr f(s[0].toStdString()); if (!f.ok()) return QString::fromStdString(f.error()); int n = qBound(1, s[4].toInt(), 100000); auto pts = cc::rk4(f, s[1].toDouble(), s[2].toDouble(), s[3].toDouble(), n);
        QString t = QString("y(%1) = <b>%2</b><br><br>").arg(s[3]).arg(pts.back().second, 0, 'g', 10); int step = qMax(1, n / 6); for (int i = 0; i <= n; i += step) t += QString("x = %1 &nbsp; y = %2<br>").arg(pts[i].first, 0, 'g', 6).arg(pts[i].second, 0, 'g', 8); return t; });
    mk("Monte Carlo integral", "chart", {"f(x)", "From", "To", "Samples"}, {"x^2", "0", "1", "100000"}, [](QStringList s) {
        cc::Expr e(s[0].toStdString()); if (!e.ok()) return QString::fromStdString(e.error()); double a = s[1].toDouble(), b = s[2].toDouble(), est, se; cc::mc_integrate(e, a, b, qBound(100, s[3].toInt(), 2000000), 12345, est, se);
        int m = 2000; double h = (b - a) / m, I = cc::fx(e, a) + cc::fx(e, b); for (int i = 1; i < m; ++i) I += cc::fx(e, a + i * h) * (i % 2 ? 4 : 2); I *= h / 3;
        return QString("Monte Carlo: <b>%1</b> ± %2 (1 std error)<br>Simpson reference: %3").arg(est, 0, 'g', 8).arg(se, 0, 'g', 3).arg(I, 0, 'g', 8); });
    mk("Complex numbers", "math", {"z real", "z imaginary", "w real", "w imaginary"}, {"3", "4", "1", "-2"}, [](QStringList s) {
        std::complex<double> z(s[0].toDouble(), s[1].toDouble()), w(s[2].toDouble(), s[3].toDouble());
        auto f = [](std::complex<double> c) { return QString("%1 %2 %3i").arg(c.real(), 0, 'g', 8).arg(QString(c.imag() < 0 ? "−" : "+")).arg(std::fabs(c.imag()), 0, 'g', 8); };
        QString t = "z + w = " + f(z + w) + "<br>z × w = " + f(z * w); if (std::abs(w) > 0) t += "<br>z ÷ w = " + f(z / w);
        return t + QString("<br>|z| = %1<br>arg z = %2°<br>conjugate = %3<br>√z = %4").arg(std::abs(z), 0, 'g', 8).arg(std::arg(z) * 180 / M_PI, 0, 'g', 8).arg(f(std::conj(z)), f(std::sqrt(z))); });
    mk("Molecular weight", "chemistry", {"Formula"}, {"Ca(OH)2"}, [](QStringList s) {
        try { auto c = cc::parse_formula(s[0].trimmed().toStdString()); if (c.empty()) return QString("Enter a formula, e.g. C6H12O6"); double m = cc::molar_mass(c); QString t = QString("Molar mass: <b>%1 g/mol</b><br>").arg(m, 0, 'f', 3);
            for (const auto &p : c) t += QString("%1 × %2 &nbsp; %3 &#37;<br>").arg(QString::fromStdString(p.first)).arg(p.second).arg(cc::atomic_mass().at(p.first) * p.second / m * 100, 0, 'f', 2); return t; }
        catch (std::exception &e) { return QString::fromStdString(e.what()); } });
    mk("Equation balancer", "chemistry", {"Reaction"}, {"C3H8 + O2 -> CO2 + H2O"}, [](QStringList s) {
        QString q = s[0]; q.replace("→", "->"); auto b = cc::balance_equation(q.toStdString()); if (!b.ok) return QString::fromStdString(b.error); QString L, R;
        for (size_t i = 0; i < b.species.size(); ++i) { QString t = (b.coef[i] > 1 ? QString::number(b.coef[i]) + " " : QString()) + QString::fromStdString(b.species[i]); QString &dst = i < b.nLeft ? L : R; if (!dst.isEmpty()) dst += " + "; dst += t; }
        return "<b>" + L + " → " + R + "</b>"; });
    mk("Stoichiometry", "chemistry", {"Reaction", "Grams of each reactant"}, {"H2 + O2 -> H2O", "4 32"}, [](QStringList s) {
        QString q = s[0]; q.replace("→", "->"); auto b = cc::balance_equation(q.toStdString()); auto g = nums(s[1]); auto r = cc::stoichiometry(b, std::vector<double>(g.begin(), g.end())); if (!r.ok) return QString::fromStdString(r.error);
        QString t = QString("Limiting reagent: <b>%1</b><br>Reaction extent: %2 mol<br>").arg(QString::fromStdString(r.limiting)).arg(r.extent, 0, 'g', 6);
        for (size_t i = 0; i < r.products.size(); ++i) t += QString("Theoretical yield of %1: <b>%2 g</b><br>").arg(QString::fromStdString(r.products[i])).arg(r.productGrams[i], 0, 'g', 6); return t; });
    finishCardPage(cp, 4); return cp.page;
}

/* ---------------- Developer Tools ---------------- */
QWidget *ProWindow::buildDevTools() {
    auto cp = newCardPage("Handy utilities for developers. Tap a tile to show or hide a tool.");
    auto mk = [&cp](const QString &title, const QString &ic, QStringList lab, QStringList def, std::function<QString(QStringList)> fn) { addTextCard(cp, title, ic, lab, def, fn); };
    mk("Regex tester", "dev", {"Pattern", "Text"}, {"(\\w+)@(\\w+)\\.com", "ann@site.com, bob@mail.com"}, [](QStringList s) {
        QRegularExpression re(s[0]); if (!re.isValid()) return QString("Invalid pattern: ") + re.errorString().toHtmlEscaped();
        auto it = re.globalMatch(s[1]); QString t; int n = 0;
        while (it.hasNext() && n < 50) { auto m = it.next(); ++n; t += QString("#%1  <b>%2</b>").arg(n).arg(m.captured(0).toHtmlEscaped()); for (int g = 1; g <= m.lastCapturedIndex(); ++g) t += QString("  [%1] %2").arg(g).arg(m.captured(g).toHtmlEscaped()); t += "<br>"; }
        return n ? QString("%1 match(es)<br>").arg(n) + t : QString("No matches"); });
    mk("Encode / decode", "dev", {"Text"}, {"hello world"}, [](QStringList s) {
        QByteArray b = s[0].toUtf8(); QByteArray dec = QByteArray::fromBase64(b);
        QString t = "Base64: <b>" + QString::fromLatin1(b.toBase64()) + "</b><br>Hex: " + QString::fromLatin1(b.toHex(' ')) + "<br>URL: " + QString::fromLatin1(QUrl::toPercentEncoding(s[0]));
        if (!dec.isEmpty() && s[0].size() % 4 == 0) t += "<br>If this is Base64 it decodes to: " + QString::fromUtf8(dec).toHtmlEscaped(); return t; });
    mk("Checksums", "lock", {"Text"}, {"123456789"}, [](QStringList s) {
        std::string u = s[0].toUtf8().toStdString(); auto two = [](QString h) { return h.left(32) + "<br>" + h.mid(32); };
        return QString("CRC-32: <b>%1</b><br>Adler-32: %2<br>MD5: %3<br>SHA-256:<br>%4<br>Length: %5 bytes").arg(cc::crc32(u), 8, 16, QChar('0')).arg(cc::adler32(u), 8, 16, QChar('0'))
            .arg(QString::fromLatin1(QCryptographicHash::hash(s[0].toUtf8(), QCryptographicHash::Md5).toHex()), two(QString::fromLatin1(QCryptographicHash::hash(s[0].toUtf8(), QCryptographicHash::Sha256).toHex()))).arg(int(u.size())); });
    mk("Unix timestamp / date", "clock", {"Unix seconds (blank = now)", "Date  YYYY-MM-DD"}, {"", "2026-12-10"}, [](QStringList s) {
        qint64 ts = s[0].trimmed().isEmpty() ? QDateTime::currentSecsSinceEpoch() : s[0].toLongLong(); QDateTime u = QDateTime::fromSecsSinceEpoch(ts, Qt::UTC);
        QString t = QString("Timestamp %1<br>UTC: <b>%2</b><br>Local: %3").arg(ts).arg(u.toString("yyyy-MM-dd HH:mm:ss")).arg(u.toLocalTime().toString("yyyy-MM-dd HH:mm:ss"));
        QDate d = QDate::fromString(s[1].trimmed(), "yyyy-MM-dd");
        if (d.isValid()) t += QString("<br><br>%1 is a <b>%2</b>, day %3 of the year<br>Unix time at 00:00 UTC: %4<br>Days from today: %5").arg(d.toString("yyyy-MM-dd"), d.toString("dddd")).arg(d.dayOfYear()).arg(QDateTime(d, QTime(0, 0), Qt::UTC).toSecsSinceEpoch()).arg(QDate::currentDate().daysTo(d));
        return t; });
    mk("Colour converter", "dev", {"Hex colour"}, {"#ff8000"}, [](QStringList s) {
        QColor c(s[0].trimmed()); if (!c.isValid()) return QString("Enter a colour such as #ff8000"); double h, sa, l; cc::rgb_to_hsl(c.red(), c.green(), c.blue(), h, sa, l);
        return QString("<span style='background:%1'>&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;</span> <b>%1</b><br>RGB: %2, %3, %4<br>HSL: %5°, %6&#37;, %7&#37;<br>HSV: %8°, %9&#37;, %10&#37;").arg(c.name()).arg(c.red()).arg(c.green()).arg(c.blue())
            .arg(h, 0, 'f', 1).arg(sa * 100, 0, 'f', 1).arg(l * 100, 0, 'f', 1).arg(c.hsvHue()).arg(c.hsvSaturation() * 100 / 255).arg(c.value() * 100 / 255); });
    mk("chmod calculator", "dev", {"Octal (for example 755)", "or symbolic (rwxr-xr-x)"}, {"755", ""}, [](QStringList s) {
        QString sym = s[1].trimmed(); int oct = -1; if (!sym.isEmpty()) oct = cc::chmod_octal(sym.toStdString()); else { bool ok = false; int v = s[0].trimmed().toInt(&ok, 8); if (ok && v >= 0 && v <= 0777) oct = v; }
        if (oct < 0) return QString("Enter an octal mode like 755, or nine symbols like rwxr-xr-x");
        return QString("Octal: <b>%1</b><br>Symbolic: <b>%2</b><br>Command: chmod %1 file").arg(oct, 3, 8, QChar('0')).arg(QString::fromStdString(cc::chmod_symbolic(oct))); });
    mk("Text to binary / ASCII", "dev", {"Text"}, {"Hi!"}, [](QStringList s) {
        QByteArray b = s[0].toUtf8().left(24); QString bin, hex, dec; for (char ch : b) { uchar c = uchar(ch); bin += QString::number(c, 2).rightJustified(8, '0') + " "; hex += QString::number(c, 16).rightJustified(2, '0') + " "; dec += QString::number(c) + " "; }
        return QString("Binary: %1<br>Hex: %2<br>Decimal: %3").arg(bin, hex, dec); });
    finishCardPage(cp, 4); return cp.page;
}

/* ---------------- Cloud & Backup: backup file, sync folder, WebDAV (all optional, nothing is sent unless you press a button) ---------------- */
QByteArray ProWindow::backupJson() {
    QSettings s("CustCalc", "Pro"); QJsonObject root{{"format", "custcalc-backup"}, {"version", 1}, {"savedAt", double(QDateTime::currentSecsSinceEpoch())}};
    QJsonObject st{{"history", QJsonArray::fromStringList(s.value("history").toStringList())}, {"favs", QJsonArray::fromStringList(s.value("favs").toStringList())}, {"dash", QJsonArray::fromStringList(dashKinds_)}, {"accent", accentIdx_}, {"appearance", appearance_}};
    root["settings"] = st; saveProject(); QJsonObject pj; QDir d(projectDir());
    for (const QString &f : d.entryList({"*.json"}, QDir::Files)) { QFile file(d.filePath(f)); if (file.open(QIODevice::ReadOnly)) pj[QFileInfo(f).baseName()] = QJsonDocument::fromJson(file.readAll()).object(); }
    root["projects"] = pj; return QJsonDocument(root).toJson(QJsonDocument::Indented);
}
QString ProWindow::restoreBackup(const QByteArray &data) {
    QJsonObject root = QJsonDocument::fromJson(data).object(); if (root["format"].toString() != "custcalc-backup") return "That file is not a CustCalc backup";
    if (root["version"].toInt() > 1) return "This backup was made by a newer version of CustCalc";
    QSettings s("CustCalc", "Pro"); QJsonObject st = root["settings"].toObject();
    auto toStd = [](const QStringList &l) { std::vector<std::string> v; for (const QString &x : l) v.push_back(x.toStdString()); return v; };
    auto fromJson = [](const QJsonArray &a) { QStringList l; for (const auto &x : a) l << x.toString(); return l; };
    auto mergedH = cc::merge_lists(toStd(s.value("history").toStringList()), toStd(fromJson(st["history"].toArray())), 50); QStringList h; for (const auto &x : mergedH) h << QString::fromStdString(x); s.setValue("history", h);
    hist_->clear(); hist_->addItems(h);
    auto mergedF = cc::merge_lists(toStd(s.value("favs").toStringList()), toStd(fromJson(st["favs"].toArray())), 500); QStringList f; for (const auto &x : mergedF) f << QString::fromStdString(x); s.setValue("favs", f);
    QStringList dash = fromJson(st["dash"].toArray()); if (!dash.isEmpty()) { for (auto *c : dashCards_) { c->hide(); c->deleteLater(); } dashCards_.clear(); dashKinds_.clear(); for (const QString &k : dash) addDashWidget(k); }
    int np = 0; QJsonObject pj = root["projects"].toObject(); QDir d(projectDir());
    for (auto it = pj.begin(); it != pj.end(); ++it) {
        QString name = QString::fromStdString(cc::sanitize_name(it.key().toStdString())); if (name.isEmpty()) continue;             // file names from a backup are never trusted
        QFile file(d.filePath(name + ".json")); if (file.open(QIODevice::WriteOnly)) { file.write(QJsonDocument(it.value().toObject()).toJson(QJsonDocument::Compact)); ++np; if (proj_->findText(name) < 0) proj_->addItem(name); } }
    return QString("Restored: %1 history entries, %2 favourites, %3 projects").arg(h.size()).arg(f.size()).arg(np);
}
QString ProWindow::syncFolder() {
    QSettings s("CustCalc", "Pro"); QString dir = s.value("cloudFolder").toString(); if (dir.isEmpty() || !QDir(dir).exists()) return "Choose an existing sync folder first";
    QString mainFile = QDir(dir).filePath("custcalc-backup.json"), msg; qint64 last = s.value("lastSync", 0).toLongLong(); QFile in(mainFile);
    if (in.exists() && in.open(QIODevice::ReadOnly)) { QByteArray data = in.readAll(); in.close(); qint64 remote = qint64(QJsonDocument::fromJson(data).object()["savedAt"].toDouble()); if (remote > last) msg = "Newer data found in the folder. " + restoreBackup(data) + "\n"; }
    QByteArray out = backupJson(); QFile f(mainFile); if (!f.open(QIODevice::WriteOnly)) return msg + "Could not write to the sync folder"; f.write(out); f.close();
    QFile copy(QDir(dir).filePath("custcalc-backup-" + QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss") + ".json")); if (copy.open(QIODevice::WriteOnly)) { copy.write(out); copy.close(); }
    QStringList old = QDir(dir).entryList({"custcalc-backup-*.json"}, QDir::Files, QDir::Name); while (old.size() > 5) QFile::remove(QDir(dir).filePath(old.takeFirst()));     // keep the 5 newest copies
    s.setValue("lastSync", double(QDateTime::currentSecsSinceEpoch())); return msg + "Synced at " + QDateTime::currentDateTime().toString("HH:mm:ss");
}
void ProWindow::closeEvent(QCloseEvent *e) {
    if (!closing_) {                                                                    // save, fade out, then really close
        closing_ = true; e->ignore(); QSettings s("CustCalc", "Pro"); s.setValue("geo", isMax_ ? normalGeo_ : geometry()); s.setValue("lastTab", nav_->currentRow()); saveProject(); if (s.value("cloudAuto", false).toBool()) syncFolder();
        fadeTo(0, 200, [this] { close(); }); return; }
    QMainWindow::closeEvent(e);
}
void ProWindow::fadeTo(double to, int ms, std::function<void()> done) {
    auto *an = new QPropertyAnimation(this, "windowOpacity", this); an->setDuration(ms); an->setStartValue(windowOpacity()); an->setEndValue(to); an->setEasingCurve(QEasingCurve::OutCubic);
    if (done) connect(an, &QPropertyAnimation::finished, this, [done] { done(); }); an->start(QAbstractAnimation::DeleteWhenStopped);
}
void ProWindow::showEvent(QShowEvent *e) {
    QMainWindow::showEvent(e); if (shown_) return; shown_ = true; fadeTo(1, 380);
    QTimer::singleShot(1500, this, [this] { if (windowOpacity() < 1) setWindowOpacity(1); });       // safety net: never leave the window invisible
}
void ProWindow::changeEvent(QEvent *e) {
    QMainWindow::changeEvent(e); if (e->type() == QEvent::WindowStateChange && wasMin_ && !(windowState() & Qt::WindowMinimized)) { wasMin_ = false; fadeTo(1, 240); }
}
void ProWindow::toggleMax() {
    QRect avail = screen() ? screen()->availableGeometry() : QRect(0, 0, 1280, 800); QRect target;
    if (!isMax_) { normalGeo_ = geometry(); target = avail; } else target = normalGeo_.isValid() ? normalGeo_ : QRect(avail.center() - QPoint(640, 410), QSize(1280, 820));
    isMax_ = !isMax_; const QString ic = isMax_ ? "win-restore" : "win-max"; for (auto &pr : iconBtns_) if (pr.first == winMax_) pr.second = ic; winMax_->setIcon(icon(ic)); winMax_->setToolTip(isMax_ ? "Restore" : "Maximise");
    const QPixmap snap = grab();                                   // picture of the window at its old size
    setGeometry(target);                                           // a single relayout instead of one per animation frame
    QPixmap scaled = snap.scaled(size() * snap.devicePixelRatio(), Qt::IgnoreAspectRatio, Qt::FastTransformation); scaled.setDevicePixelRatio(snap.devicePixelRatio());
    auto *ov = new QLabel(this); ov->setAttribute(Qt::WA_TransparentForMouseEvents); ov->setPixmap(scaled); ov->setGeometry(rect()); ov->raise(); ov->show();
    auto *ef = new QGraphicsOpacityEffect(ov); ov->setGraphicsEffect(ef);
    auto *an = new QPropertyAnimation(ef, "opacity", ov); an->setDuration(230); an->setStartValue(1.0); an->setEndValue(0.0); an->setEasingCurve(QEasingCurve::OutCubic);
    connect(an, &QPropertyAnimation::finished, ov, &QLabel::deleteLater); an->start(QAbstractAnimation::DeleteWhenStopped);
}
bool ProWindow::eventFilter(QObject *o, QEvent *e) {                                        // drag the title bar, resize from the edges, double-click to maximise
    const auto t = e->type();
    if (t == QEvent::Leave && o == this && edgeCursor_) { QGuiApplication::restoreOverrideCursor(); edgeCursor_ = false; }
    if ((t == QEvent::MouseButtonPress || t == QEvent::MouseButtonDblClick || t == QEvent::MouseMove) && o->isWidgetType()) {
        auto *w = static_cast<QWidget *>(o); if (w->window() != this) return QMainWindow::eventFilter(o, e);
        auto *me = static_cast<QMouseEvent *>(e);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        const QPoint gp = me->globalPosition().toPoint();
#else
        const QPoint gp = me->globalPos();
#endif
        const QPoint p = mapFromGlobal(gp); const int m = 5; Qt::Edges ed;
        if (!isMax_) { if (p.x() < m) ed |= Qt::LeftEdge; if (p.x() > width() - m) ed |= Qt::RightEdge; if (p.y() < m) ed |= Qt::TopEdge; if (p.y() > height() - m) ed |= Qt::BottomEdge; }
        auto has = [&](Qt::Edges q) { return (ed & q) != Qt::Edges(); }; const bool onEdge = ed != Qt::Edges();
        const bool onTitle = titleBar_ && (o == titleBar_ || (qobject_cast<QLabel *>(o) && titleBar_->isAncestorOf(w)));
        if (t == QEvent::MouseMove) {
            Qt::CursorShape cs = Qt::ArrowCursor;
            if ((has(Qt::LeftEdge) && has(Qt::TopEdge)) || (has(Qt::RightEdge) && has(Qt::BottomEdge))) cs = Qt::SizeFDiagCursor; else if ((has(Qt::RightEdge) && has(Qt::TopEdge)) || (has(Qt::LeftEdge) && has(Qt::BottomEdge))) cs = Qt::SizeBDiagCursor;
            else if (has(Qt::LeftEdge) || has(Qt::RightEdge)) cs = Qt::SizeHorCursor; else if (has(Qt::TopEdge) || has(Qt::BottomEdge)) cs = Qt::SizeVerCursor;
            if (onEdge) { if (!edgeCursor_) { QGuiApplication::setOverrideCursor(cs); edgeCursor_ = true; } else QGuiApplication::changeOverrideCursor(cs); } else if (edgeCursor_) { QGuiApplication::restoreOverrideCursor(); edgeCursor_ = false; }
            return false; }
        if (me->button() == Qt::LeftButton) {
            if (t == QEvent::MouseButtonPress) {
                if (onEdge && windowHandle()) { windowHandle()->startSystemResize(ed); return true; }
                if (onTitle && !isMax_ && windowHandle()) { windowHandle()->startSystemMove(); return true; } }
            else if (onTitle) { toggleMax(); return true; } }
    }
    return QMainWindow::eventFilter(o, e);
}
QWidget *ProWindow::buildCloud() {
    auto *w = new QWidget; auto *v = new QVBoxLayout(w); v->setContentsMargins(16, 16, 16, 16); v->setSpacing(12);
    auto *hint = new QLabel("Your data stays on this device. Nothing is uploaded unless you press a button here, and there is no account to create."); hint->setObjectName("sub"); hint->setWordWrap(true);
    auto *status = new QLabel("Ready."); status->setObjectName("out"); status->setWordWrap(true); status->setTextFormat(Qt::PlainText);
    auto *grid = new QGridLayout; grid->setSpacing(14); grid->setAlignment(Qt::AlignTop); v->addWidget(hint); v->addLayout(grid); v->addWidget(status); v->addStretch();
    QVector<QWidget *> cards;
    auto mkCard = [&](const QString &title, const QString &ic) { auto *card = new QFrame; card->setObjectName("card"); auto *col = new QVBoxLayout(card); col->setContentsMargins(16, 14, 16, 16); col->setSpacing(8); col->addWidget(heading(title, ic)); cards << card; return col; };
    auto note = [](const QString &t) { auto *l = new QLabel(t); l->setWordWrap(true); l->setObjectName("sub"); return l; };
    {   auto *col = mkCard("Backup file", "save"); auto *ex = btn("Save backup…"), *im = btn("Restore backup…", "alt");
        col->addWidget(note("Saves your history, favourites, dashboard layout and projects into one file. Restoring merges it with what is on this computer.")); col->addWidget(ex); col->addWidget(im); col->addStretch();
        connect(ex, &QPushButton::clicked, this, [=] { QString f = QFileDialog::getSaveFileName(this, "Save backup", "custcalc-backup.json", "Backup (*.json)"); if (f.isEmpty()) return;
            QFile file(f); if (file.open(QIODevice::WriteOnly)) { file.write(backupJson()); status->setText("Backup saved to " + f); } else status->setText("Could not write that file"); });
        connect(im, &QPushButton::clicked, this, [=] { QString f = QFileDialog::getOpenFileName(this, "Restore backup", QString(), "Backup (*.json)"); if (f.isEmpty()) return; QFile file(f); if (!file.open(QIODevice::ReadOnly)) { status->setText("Could not read that file"); return; } status->setText(restoreBackup(file.readAll())); }); }
    {   auto *col = mkCard("Sync folder", "cloud"); QSettings s("CustCalc", "Pro"); auto *path = new QLineEdit(s.value("cloudFolder").toString()); path->setPlaceholderText("A folder your cloud app already syncs"); path->setReadOnly(true);
        auto *pick = btn("Choose folder…", "alt"), *now = btn("Sync now"); auto *autoCb = new QCheckBox("Sync every 5 minutes and when closing"); autoCb->setChecked(s.value("cloudAuto", false).toBool());
        col->addWidget(note("Works with Dropbox, OneDrive, iCloud Drive, Google Drive and similar: pick a folder they sync, and CustCalc keeps a backup there (5 newest copies) and merges newer data from your other computers.")); col->addWidget(path); col->addWidget(pick); col->addWidget(now); col->addWidget(autoCb); col->addStretch();
        syncTimer_ = new QTimer(this); syncTimer_->setInterval(5 * 60 * 1000); connect(syncTimer_, &QTimer::timeout, this, [=] { status->setText(syncFolder()); }); if (autoCb->isChecked()) syncTimer_->start();
        connect(pick, &QPushButton::clicked, this, [=] { QString d = QFileDialog::getExistingDirectory(this, "Choose the sync folder", path->text()); if (d.isEmpty()) return; path->setText(d); QSettings("CustCalc", "Pro").setValue("cloudFolder", d); });
        connect(now, &QPushButton::clicked, this, [=] { status->setText(syncFolder()); });
        connect(autoCb, &QCheckBox::toggled, this, [=](bool on) { QSettings("CustCalc", "Pro").setValue("cloudAuto", on); if (on) syncTimer_->start(); else syncTimer_->stop(); }); }
    {   auto *col = mkCard("WebDAV server", "cloud"); auto *url = new QLineEdit; url->setPlaceholderText("https://cloud.example.com/remote.php/dav/files/you/"); auto *user = new QLineEdit; user->setPlaceholderText("User name");
        auto *pass = new QLineEdit; pass->setEchoMode(QLineEdit::Password); pass->setPlaceholderText("Password or app password (kept in memory only)"); auto *up = btn("Upload backup"), *down = btn("Download and merge", "alt");
        col->addWidget(note("For Nextcloud, ownCloud or any WebDAV server. Use https:// so your password and data are encrypted in transit.")); col->addWidget(url); col->addWidget(user); col->addWidget(pass); col->addWidget(up); col->addWidget(down); col->addStretch();
        auto nam = new QNetworkAccessManager(this);
        auto make = [=](bool &ok) { QString u = url->text().trimmed(); ok = u.startsWith("https://") || u.startsWith("http://"); if (u.endsWith('/')) u += "custcalc-backup.json"; QNetworkRequest rq{QUrl(u)};
            rq.setRawHeader("Authorization", "Basic " + QString(user->text() + ":" + pass->text()).toUtf8().toBase64()); rq.setTransferTimeout(15000); return rq; };
        auto done = [=](QNetworkReply *rep, bool isDownload) { int code = rep->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            if (rep->error() == QNetworkReply::NoError && code >= 200 && code < 300) status->setText(isDownload ? restoreBackup(rep->readAll()) : QString("Uploaded (HTTP %1)").arg(code));
            else status->setText(QString("Server problem: %1 (HTTP %2)").arg(rep->errorString()).arg(code)); rep->deleteLater(); };
        connect(up, &QPushButton::clicked, this, [=] { bool ok; auto rq = make(ok); if (!ok) { status->setText("Enter a server address starting with https://"); return; } if (url->text().trimmed().startsWith("http://")) status->setText("Warning: http:// is not encrypted. Sending anyway…");
            rq.setHeader(QNetworkRequest::ContentTypeHeader, "application/json"); auto *rep = nam->put(rq, backupJson()); connect(rep, &QNetworkReply::finished, this, [=] { done(rep, false); }); });
        connect(down, &QPushButton::clicked, this, [=] { bool ok; auto rq = make(ok); if (!ok) { status->setText("Enter a server address starting with https://"); return; } auto *rep = nam->get(rq); connect(rep, &QNetworkReply::finished, this, [=] { done(rep, true); }); }); }
    onWidth(w, [=](int ww) { reflow(grid, cards, qBound(1, ww / 420, 3)); }); reflow(grid, cards, 2);
    return w;
}

/* ---------------- Welcome tour and keyboard shortcuts ---------------- */
void ProWindow::showTour(int start) {
    static const QStringList pages = {
        "<h2>Welcome to CustCalc</h2><p>One offline workspace for calculating, graphing, statistics, science, finance and data.</p><p>Everything runs on your computer. Nothing is uploaded unless you use <b>Cloud &amp; Backup</b>.</p>",
        "<h2>Find anything fast</h2><p>Press <b>Ctrl+K</b> to search every tool and 200+ calculators. You can also type maths in plain words, such as <i>15% of 240</i>, and press Enter.</p>",
        "<h2>Make it yours</h2><ul><li>Choose an accent colour and a Light, Dark or System look in the top bar</li><li>Pin calculators, graphs and notes on <b>My Dashboard</b></li><li>Star your favourite calculators in the <b>Calculator Hub</b></li><li>Back up or sync from <b>Cloud &amp; Backup</b></li></ul>",
        "<h2>Keyboard shortcuts</h2><table cellpadding=5><tr><td><b>Ctrl+K</b></td><td>Search and command palette</td></tr><tr><td><b>Ctrl+1 to 9</b></td><td>Jump to a tab</td></tr><tr><td><b>Enter</b></td><td>Calculate, or plot a graph</td></tr><tr><td><b>F1</b></td><td>Open this guide</td></tr></table>"};
    QDialog dlg(this); dlg.setWindowTitle("Welcome"); dlg.setMinimumSize(520, 340); auto *lay = new QVBoxLayout(&dlg); auto *body = new QLabel; body->setWordWrap(true); body->setTextFormat(Qt::RichText); body->setAlignment(Qt::AlignTop | Qt::AlignLeft); lay->addWidget(body, 1);
    auto *dots = new QLabel; dots->setObjectName("sub"); auto *row = new QHBoxLayout; auto *back = btn("Back", "ghost"), *next = btn("Next"); row->addWidget(dots, 1); row->addWidget(back); row->addWidget(next); lay->addLayout(row);
    int idx = qBound(0, start, int(pages.size()) - 1), last = int(pages.size()) - 1;
    auto show = [&] { body->setText(pages[idx]); back->setEnabled(idx > 0); next->setText(idx == last ? "Done" : "Next"); dots->setText(QString("%1 / %2").arg(idx + 1).arg(last + 1)); };
    connect(back, &QPushButton::clicked, &dlg, [&] { --idx; show(); }); connect(next, &QPushButton::clicked, &dlg, [&] { if (idx == last) dlg.accept(); else { ++idx; show(); } });
    show(); dlg.exec(); QSettings("CustCalc", "Pro").setValue("tourDone", true);
}

/* ---------------- PDF report ---------------- */
void ProWindow::exportPdf() {
    QString f = QFileDialog::getSaveFileName(this, "Export PDF report", "CustCalc-report.pdf", "PDF (*.pdf)"); if (f.isEmpty()) return;
    auto img = [](const QPixmap &pm) { QByteArray b; QBuffer buf(&b); buf.open(QIODevice::WriteOnly); pm.save(&buf, "PNG"); return QString("<p><img width='620' src='data:image/png;base64,%1'/></p>").arg(QString::fromLatin1(b.toBase64())); };
    auto esc = [](const QString &t) { return t.toHtmlEscaped().replace("\n", "<br>"); };
    QString h = "<h1 style='color:#0f62fe'>CustCalc report</h1><p>" + QDateTime::currentDateTime().toString() + "</p>";
    if (!steps_->toPlainText().isEmpty()) h += "<h2>Latest calculation</h2><p><b>" + esc(disp_->text()) + "</b></p><p>" + esc(steps_->toPlainText()) + "</p>";
    if (hist_->count()) { h += "<h2>History</h2><ul>"; for (int i = 0; i < qMin(50, hist_->count()); ++i) h += "<li>" + esc(hist_->item(i)->text()) + "</li>"; h += "</ul>"; }
    if (statsOut_ && !statsOut_->text().isEmpty()) h += "<h2>Statistics</h2><p>" + esc(statsOut_->text()) + "</p>" + img(chart_->grab());
    h += "<h2>Graph</h2>" + img(g2_->grab());
    if (!notes_->toPlainText().isEmpty()) h += "<h2>Notes</h2><p>" + esc(notes_->toPlainText()) + "</p>";
    if (dchart_) h += "<h2>Data chart</h2>" + img(dchart_->grab());
    h += "<h2>Whiteboard</h2>" + img(board_->grab());
    QTextDocument d; d.setHtml(h); QPdfWriter pdf(f); pdf.setPageSize(QPageSize(QPageSize::A4)); pdf.setPageMargins(QMarginsF(15, 15, 15, 15), QPageLayout::Millimeter); d.print(&pdf);
    QMessageBox::information(this, "PDF report", "Saved to:\n" + f);
}

/* ---------------- Finance ---------------- */
QWidget *ProWindow::buildFinance() {
    auto *w = new QWidget; auto *v = new QVBoxLayout(w); v->setContentsMargins(16, 16, 16, 16); v->setSpacing(12);
    auto *hint = new QLabel("Click the tiles to show or hide calculators. You can open several at the same time."); hint->setObjectName("sub");
    auto *chipGrid = new QGridLayout; chipGrid->setSpacing(8); auto *grid = new QGridLayout; grid->setSpacing(14); grid->setAlignment(Qt::AlignTop);
    v->addWidget(hint); v->addLayout(chipGrid); v->addLayout(grid); v->addStretch();
    auto cards = std::make_shared<QVector<QWidget *>>(), chips = std::make_shared<QVector<QWidget *>>();
    auto addChip = [=](const QString &title, const QString &ic, QWidget *card) {
        auto *chip = btn(title, "alt"); chip->setCheckable(true); chip->setIcon(appIcon(ic, iconColor(ic), 22)); chip->setIconSize(QSize(22, 22)); chips->append(chip); cards->append(card); };
    auto mkCard = [=](const QString &title, const QString &ic, QStringList lab, QStringList def, std::function<QString(QStringList)> fn) {
        auto *card = new QFrame; card->setObjectName("card"); auto *col = new QVBoxLayout(card); col->setContentsMargins(16, 14, 16, 16); col->addWidget(heading(title, ic));
        auto *form = new QFormLayout; col->addLayout(form); auto *out = new QLabel; out->setObjectName("out"); out->setTextFormat(Qt::RichText); out->setWordWrap(true); col->addWidget(out); col->addStretch();
        auto *es = new QVector<QLineEdit *>; for (int i = 0; i < lab.size(); ++i) { auto *e = new QLineEdit(def[i]); form->addRow(lab[i], e); es->append(e); }
        auto upd = [=] { QStringList l; for (auto *e : *es) l << e->text(); out->setText(fn(l)); }; for (auto *e : *es) connect(e, &QLineEdit::textChanged, this, upd); upd();
        addChip(title, ic, card); };
    mkCard("Loan / EMI", "loan", {"Principal", "Rate % p.a.", "Years"}, {"1000000", "8.5", "20"}, [](QStringList s) {
        double P = s[0].toDouble(), r = s[1].toDouble() / 1200, n = s[2].toDouble() * 12, emi = r ? P * r * std::pow(1 + r, n) / (std::pow(1 + r, n) - 1) : P / n;
        return QString("EMI: <b>%1</b> / month<br>Total paid: %2<br>Total interest: %3").arg(money(emi), money(emi * n), money(emi * n - P)); });
    {   auto *card = new QFrame; card->setObjectName("card"); auto *col = new QVBoxLayout(card); col->setContentsMargins(16, 14, 16, 16); col->addWidget(heading("Amortization schedule", "schedule")); auto *form = new QFormLayout;
        auto *ap = new QLineEdit("1000000"), *ar = new QLineEdit("8.5"), *ay = new QLineEdit("20"); form->addRow("Loan amount", ap); form->addRow("Rate % p.a.", ar); form->addRow("Years", ay); col->addLayout(form);
        auto *pie = new DataChart; pie->setMinimumHeight(190); pie->setDark(dark_); amortPie_ = pie;
        auto *tbl = new QTableWidget(0, 4); tbl->setHorizontalHeaderLabels({"Year", "Principal paid", "Interest paid", "Balance"}); tbl->horizontalHeader()->setStretchLastSection(true); tbl->setEditTriggers(QAbstractItemView::NoEditTriggers); tbl->setMinimumHeight(190);
        col->addWidget(pie); col->addWidget(tbl, 1);
        auto up = [=] { double P = ap->text().toDouble(), r = ar->text().toDouble() / 1200; int n = int(ay->text().toDouble() * 12); if (P <= 0 || n <= 0 || n > 600) return;
            double emi = r ? P * r * std::pow(1 + r, n) / (std::pow(1 + r, n) - 1) : P / n, bal = P, ti = 0, yp = 0, yi = 0; tbl->setRowCount(0);
            for (int m = 1; m <= n; ++m) { double in = bal * r, pr = emi - in; bal -= pr; yp += pr; yi += in; ti += in;
                if (m % 12 == 0 || m == n) { int row = tbl->rowCount(); tbl->insertRow(row); const QString cells[4] = {QString::number((m + 11) / 12), money(yp), money(yi), money(qMax(0.0, bal))};
                    for (int c = 0; c < 4; ++c) tbl->setItem(row, c, new QTableWidgetItem(cells[c])); yp = yi = 0; } }
            pie->setData(DataChart::Pie, "Where your payments go", QStringList{"Loan"}, QVector<QVector<double>>{{P, ti}}, QStringList{"Principal", "Interest"}, QVector<double>()); };
        for (auto *e : {ap, ar, ay}) connect(e, &QLineEdit::textChanged, this, up); up(); addChip("Amortization schedule", "schedule", card); }
    mkCard("Compound interest + SIP", "growth", {"Initial", "Monthly add", "Rate % p.a.", "Years", "Compounds / yr"}, {"10000", "500", "10", "15", "12"}, [](QStringList s) {
        double i = s[2].toDouble() / 100 / s[4].toDouble(), bal = s[0].toDouble(), q = s[4].toDouble(); int m = int(s[3].toDouble() * 12);
        for (int k = 0; k < m; ++k) bal = bal * std::pow(1 + i, q / 12) + s[1].toDouble();
        double put = s[0].toDouble() + s[1].toDouble() * m; return QString("Future value: <b>%1</b><br>Invested: %2<br>Growth: %3").arg(money(bal), money(put), money(bal - put)); });
    mkCard("Tax / GST", "tax", {"Amount", "Tax %"}, {"5000", "18"}, [](QStringList s) {
        double a = s[0].toDouble(), t = s[1].toDouble() / 100; return QString("Tax: <b>%1</b><br>Total with tax: %2<br>If tax-inclusive: %3 + %4 tax").arg(money(a * t), money(a * (1 + t)), money(a / (1 + t)), money(a - a / (1 + t))); });
    mkCard("NPV & IRR", "npv", {"Discount rate %", "Cash flows (first is the investment)"}, {"10", "-1000, 300, 400, 500, 300"}, [](QStringList s) {
        QVector<double> cf; for (const QString &p : s[1].split(',', Qt::SkipEmptyParts)) cf << p.toDouble(); if (cf.size() < 2) return QString("Enter at least two cash flows");
        auto npv = [&](double r) { double t = 0; for (int k = 0; k < cf.size(); ++k) t += cf[k] / std::pow(1 + r, k); return t; };
        double lo = -0.99, hi = 10; QString irr = "no IRR found (cash flows need both signs)";
        if (npv(lo) * npv(hi) < 0) { for (int it = 0; it < 200; ++it) { double mid = (lo + hi) / 2; if (npv(lo) * npv(mid) <= 0) hi = mid; else lo = mid; } irr = QString::number((lo + hi) / 2 * 100, 'f', 3) + " %"; }
        return QString("NPV at %1%: <b>%2</b><br>IRR: %3").arg(s[0]).arg(money(npv(s[0].toDouble() / 100))).arg(irr); });
    mkCard("Inflation & purchasing power", "infl", {"Amount today", "Inflation % p.a.", "Years"}, {"100000", "6", "10"}, [](QStringList s) {
        double a = s[0].toDouble(), r = s[1].toDouble() / 100, y = s[2].toDouble(); return QString("Same goods will cost: <b>%1</b><br>Your money will only buy: %2 worth of today's goods").arg(money(a * std::pow(1 + r, y)), money(a / std::pow(1 + r, y))); });
    mkCard("Savings goal", "goal", {"Goal amount", "Years", "Return % p.a."}, {"500000", "5", "7"}, [](QStringList s) {
        double G = s[0].toDouble(), y = s[1].toDouble(), r = s[2].toDouble() / 1200, n = y * 12; if (n <= 0) return QString("Years must be above 0");
        double m = r ? G * r / ((std::pow(1 + r, n) - 1) * (1 + r)) : G / n; return QString("Save <b>%1</b> every month<br>You deposit %2 and earn %3").arg(money(m), money(m * n), money(G - m * n)); });
    mkCard("Loan comparison", "compare", {"Principal", "Years", "Rate A % p.a.", "Rate B % p.a."}, {"1000000", "20", "8.5", "7.9"}, [](QStringList s) {
        double P = s[0].toDouble(), n = s[1].toDouble() * 12; auto emi = [&](double rate) { double r = rate / 1200; return r ? P * r * std::pow(1 + r, n) / (std::pow(1 + r, n) - 1) : P / n; };
        double a = emi(s[2].toDouble()), b = emi(s[3].toDouble()); return QString("EMI A: %1 / month<br>EMI B: %2 / month<br>Choosing the cheaper one saves <b>%3</b> in total interest").arg(money(a), money(b), money(std::fabs(a - b) * n)); });
    mkCard("Break-even", "chart", {"Fixed costs", "Price per unit", "Variable cost per unit"}, {"50000", "250", "150"}, [](QStringList s) {
        double F = s[0].toDouble(), p = s[1].toDouble(), v = s[2].toDouble(); if (p <= v) return QString("Price must be higher than the variable cost");
        return QString("Break-even: <b>%1</b> units<br>Revenue at break-even: %2").arg(QString::number(std::ceil(F / (p - v)), 'f', 0), money(F / (p - v) * p)); });
    mkCard("XIRR (dated cash flows)", "npv", {"Cash flows", "Days from the start, for each"}, {"-1000, 500, 700", "0, 180, 365"}, [](QStringList s) {
        QVector<double> cf, d; for (const QString &p : s[0].split(',', Qt::SkipEmptyParts)) cf << p.toDouble(); for (const QString &p : s[1].split(',', Qt::SkipEmptyParts)) d << p.toDouble();
        if (cf.size() != d.size() || cf.size() < 2) return QString("Enter the same number of cash flows and day counts");
        double r = cc::xirr(std::vector<double>(cf.begin(), cf.end()), std::vector<double>(d.begin(), d.end())); return std::isnan(r) ? QString("No IRR found (the flows need both signs)") : QString("XIRR: <b>%1 &#37;</b> per year").arg(r * 100, 0, 'f', 3); });
    mkCard("Tax slabs (progressive)", "tax", {"Income", "Slabs  upper limit:rate; ..."}, {"1200000", "250000:0; 500000:5; 1000000:20; inf:30"}, [](QStringList s) {
        std::vector<std::pair<double, double>> slabs; for (const QString &p : s[1].split(';', Qt::SkipEmptyParts)) { auto q = p.split(':'); if (q.size() != 2) continue; QString lim = q[0].trimmed().toLower(); slabs.push_back({lim == "inf" ? 1e18 : lim.toDouble(), q[1].toDouble()}); }
        if (slabs.empty()) return QString("Write slabs like 250000:0; 500000:5; inf:30"); double inc = s[0].toDouble(), tax = cc::progressive_tax(inc, slabs);
        return QString("Tax: <b>%1</b><br>Effective rate: %2 &#37;<br>Take-home: %3").arg(money(tax)).arg(inc > 0 ? tax / inc * 100 : 0.0, 0, 'f', 2).arg(money(inc - tax)); });
    auto relay = std::make_shared<std::function<void(int)>>();
    *relay = [=](int ww) { QVector<QWidget *> vis; for (int i = 0; i < cards->size(); ++i) { bool on = static_cast<QPushButton *>((*chips)[i])->isChecked(); setCardOn((*cards)[i], on, [relay, ww] { (*relay)(ww); }); if (on || (*cards)[i]->isVisible()) vis << (*cards)[i]; }
        reflow(grid, vis, qBound(1, ww / 400, 3)); reflow(chipGrid, *chips, qBound(1, ww / 215, 6)); };
    auto cw = std::make_shared<int>(1000);
    for (int i = 0; i < chips->size(); ++i) { auto *chip = static_cast<QPushButton *>((*chips)[i]); chip->setChecked(i < 3); connect(chip, &QPushButton::toggled, this, [=] { (*relay)(*cw); }); }
    onWidth(w, [=](int ww) { *cw = ww; (*relay)(ww); }); (*relay)(*cw);
    return w;
}

/* ---------------- Programmer ---------------- */
QWidget *ProWindow::buildProgrammer() {
    auto *w = new QWidget; auto *h = new QHBoxLayout(w); h->setContentsMargins(16, 16, 16, 16); h->setSpacing(16); responsiveDir(w, h, 1300);
    auto *Lc = new QFrame, *Rc = new QFrame; Lc->setObjectName("card"); Rc->setObjectName("card"); auto *L = new QVBoxLayout(Lc), *R = new QVBoxLayout(Rc); L->setContentsMargins(16, 14, 16, 16); R->setContentsMargins(16, 14, 16, 16); L->setSpacing(8); R->setSpacing(8); h->addWidget(Lc, 1); h->addWidget(Rc, 1);
    auto *val = new QLineEdit("255"), *ba = new QLineEdit("12"), *bb = new QLineEdit("10"), *mem = new QLineEdit("1073741824"), *fl = new QLineEdit("0.1");
    auto *base = new QComboBox; base->addItems({"Decimal (10)", "Hex (16)", "Binary (2)", "Octal (8)"});
    auto *wid = new QComboBox; wid->addItems({"8-bit", "16-bit", "32-bit", "64-bit"}); wid->setCurrentIndex(3); auto *sg = new QCheckBox("Signed (two's complement)");
    auto mk = [&] { auto *l = new QLabel; l->setObjectName("out"); l->setTextFormat(Qt::PlainText); l->setWordWrap(true); return l; };
    auto *o1 = mk(), *o2 = mk(), *o3 = mk(), *o4 = mk(), *o5 = mk(); o5->setWordWrap(true); auto *ht = new QLineEdit("hello world");
    auto *r1 = new QHBoxLayout; r1->addWidget(val, 2); r1->addWidget(base, 1); auto *r0 = new QHBoxLayout; r0->addWidget(wid); r0->addWidget(sg); r0->addStretch();
    auto *r2 = new QHBoxLayout; r2->addWidget(new QLabel("A")); r2->addWidget(ba); r2->addWidget(new QLabel("B")); r2->addWidget(bb);
    L->addWidget(heading("Integer width", "prog")); L->addLayout(r0); L->addWidget(heading("Number bases", "conv")); L->addLayout(r1); L->addWidget(o1);
    L->addWidget(heading("Bitwise (within the chosen width)", "calc")); L->addLayout(r2); L->addWidget(o2); L->addStretch();
    R->addWidget(heading("IEEE 754 floating point", "chart")); R->addWidget(fl); R->addWidget(o4);
    R->addWidget(heading("Memory size: kB vs KiB", "sheet")); R->addWidget(mem); R->addWidget(o3); R->addWidget(heading("Hash & encoding", "lock")); R->addWidget(ht); R->addWidget(o5); R->addStretch();
    auto upd = [=] {
        const int bits = 8 << wid->currentIndex(); const quint64 mask = bits == 64 ? ~0ULL : ((1ULL << bits) - 1); const bool sgn = sg->isChecked();
        auto sv = [=](quint64 u) { u &= mask; if (sgn && (u >> (bits - 1)) & 1) return QString::number(qint64(u | ~mask)); return QString::number(u); };
        auto bin = [=](quint64 u) { QString b = QString::number(u & mask, 2).rightJustified(bits, '0'), o; for (int i = 0; i < b.size(); ++i) { if (i && i % 4 == 0) o += ' '; o += b[i]; } return o; };
        auto parse = [&](const QString &t, int bs, bool &ok) -> quint64 { QString x = t.trimmed(); if (x.startsWith('-')) { qlonglong n = x.toLongLong(&ok, bs); return quint64(n); } return x.toULongLong(&ok, bs); };
        const int bs[] = {10, 16, 2, 8}; bool ok = false; quint64 n = parse(val->text(), bs[base->currentIndex()], ok);
        o1->setText(ok ? QString("DEC  %1%2\nHEX  0x%3\nOCT  %4\nBIN  %5").arg(sv(n), (n & ~mask) && bits < 64 && !(val->text().trimmed().startsWith('-')) ? "   (truncated to " + QString::number(bits) + " bits)" : "").arg(QString::number(n & mask, 16).toUpper()).arg(QString::number(n & mask, 8)).arg(bin(n)) : "Invalid number for this base");
        bool oa = false, ob = false; quint64 A = parse(ba->text(), 10, oa) & mask, B = parse(bb->text(), 10, ob) & mask;
        o2->setText(oa && ob ? QString("A AND B = %1\nA OR  B = %2\nA XOR B = %3\nNOT A   = %4   (%5)\nA << 1  = %6\nA >> 1  = %7\nA (bits) %8").arg(sv(A & B), sv(A | B), sv(A ^ B), sv(~A & mask), bin(~A & mask), sv((A << 1) & mask), sv(A >> 1), bin(A)) : "Enter whole numbers");
        bool of = false; double d = fl->text().toDouble(&of); QString s4;
        if (of) { quint64 u; std::memcpy(&u, &d, 8); float f = float(d); quint32 u32; std::memcpy(&u32, &f, 4);
            auto split = [](quint64 u, int eb, int mb) { QString b = QString::number(u, 2).rightJustified(1 + eb + mb, '0'); return b.left(1) + " | " + b.mid(1, eb) + " | " + b.mid(1 + eb); };
            s4 = QString("float64 (sign | exponent 11 | mantissa 52)\n%1\nexact stored value: %2\n\nfloat32 (sign | exponent 8 | mantissa 23)\n%3\nexact stored value: %4").arg(split(u, 11, 52), QString::number(d, 'g', 20), split(u32, 8, 23), QString::number(double(f), 'g', 20)); }
        o4->setText(of ? s4 : "Enter a decimal number");
        bool om = false; double M = mem->text().toDouble(&om); QString s3;
        if (om) { const char *du[] = {"B", "kB", "MB", "GB", "TB"}, *bu[] = {"B", "KiB", "MiB", "GiB", "TiB"}; s3 = "Decimal (1 kB = 1000 B)          Binary (1 KiB = 1024 B)\n";
            for (int i = 0; i < 5; ++i) s3 += QString("%1 %2").arg(QString::number(M / std::pow(1000, i), 'g', 8) + " " + du[i], -30).arg(QString::number(M / std::pow(1024, i), 'g', 8) + " " + bu[i]) + "\n"; }
        o3->setText(om ? s3.trimmed() : "Invalid");
        { QByteArray hb = ht->text().toUtf8(); auto hx = [&](QCryptographicHash::Algorithm a) { return QString::fromLatin1(QCryptographicHash::hash(hb, a).toHex()); };
          o5->setText("MD5      " + hx(QCryptographicHash::Md5) + "\nSHA-1    " + hx(QCryptographicHash::Sha1) + "\nSHA-256  " + hx(QCryptographicHash::Sha256) + "\nBase64   " + QString::fromLatin1(hb.toBase64()) + "\nURL      " + QString::fromLatin1(QUrl::toPercentEncoding(ht->text()))); }
    };
    for (auto *e : {val, ba, bb, mem, fl, ht}) connect(e, &QLineEdit::textChanged, this, upd);
    connect(base, QOverload<int>::of(&QComboBox::currentIndexChanged), this, upd); connect(wid, QOverload<int>::of(&QComboBox::currentIndexChanged), this, upd); connect(sg, &QCheckBox::toggled, this, upd); upd();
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
    auto cp = newCardPage("Tap a tile to show or hide a tool. Matrices: rows separated by ; and values by ,   for example 2,1;1,3");
    auto mk = [&cp](const QString &title, const QString &ic, QStringList lab, QStringList def, std::function<QString(QStringList)> fn) { addTextCard(cp, title, ic, lab, def, fn); };
    auto parseM = [](const QString &t) { std::vector<std::vector<double>> A; for (const QString &r : t.split(';', Qt::SkipEmptyParts)) { auto v = vec(r); A.emplace_back(v.begin(), v.end()); } return A; };
    mk("Vectors (3D)", "vector", {"A", "B"}, {"1,2,3", "4,5,6"}, [](QStringList s) {
        auto a = vec(s[0]), b = vec(s[1]); if (a.size() != 3 || b.size() != 3) return QString("Enter 3 comma-separated values");
        double d = a[0] * b[0] + a[1] * b[1] + a[2] * b[2], la = std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]), lb = std::sqrt(b[0] * b[0] + b[1] * b[1] + b[2] * b[2]);
        return QString("A · B = <b>%1</b><br>A × B = (%2, %3, %4)<br>|A| = %5 &nbsp; |B| = %6<br>angle = %7°").arg(d).arg(a[1] * b[2] - a[2] * b[1]).arg(a[2] * b[0] - a[0] * b[2]).arg(a[0] * b[1] - a[1] * b[0]).arg(la, 0, 'g', 8).arg(lb, 0, 'g', 8).arg(std::acos(d / (la * lb)) * 180 / M_PI, 0, 'g', 8); });
    mk("Matrix (determinant / inverse)", "matrix", {"Matrix"}, {"2,1,1;1,3,2;1,0,0"}, [](QStringList s) { return matInfo(s[0]).toHtmlEscaped().replace("\n", "<br>").replace("  ", "&nbsp;&nbsp;"); });
    mk("Calculus (numerical)", "calculus", {"f(x)", "x₀", "from", "to"}, {"x^3 - 2x", "1", "0", "2"}, [](QStringList s) {
        cc::Expr e(s[0].toStdString()); if (!e.ok()) return QString::fromStdString(e.error());
        auto f = [&](double x) { cc::Ctx c; c.x = x; return e.eval(c); };
        double x0 = s[1].toDouble(), a = s[2].toDouble(), b = s[3].toDouble(), hh = 1e-4, n = 2000, st = (b - a) / n, I = f(a) + f(b); for (int i = 1; i < n; ++i) I += f(a + i * st) * (i % 2 ? 4 : 2);
        return QString("f(x₀) = %1<br>f'(x₀) ≈ <b>%2</b><br>f''(x₀) ≈ %3<br>∫ f dx from %4 to %5 ≈ <b>%6</b>").arg(f(x0)).arg((f(x0 + hh) - f(x0 - hh)) / (2 * hh), 0, 'g', 8).arg((f(x0 + hh) - 2 * f(x0) + f(x0 - hh)) / (hh * hh), 0, 'g', 6).arg(a).arg(b).arg(I * st / 3, 0, 'g', 10); });
    mk("LU decomposition", "matrix", {"Matrix"}, {"2,1,1;4,-6,0;-2,7,2"}, [parseM](QStringList s) {
        auto A = parseM(s[0]); auto f = cc::lu_decompose(A); if (A.empty() || !f.ok) return QString("Enter a square, non-singular matrix, for example 2,1;1,3");
        auto show = [](const std::vector<std::vector<double>> &M) { QString o; for (const auto &r : M) { QStringList l; for (double x : r) l << QString::number(x, 'g', 6); o += "[ " + l.join("&nbsp;&nbsp;") + " ]<br>"; } return o; };
        double det = f.sign; for (size_t i = 0; i < A.size(); ++i) det *= f.U[i][i]; QString p; for (int i : f.perm) p += QString::number(i + 1) + " ";
        return "<b>L</b><br>" + show(f.L) + "<b>U</b><br>" + show(f.U) + "Row order (P): " + p + "<br>det = <b>" + QString::number(det, 'g', 8) + "</b>"; });
    mk("Linear system  Ax = b", "steps", {"Matrix A", "Vector b"}, {"2,1,1;4,-6,0;-2,7,2", "5,-2,9"}, [parseM](QStringList s) {
        auto A = parseM(s[0]); auto b = vec(s[1]); auto x = cc::solve_linear(A, std::vector<double>(b.begin(), b.end()));
        if (x.empty()) return QString("Needs a square, non-singular matrix and a vector of the same size"); QString t; for (size_t i = 0; i < x.size(); ++i) t += QString("x%1 = <b>%2</b><br>").arg(int(i) + 1).arg(x[i], 0, 'g', 8); return t; });
    mk("Polynomial roots", "calculus", {"Coefficients, highest power first"}, {"1 -6 11 -6"}, [](QStringList s) {
        auto c = nums(s[0]); if (c.size() < 2 || c.size() > 11) return QString("Enter 2 to 11 coefficients, for example 1 -6 11 -6 for x³ − 6x² + 11x − 6");
        auto r = cc::poly_roots(std::vector<double>(c.begin(), c.end())); if (r.empty()) return QString("The leading coefficient cannot be zero"); QString t = QString("Degree %1<br>").arg(int(r.size()));
        for (size_t i = 0; i < r.size(); ++i) { double re = r[i].real(), im = r[i].imag(); t += QString("x%1 = <b>%2</b>").arg(int(i) + 1).arg(re, 0, 'g', 8); if (im != 0) t += QString(" %1 <b>%2</b>i").arg(QString(im < 0 ? "−" : "+")).arg(std::fabs(im), 0, 'g', 8); t += "<br>"; } return t; });
    mk("Polynomial curve fit", "plot", {"x values", "y values", "Degree"}, {"0 1 2 3 4", "1 3 9 19 33", "2"}, [](QStringList s) {
        auto x = nums(s[0]), y = nums(s[1]); int deg = s[2].toInt(); if (x.size() != y.size() || deg < 1 || deg > int(x.size()) - 2) return QString("Use equal-length lists and a degree from 1 to (number of points − 2)");
        auto f = cc::poly_fit(std::vector<double>(x.begin(), x.end()), std::vector<double>(y.begin(), y.end()), deg); if (!f.ok) return QString("Could not fit (the points are degenerate)");
        QString t = "y = "; for (size_t j = 0; j < f.beta.size(); ++j) { if (j) t += f.beta[j] < 0 ? " − " : " + "; t += QString::number(j ? std::fabs(f.beta[j]) : f.beta[j], 'g', 6); if (j) t += j == 1 ? "x" : QString("x<sup>%1</sup>").arg(int(j)); }
        return t + QString("<br>R² = <b>%1</b>").arg(f.r2, 0, 'g', 6); });
    mk("Taylor series", "calculus", {"f(x)", "Expand around x0", "Order", "Check at x"}, {"exp(sin(x))", "0", "5", "0.3"}, [](QStringList s) {
        cc::Expr e(s[0].toStdString()); if (!e.ok()) return QString::fromStdString(e.error()); int order = qBound(1, s[2].toInt(), 20); double x0 = s[1].toDouble(), xc = s[3].toDouble(); std::vector<double> c; std::string er;
        if (!e.taylor(x0, order, c, &er)) return QString::fromStdString(er);
        QString t = "f(x) ≈ "; bool first = true; for (int k = 0; k <= order; ++k) { if (std::fabs(c[k]) < 1e-13) continue; double a = c[k]; QString term = QString::number(first ? a : std::fabs(a), 'g', 6); if (k) term += "·h" + (k > 1 ? QString("<sup>%1</sup>").arg(k) : QString());
            t += first ? term : QString(a < 0 ? " − " : " + ") + term; first = false; }
        if (first) t += "0"; double p = 0; for (int k = order; k >= 0; --k) p = p * (xc - x0) + c[k]; cc::Ctx cx; cx.x = xc; double f = e.eval(cx);
        return t + QString("<br>where h = x − x₀<br><br>At x = %1:<br>polynomial = <b>%2</b><br>exact f(x) = %3<br>error = %4").arg(xc).arg(p, 0, 'g', 10).arg(f, 0, 'g', 10).arg(std::fabs(p - f), 0, 'g', 3); });
    mk("Eigenvalues", "matrix", {"Square matrix (up to 8×8)"}, {"2,-1,0;-1,2,-1;0,-1,2"}, [parseM](QStringList s) {
        auto A = parseM(s[0]); if (A.empty() || A.size() > 8) return QString("Enter a square matrix up to 8×8, for example 4,1;2,3"); for (const auto &r : A) if (r.size() != A.size()) return QString("The matrix must be square");
        auto ev = cc::eigenvalues(A); if (ev.empty()) return QString("Could not compute the eigenvalues"); QString t;
        for (size_t i = 0; i < ev.size(); ++i) { t += QString("λ%1 = <b>%2</b>").arg(int(i) + 1).arg(ev[i].real(), 0, 'g', 8); if (ev[i].imag() != 0) t += QString(" %1 <b>%2</b>i").arg(QString(ev[i].imag() < 0 ? "−" : "+")).arg(std::fabs(ev[i].imag()), 0, 'g', 8); t += "<br>"; }
        double tr = 0; for (size_t i = 0; i < A.size(); ++i) tr += A[i][i]; return t + QString("trace = %1").arg(tr); });
    mk("Matrix product  A × B", "matrix", {"Matrix A", "Matrix B"}, {"1,2;3,4", "5,6;7,8"}, [parseM](QStringList s) {
        auto P = cc::mat_mul(parseM(s[0]), parseM(s[1])); if (P.empty()) return QString("A needs as many columns as B has rows (rows separated by ;)"); QString t;
        for (const auto &r : P) { QStringList l; for (double x : r) l << QString::number(x, 'g', 8); t += "[ " + l.join("&nbsp;&nbsp;") + " ]<br>"; } return t; });
    finishCardPage(cp, 3); return cp.page;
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
