# Projet de tests d'INTERFACE du dock de navigation (S8a-v3), separe de tests_ui.pro.
#
# Pourquoi un troisieme projet : test_barre_filtres.cpp porte son propre QTEST_MAIN, et un
# projet ne peut pas avoir deux main(). Isoler le dock, c'est aussi isoler le risque : si ce
# projet ne se compile pas, les 423 tests du coeur et les 12 tests de la barre de filtres
# passent toujours.
#
# Usage : qmake tests_dock.pro && make -j6 && QT_QPA_PLATFORM=offscreen ./tests_dock

QT += core widgets sql testlib
QT -= gui

CONFIG += c++11 console
CONFIG -= app_bundle

TARGET = tests_dock
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += $$PWD/../src $$PWD

# Le MEME coeur que l'application (aucune regle recopiee), et les deux widgets du dock.
include($$PWD/../src/core/core.pri)

HEADERS += $$PWD/../src/ui/widgets/dock.h $$PWD/../src/ui/widgets/barre_navigation.h
SOURCES += $$PWD/../src/ui/widgets/dock.cpp $$PWD/../src/ui/widgets/barre_navigation.cpp

HEADERS += $$PWD/../src/ui/composants.h $$PWD/../src/ui/theme.h $$PWD/../src/ui/icones.h
HEADERS += $$PWD/../src/ui/jetons.h
SOURCES += $$PWD/../src/ui/composants.cpp $$PWD/../src/ui/theme.cpp $$PWD/../src/ui/icones.cpp

SOURCES += $$PWD/test_dock.cpp
