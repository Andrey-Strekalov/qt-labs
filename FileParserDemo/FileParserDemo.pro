QT += widgets concurrent

CONFIG += c++17 console
CONFIG -= app_bundle

TARGET = FileParserDemo
TEMPLATE = app

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    fileparser.cpp

HEADERS += \
    mainwindow.h \
    fileparser.h
