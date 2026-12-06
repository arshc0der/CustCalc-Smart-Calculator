#include "pro/prowindow.h"
#include <QApplication>
#include <QStandardPaths>
#include <QDir>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName("CustCalc");           // keeps the existing AppData location
    QDir().mkpath(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
    ProWindow w;
    w.show();
    return a.exec();
}
