QT += core gui widgets sql testlib
CONFIG += c++11 console
CONFIG -= app_bundle
TARGET = pilote
TEMPLATE = app
DEFINES += QT_DEPRECATED_WARNINGS
INCLUDEPATH += /tmp/s6/src
include(/tmp/s6/src/core/core.pri)
include(/tmp/s6/src/ui/ui.pri)
include(/tmp/s6/src/bonus/bonus.pri)
SOURCES += pilote.cpp
