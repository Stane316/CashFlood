# Projet de tests des ICONES (Lot 1, sprint 02 : D-1).
#
# Pourquoi un projet de plus : tests_ui.pro porte un QTEST_MAIN, donc UNE classe
# par executable. Les cas d'icones demandent QtWidgets (un QPushButton desactive),
# la ressource et le module Svg : ils vivent ici, et tests_ui.pro recoit quand
# meme la ressource (icones_svg.pri), comme le demande la fiche du sprint.
#
# Usage : ouvrir ce fichier dans Qt Creator, Executer qmake, Construire, Ctrl+R.
# En ligne de commande, sur une machine sans ecran :
#     QT_QPA_PLATFORM=offscreen ./tests_icones

QT += core widgets sql testlib
CONFIG += c++11 console
gcc: greaterThan(QMAKE_GCC_MAJOR_VERSION, 10): QMAKE_CXXFLAGS += -Wno-template-id-cdtor
CONFIG -= app_bundle

TARGET = tests_icones
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += $$PWD/../src $$PWD

# Le MEME core que l'application : composants.cpp demande PaletteCategories (les
# pastilles des categories), aucune regle n'est recopiee dans les tests.
include($$PWD/../src/core/core.pri)

# Les icones SVG, la ressource et le drapeau CASHFLOOD_AVEC_ICONES_SVG : le MEME
# .pri que l'application, donc les memes conditions (lecon de graphiques.pri).
include($$PWD/../src/ui/icones_svg.pri)

# Le socle dont dependent les icones : la palette, la feuille, les composants.
HEADERS += $$PWD/../src/ui/palette.h $$PWD/../src/ui/theme.h
SOURCES += $$PWD/../src/ui/palette.cpp $$PWD/../src/ui/theme.cpp
HEADERS += $$PWD/../src/ui/composants.h $$PWD/../src/ui/icones.h
SOURCES += $$PWD/../src/ui/composants.cpp $$PWD/../src/ui/icones.cpp

SOURCES += $$PWD/test_icones.cpp
