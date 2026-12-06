QT += widgets sql

CONFIG += c++17 console
CONFIG -= app_bundle

TARGET = PhoneBook
TEMPLATE = app

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    database.cpp

HEADERS += \
    mainwindow.h \
    database.h
