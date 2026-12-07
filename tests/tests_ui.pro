# Projet de tests d'INTERFACE, separe de tests.pro et de l'application.
#
# Pourquoi un second projet : tests.pro compile sans Qt GUI (QT -= gui) parce qu'aucun de
# ses 423 cas ne cree de fenetre. Un test de widget a besoin de QtWidgets ; le mettre dans
# tests.pro ferait entrer l'interface dans un projet qui doit rester sans fenetre, et
# exposerait la suite du professeur a un probleme d'affichage. Ici, c'est isole : si ce
# projet ne se compile pas, les 423 tests passent toujours.
#
# Usage : ouvrir ce fichier dans Qt Creator, Executer qmake, Construire, Ctrl+R.
# En ligne de commande, sur une machine sans ecran :
#     QT_QPA_PLATFORM=offscreen ./tests_ui
#
# Ce projet verifie DEF-FILTRES-01 : la barre de filtres doit relire ses listes quand les
# donnees changent (R-10, R-11 et R-17 de la recette M8).

QT += core widgets sql testlib
QT -= gui

CONFIG += c++11 console
CONFIG -= app_bundle

TARGET = tests_ui
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += $$PWD/../src $$PWD

# Le MEME core que l'application : aucune regle n'est recopiee dans les tests.
include($$PWD/../src/core/core.pri)

# Le widget teste, et ses dependances d'habillage (aucune page, aucune fenetre complete).
HEADERS += $$PWD/../src/ui/widgets/barre_filtres.h
SOURCES += $$PWD/../src/ui/widgets/barre_filtres.cpp
FORMS   += $$PWD/../src/ui/widgets/barre_filtres.ui

HEADERS += $$PWD/../src/ui/composants.h $$PWD/../src/ui/theme.h $$PWD/../src/ui/icones.h
SOURCES += $$PWD/../src/ui/composants.cpp $$PWD/../src/ui/theme.cpp $$PWD/../src/ui/icones.cpp

SOURCES += $$PWD/test_barre_filtres.cpp
