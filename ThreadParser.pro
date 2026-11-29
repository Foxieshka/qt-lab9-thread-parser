QT += widgets

CONFIG += c++17 console
CONFIG -= app_bundle

TARGET = ThreadParser
TEMPLATE = app

SOURCES += \
    main.cpp \
    fileparser.cpp \
    mainwindow.cpp

HEADERS += \
    fileparser.h \
    mainwindow.h
