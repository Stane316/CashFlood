# Projet de tests de la DESELECTION des listes (correctif du 10/12).
#
# Pourquoi un projet de plus : tests_ui.pro porte un QTEST_MAIN, donc UNE classe par
# executable. Les cas de desélection demandent QtWidgets (une QTableView, un viewport)
# et le composant commun : ils vivent ici.
#
# Usage : ouvrir ce fichier dans Qt Creator, Executer qmake, Construire, Ctrl+R.
# En ligne de commande, sur une machine sans ecran :
#     QT_QPA_PLATFORM=offscreen ./tests_deselection

QT += core widgets sql testlib
CONFIG += c++11 console
gcc: greaterThan(QMAKE_GCC_MAJOR_VERSION, 10): QMAKE_CXXFLAGS += -Wno-template-id-cdtor
CONFIG -= app_bundle

TARGET = tests_deselection
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += $$PWD/../src $$PWD

# Le MEME core que l'application (composants.cpp demande PaletteCategories).
include($$PWD/../src/core/core.pri)

# Les icones SVG : composants.cpp habille des boutons avec elles.
include($$PWD/../src/ui/icones_svg.pri)

HEADERS += $$PWD/../src/ui/palette.h $$PWD/../src/ui/theme.h
SOURCES += $$PWD/../src/ui/palette.cpp $$PWD/../src/ui/theme.cpp
HEADERS += $$PWD/../src/ui/composants.h $$PWD/../src/ui/icones.h
SOURCES += $$PWD/../src/ui/composants.cpp $$PWD/../src/ui/icones.cpp

SOURCES += $$PWD/test_deselection.cpp
