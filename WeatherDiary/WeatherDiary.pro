QT += widgets network

CONFIG += c++17 console
CONFIG -= app_bundle

TARGET = WeatherDiary
TEMPLATE = app

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    weatherclient.cpp \
    weatherdata.cpp

HEADERS += \
    mainwindow.h \
    weatherclient.h \
    weatherdata.h
