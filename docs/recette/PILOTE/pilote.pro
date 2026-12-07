QT += core gui widgets sql testlib
CONFIG += c++11 console
CONFIG -= app_bundle
TARGET = pilote
TEMPLATE = app
DEFINES += QT_DEPRECATED_WARNINGS
INCLUDEPATH += $$PWD/../../../src
include($$PWD/../../../src/core/core.pri)
include($$PWD/../../../src/ui/ui.pri)
include($$PWD/../../../src/bonus/bonus.pri)
SOURCES += pilote.cpp
