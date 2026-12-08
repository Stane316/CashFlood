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
# ---------------------------------------------------------------------------
# Bruit de compilation des en-tetes de Qt (mesure du 08/12/2026) : avec GCC 14,
# <QtTest> tire QtCore/qfutureinterface.h, qui declenche
#   « template-id not allowed for constructor in C++20 [-Wtemplate-id-cdtor] »
# une fois par fichier de test (28 dans tests.pro, 1 dans chacun des deux autres).
# Ce n'est PAS notre code : aucune ligne du depot n'est en cause, et l'application
# (qui n'inclut pas QtTest) compile avec 0 avertissement.
# On tait CE diagnostic-la, et lui seul : tous les autres avertissements restent
# actifs. Le garde « gcc: » evite d'envoyer un drapeau inconnu a MSVC ; GCC ignore
# silencieusement un -Wno-... qu'il ne connait pas, donc les vieux GCC passent.
# ---------------------------------------------------------------------------
gcc: QMAKE_CXXFLAGS += -Wno-template-id-cdtor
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

# BO-3 (BO3-02) : la barre de filtres porte une pastille dans sa liste des
# categories, donc son delegue de rendu fait partie de ses dependances.
HEADERS += $$PWD/../src/ui/delegues/delegue_pastille.h
SOURCES += $$PWD/../src/ui/delegues/delegue_pastille.cpp

SOURCES += $$PWD/test_barre_filtres.cpp
