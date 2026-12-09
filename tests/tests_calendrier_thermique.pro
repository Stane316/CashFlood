QT += core gui widgets sql testlib
CONFIG += c++11 console
CONFIG -= app_bundle
TARGET = tests_calendrier_thermique
TEMPLATE = app
INCLUDEPATH += $$PWD/../src $$PWD
include($$PWD/../src/core/core.pri)
HEADERS += $$PWD/../src/ui/theme.h $$PWD/../src/ui/palette.h
HEADERS += $$PWD/../src/ui/widgets/calendrier_thermique.h
SOURCES += $$PWD/../src/ui/theme.cpp $$PWD/../src/ui/palette.cpp
SOURCES += $$PWD/../src/ui/widgets/calendrier_thermique.cpp
SOURCES += $$PWD/test_calendrier_thermique.cpp
