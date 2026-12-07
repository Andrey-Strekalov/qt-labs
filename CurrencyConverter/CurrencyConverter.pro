QT += widgets network

CONFIG += c++17 console
CONFIG -= app_bundle

TARGET = CurrencyConverter
TEMPLATE = app

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    ratesclient.cpp \
    ratesdata.cpp \
    exchangeio.cpp

HEADERS += \
    mainwindow.h \
    ratesclient.h \
    ratesdata.h \
    exchangeio.h
