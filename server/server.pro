QT += core gui network widgets

TEMPLATE = app
TARGET = chatserver
CONFIG += c++17
CONFIG -= app_bundle

INCLUDEPATH += ../common

SOURCES += \
    main.cpp \
    clientsession.cpp \
    chatserver.cpp \
    serverwindow.cpp

HEADERS += \
    clientsession.h \
    chatserver.h \
    serverwindow.h
