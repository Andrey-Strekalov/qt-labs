QT += widgets

CONFIG += c++17 console
CONFIG -= app_bundle

TARGET = AnimationDemo
TEMPLATE = app

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    spinner.cpp \
    overlays.cpp

HEADERS += \
    mainwindow.h \
    spinner.h \
    overlays.h
