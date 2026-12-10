QT += core gui widgets sql testlib
CONFIG += c++11 console
CONFIG -= app_bundle
TARGET = tests_mesure_accueil_ux
TEMPLATE = app
INCLUDEPATH += $$PWD/../src $$PWD
include($$PWD/../src/core/core.pri)
HEADERS += $$PWD/../src/ui/theme.h $$PWD/../src/ui/palette.h $$PWD/../src/ui/dialogues/dialogue_accueil.h
SOURCES += $$PWD/../src/ui/theme.cpp $$PWD/../src/ui/palette.cpp $$PWD/../src/ui/dialogues/dialogue_accueil.cpp $$PWD/test_mesure_accueil_ux.cpp
FORMS += $$PWD/../src/ui/dialogues/dialogue_accueil.ui
