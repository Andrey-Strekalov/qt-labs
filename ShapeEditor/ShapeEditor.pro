QT += widgets

CONFIG += c++17 console
CONFIG -= app_bundle

TARGET = ShapeEditor
TEMPLATE = app

SOURCES += \
    main.cpp \
    mainwindow.cpp

HEADERS += \
    mainwindow.h \
    drawingcanvas.h \
    shape.h
