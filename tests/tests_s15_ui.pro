QT += core widgets sql testlib
CONFIG += c++11 console
CONFIG -= app_bundle
TARGET = tests_s15_ui
TEMPLATE = app
INCLUDEPATH += $$PWD/../src $$PWD
include($$PWD/../src/core/core.pri)
SOURCES += $$PWD/main_tests_ui.cpp
SOURCES += $$PWD/test_s15_ui.cpp
HEADERS += $$PWD/../src/ui/dialogues/dialogue_recurrence.h
SOURCES += $$PWD/../src/ui/dialogues/dialogue_recurrence.cpp
