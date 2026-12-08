QT += core gui network widgets

TEMPLATE = app
TARGET = chatclient
CONFIG += c++17
CONFIG -= app_bundle

INCLUDEPATH += ../common

SOURCES += \
    main.cpp \
    chatclient.cpp \
    clientwindow.cpp

HEADERS += \
    chatclient.h \
    clientwindow.h
