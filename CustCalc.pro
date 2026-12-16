QT       += core gui svg network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17
greaterThan(QT_MAJOR_VERSION, 5): QT += openglwidgets
win32: LIBS += -lopengl32
INCLUDEPATH += pro
VERSION = 4.1.1
DEFINES += APP_VERSION=\\\"$$VERSION\\\"
msvc: QMAKE_CXXFLAGS += /utf-8
gcc: QMAKE_CXXFLAGS += -Wno-misleading-indentation -Wno-unused-parameter
DEFINES += _USE_MATH_DEFINES

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    configurationmanager.cpp \
    main.cpp \
    custcalc.cpp \
    settingsdashboard.cpp \
    pro/expr.cpp \
    pro/prowidgets.cpp \
    pro/prowindow.cpp \
    pro/glsurface.cpp

HEADERS += \
    configurationmanager.h \
    custcalc.h \
    settingsdashboard.h \
    pro/expr.h \
    pro/prowidgets.h \
    pro/prowindow.h \
    pro/glsurface.h \
    pro/catalog.h \
    pro/stats.h \
    pro/numerics.h \
    pro/chem.h \
    pro/latex.h \
    pro/devtools.h \
    pro/sync.h

FORMS += \
    custcalc.ui \
    settingsdashboard.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    resources.qrc
    RC_ICONS = CustCalc.ico
