QT += widgets

# Область для Unix-систем кроме macOS: шина рабочего стола.
unix:!macx {
    QT += dbus
    DEFINES += USE_DBUS_NOTIFICATIONS
}

# Область для Windows: при необходимости здесь размещают особые библиотеки.
win32 {
    # LIBS += -luser32
}

CONFIG += c++17 console
CONFIG -= app_bundle

TARGET = PlatformDemo
TEMPLATE = app

SOURCES += \
    main.cpp \
    platformservices.cpp \
    mainwindow.cpp

HEADERS += \
    platformservices.h \
    mainwindow.h
