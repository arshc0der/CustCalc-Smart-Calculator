#pragma once
#include <QMainWindow>
#include <QStringList>
#include <QVector>
#include <QPair>
class QAbstractButton; class QLineEdit; class QLabel; class QTextEdit; class QListWidget; class QComboBox; class QGridLayout;
class QStackedWidget; class QPlainTextEdit; class QPushButton; class GraphView; class StatChart; class QStatusBar; class Board; class CustCalc;

class ProWindow : public QMainWindow {
    Q_OBJECT
public:
    ProWindow();
private:
    QWidget *buildCalculator(); QWidget *buildGraph(); QWidget *buildFinance(); QWidget *buildProgrammer(); QWidget *buildWorkspace(); QWidget *buildLab(); QWidget *buildDashboard(); QWidget *buildAI(); void exportPdf(); void addDashWidget(const QString &kind); void relayoutDash(); QWidget *buildHome(); QWidget *buildStats(); QWidget *buildConverter();
    void applyTheme(bool dark);
    void evalNow(bool commit);
    void setMode(const QString &m);
    void solveFromImage();
    void loadProject(const QString &name);
    void saveProject();
    QString projectDir() const;
    QIcon icon(const QString &name) const;

    bool dark_ = false;
    QListWidget *nav_ = nullptr; QStackedWidget *pages_ = nullptr; int lastRow_ = 0; CustCalc *classic_ = nullptr;
    // calculator
    QLineEdit *disp_ = nullptr; QLabel *res_ = nullptr; QTextEdit *steps_ = nullptr; QListWidget *hist_ = nullptr;
    QGridLayout *extra_ = nullptr; QPushButton *degBtn_ = nullptr; bool deg_ = false;
    // graph / workspace
    GraphView *g2_ = nullptr, *g3_ = nullptr; Board *board_ = nullptr; QComboBox *proj_ = nullptr; QPlainTextEdit *notes_ = nullptr;
    QLabel *statsOut_ = nullptr; QGridLayout *dashGrid_ = nullptr; QVector<QWidget *> dashCards_; QStringList dashKinds_;
    StatChart *chart_ = nullptr; QListWidget *homeHist_ = nullptr;
    QPushButton *themeBtn_ = nullptr;
    QVector<QPair<QAbstractButton *, QString>> iconBtns_;
};
