#pragma once
#include <QMainWindow>
#include <QStringList>
#include <QColor>
#include <QRect>
#include <functional>
#include <QVector>
#include <QPair>
class QAbstractButton; class QLineEdit; class QLabel; class QTextEdit; class QListWidget; class QComboBox; class QGridLayout;
class QStackedWidget; class QPlainTextEdit; class QPushButton; class GraphView; class QToolButton; class QTimer; class VisualView; class HeroBanner; class FadeOverlay; class QVariantAnimation; class GLSurface; class DataChart; class QCheckBox; class QTableWidget; class StatChart; class QStatusBar; class Board; class CustCalc;

class ProWindow : public QMainWindow {
    Q_OBJECT
public:
    ProWindow();
private:
    QWidget *buildCalculator(); QWidget *buildGraph(); QWidget *buildFinance(); QWidget *buildProgrammer(); QWidget *buildWorkspace(); QWidget *buildLab(); QWidget *buildHub(); QWidget *miniHub(); QWidget *buildSciLab(); QWidget *buildDevTools(); QWidget *buildCloud(); void showTour(int start = 0); QByteArray backupJson(); QString restoreBackup(const QByteArray &data); QString syncFolder(); void spotlight(); void openCalculator(int idx); QWidget *buildSheet(); void recalcSheet(); void refreshCols(); void refreshChart(); void setSheetRows(const QVector<QStringList> &r); QVector<QStringList> sheetRows() const; void sheetOpen(); void sheetSave(); QWidget *buildDashboard(); QWidget *buildAI(); void exportPdf(); void addDashWidget(const QString &kind); void relayoutDash(); QWidget *buildHome(); QWidget *buildStats(); QWidget *buildConverter();
    void applyTheme(bool dark);
    void evalNow(bool commit);
    void setMode(const QString &m);
    void solveFromImage();
    void loadProject(const QString &name);
    void saveProject();
    QString projectDir() const;
    QIcon icon(const QString &name) const;

    bool dark_ = false; QString iconCol_ = "#2d3748"; int accentIdx_ = 0; FadeOverlay *fade_ = nullptr; QColor bgCol_; DataChart *sweep_ = nullptr; QVariantAnimation *resAnim_ = nullptr; double lastRes_ = 0; QString lastRemoved_; QTimer *syncTimer_ = nullptr; QWidget *titleBar_ = nullptr; QToolButton *winMax_ = nullptr; bool isMax_ = false, closing_ = false, wasMin_ = false, shown_ = false, edgeCursor_ = false; QRect normalGeo_;
    void toggleMax(); void fadeTo(double to, int ms, std::function<void()> done = {}); VisualView *visual_ = nullptr; HeroBanner *hero_ = nullptr; double mem_ = 0; int appearance_ = 0; DataChart *amortPie_ = nullptr; QLineEdit *f2first_ = nullptr; void updateStatus(); void setNav(bool collapsed); int dashCols_ = 3; bool lastNarrow_ = false;
protected:
    void resizeEvent(QResizeEvent *e) override;
    void closeEvent(QCloseEvent *e) override;
    bool eventFilter(QObject *o, QEvent *e) override;
    void changeEvent(QEvent *e) override;
    void showEvent(QShowEvent *e) override;
private: QListWidget *hubList_ = nullptr; QLineEdit *hubSearch_ = nullptr;
    QListWidget *nav_ = nullptr; QStackedWidget *pages_ = nullptr; int lastRow_ = 0; CustCalc *classic_ = nullptr;
    // calculator
    QLineEdit *disp_ = nullptr; QLabel *res_ = nullptr; QTextEdit *steps_ = nullptr; QListWidget *hist_ = nullptr;
    QGridLayout *extra_ = nullptr; QPushButton *degBtn_ = nullptr; bool deg_ = false;
    // graph / workspace
    GraphView *g2_ = nullptr, *g3_ = nullptr; Board *board_ = nullptr; QComboBox *proj_ = nullptr; QPlainTextEdit *notes_ = nullptr;
    QLabel *statsOut_ = nullptr; QGridLayout *dashGrid_ = nullptr; QVector<QWidget *> dashCards_; QStringList dashKinds_;
    QTableWidget *sheet_ = nullptr; QLineEdit *fbar_ = nullptr, *ctitle_ = nullptr; QComboBox *ctype_ = nullptr, *xcol_ = nullptr; QListWidget *ycols_ = nullptr; QLabel *colStat_ = nullptr; QCheckBox *hdr_ = nullptr; DataChart *dchart_ = nullptr; bool navCollapsed_ = false;
    GLSurface *gl_ = nullptr;
    StatChart *chart_ = nullptr; QListWidget *homeHist_ = nullptr;
    QPushButton *themeBtn_ = nullptr;
    QVector<QPair<QAbstractButton *, QString>> iconBtns_;
};
