QT += core testlib
QT -= gui
CONFIG += c++11 console
CONFIG -= app_bundle
TEMPLATE = app
TARGET = tests_analyseur
INCLUDEPATH += $$PWD/../src
SOURCES += $$PWD/test_analyseur_saisie.cpp \
           $$PWD/../src/core/modele/analyseur_saisie.cpp \
           $$PWD/../src/core/texte_recherche.cpp \
           $$PWD/../src/core/texte.cpp
HEADERS += $$PWD/../src/core/modele/analyseur_saisie.h
