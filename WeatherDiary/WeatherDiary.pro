QT += widgets network

CONFIG += c++17 console
CONFIG -= app_bundle

TARGET = WeatherDiary
TEMPLATE = app

SOURCES += \
    main.cpp \
    mainwindow.cpp

HEADERS += \
    mainwindow.h
