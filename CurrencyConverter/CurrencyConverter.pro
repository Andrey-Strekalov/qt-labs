QT += widgets network

CONFIG += c++17 console
CONFIG -= app_bundle

TARGET = CurrencyConverter
TEMPLATE = app

SOURCES += \
    main.cpp \
    mainwindow.cpp

HEADERS += \
    mainwindow.h
