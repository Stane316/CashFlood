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
# ---------------------------------------------------------------------------
# Bruit de compilation des en-tetes de Qt (mesure du 08/12/2026) : avec les GCC recents,
# <QtTest> tire QtCore/qfutureinterface.h, qui declenche
#   « template-id not allowed for constructor in C++20 [-Wtemplate-id-cdtor] »
# une fois par fichier de test. Ce n'est PAS notre code : l'application, qui n'inclut pas
# QtTest, compile avec 0 avertissement.
# Le drapeau n'existe qu'a partir de GCC 11 : sur un compilateur plus ancien, GCC ne le
# connait pas et l'ajoute a la liste des erreurs des qu'une autre erreur survient (constate
# sur le poste en Qt 5.12 : « unrecognized command line option '-Wno-template-id-cdtor' »).
# On ne le pose donc que si la version du compilateur le justifie, et on ne tait que ce
# diagnostic-la : tous les autres avertissements restent actifs.
# ---------------------------------------------------------------------------
gcc: greaterThan(QMAKE_GCC_MAJOR_VERSION, 10): QMAKE_CXXFLAGS += -Wno-template-id-cdtor
CONFIG -= app_bundle

TARGET = tests_dock
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += $$PWD/../src $$PWD

# Le MEME coeur que l'application (aucune regle recopiee), et les deux widgets du dock.
include($$PWD/../src/core/core.pri)

HEADERS += $$PWD/../src/ui/widgets/dock.h $$PWD/../src/ui/widgets/barre_navigation.h
SOURCES += $$PWD/../src/ui/widgets/dock.cpp $$PWD/../src/ui/widgets/barre_navigation.cpp

# Le socle de theme : theme.cpp ne contient plus aucune teinte, il lit palette.cpp.
# Sans cette ligne, le projet ne se lie plus (palette_courante() non definie).
HEADERS += $$PWD/../src/ui/palette.h
SOURCES += $$PWD/../src/ui/palette.cpp
# Lot 1, sprint 02 : les icones SVG. Le MEME .pri que l'application, donc le meme
# drapeau CASHFLOOD_AVEC_ICONES_SVG et la meme ressource : un test ne peut pas
# dessiner autre chose que le produit (lecon de graphiques.pri).
include($$PWD/../src/ui/icones_svg.pri)

HEADERS += $$PWD/../src/ui/composants.h $$PWD/../src/ui/theme.h $$PWD/../src/ui/icones.h
HEADERS += $$PWD/../src/ui/jetons.h
SOURCES += $$PWD/../src/ui/composants.cpp $$PWD/../src/ui/theme.cpp $$PWD/../src/ui/icones.cpp

SOURCES += $$PWD/test_dock.cpp
