QT += widgets

CONFIG += c++17 console
CONFIG -= app_bundle

TARGET = EventFilterDemo
TEMPLATE = app

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    digitfilter.cpp \
    hotkeyfilter.cpp

HEADERS += \
    mainwindow.h \
    digitfilter.h \
    hotkeyfilter.h
