# Projet de tests de MISE EN PAGE (lot 1, sprint 04).
#
# Il monte la FENETRE COMPLETE : il lui faut la base, les six services et Qt Charts. C'est le
# prix a payer pour mesurer ce que le sprint promet (une page qui remplit sa hauteur, une
# fenetre de 960 x 600 qui ne rogne rien) : ces choses-la ne se mesurent pas sur un widget
# isole.
#
# Pourquoi un projet de plus, et pas des cas ajoutes ailleurs : un projet Qt ne peut porter
# qu'un seul QTEST_MAIN. tests_ui porte la barre de filtres, tests_mise_en_page porte les
# pages. Voir aussi tests.pro, qui EXCLUT ce fichier de la suite sans interface (QT -= gui).
#
# Usage : ouvrir ce fichier dans Qt Creator, Executer qmake, Construire, Ctrl+R.
# En ligne de commande, sur une machine sans ecran :
#     QT_QPA_PLATFORM=offscreen ./tests_mise_en_page

QT += core gui widgets sql testlib
QT -= gui

CONFIG += c++11 console
# Meme bruit d'en-tete QtTest que les autres projets de test (voir tests_ui.pro) : le drapeau
# n'est pose que si le compilateur le connait.
gcc: greaterThan(QMAKE_GCC_MAJOR_VERSION, 10): QMAKE_CXXFLAGS += -Wno-template-id-cdtor
CONFIG -= app_bundle

TARGET = tests_mise_en_page
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += $$PWD/../src $$PWD

# Les MEMES .pri que l'application : les pages, le socle de theme, les icones, Qt Charts
# quand il est la (graphiques.pri). Un test ne peut donc pas mesurer autre chose que le
# produit -- c'est la lecon du 08/12 sur les feuilles locales.
include($$PWD/../src/core/core.pri)
include($$PWD/../src/ui/ui.pri)
include($$PWD/../src/bonus/bonus.pri)

SOURCES += $$PWD/test_mise_en_page.cpp
