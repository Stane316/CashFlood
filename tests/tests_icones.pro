# Tests Qt Widgets des icônes, de leurs ressources et du rendu en bouton désactivé.
# Cette cible a son propre QTEST_MAIN; elle partage icones_svg.pri avec l’application
# pour appliquer les mêmes choix de module et de ressource.
#
# Qt Creator : ouvrir ce fichier, exécuter QMake, construire et lancer.
# En environnement sans écran, si le plug-in Qt offscreen est installé :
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
