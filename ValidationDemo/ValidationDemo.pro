QT += widgets

CONFIG += c++17 console
CONFIG -= app_bundle

# Макрос сохраняет имя файла и номер строки в журнале итоговой сборки.
DEFINES += QT_MESSAGELOGCONTEXT

TARGET = ValidationDemo
TEMPLATE = app

SOURCES += \
    main.cpp \
    mainwindow.cpp

HEADERS += \
    mainwindow.h
