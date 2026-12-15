QT += core gui widgets

CONFIG += c++11

TARGET = qt_gomoku
TEMPLATE = app

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    boardwidget.cpp \
    digitaltimerwidget.cpp \
    logindialog.cpp \
    loadingdialog.cpp

HEADERS += \
    mainwindow.h \
    boardwidget.h \
    digitaltimerwidget.h \
    logindialog.h \
    loadingdialog.h

FORMS += \
    mainwindow.ui \
    logindialog.ui
