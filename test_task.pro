QT += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    fileworker.cpp

HEADERS += \
    mainwindow.h \
    fileworker.h

FORMS += \
    mainwindow.ui
