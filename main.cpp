#include "pro/prowindow.h"
#include <QApplication>
#include <QSurfaceFormat>
#include <QStandardPaths>
#include <QDir>
#include <QIcon>
#ifndef APP_VERSION
#define APP_VERSION "4.1.2"
#endif

int main(int argc, char *argv[])
{
    QSurfaceFormat fmt; fmt.setDepthBufferSize(24); fmt.setSamples(4); QSurfaceFormat::setDefaultFormat(fmt);
    QApplication a(argc, argv);
    QApplication::setApplicationName("CustCalc");
    QApplication::setApplicationVersion(APP_VERSION);
    a.setWindowIcon(QIcon(":/resources/brand/app-tile-300.png"));           // keeps the existing AppData location
    QDir().mkpath(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
    ProWindow w;
    w.show();
    return a.exec();
}
