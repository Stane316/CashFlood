# Projet de tests SEPARE de l'application : un probleme de test ne peut jamais empecher
# le professeur de compiler Cashflood.pro. Il se lance a part (ouvrir ce fichier dans Qt Creator).

# Pas de "gui" : les tests ne creent aucune fenetre. testlib fournit QtTest.
QT += core sql testlib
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

TARGET = tests
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

# "core" tel qu'il est livre : on inclut le MEME core.pri que l'application.
INCLUDEPATH += $$PWD/../src $$PWD
include($$PWD/../src/core/core.pri)

# S10a : les bonus aussi, par le MEME bonus.pri que l'application. Un bonus est du code sans
# fenetre (ici : l'export CSV), donc il se teste dans ce projet, pas dans tests_ui.pro.
include($$PWD/../src/bonus/bonus.pri)

HEADERS += $$PWD/registre_tests.h
SOURCES += $$PWD/main_tests.cpp

# Le modele de la page des categories (lot L5) vit dans la couche ui, mais il ne dépend que
# de QtCore : on le compile ici pour le tester sans fenetre, comme le modele des operations.
HEADERS += $$PWD/../src/ui/modeles/modele_categories.h
SOURCES += $$PWD/../src/ui/modeles/modele_categories.cpp

# Tous les fichiers test_*.cpp sont pris automatiquement : personne n'a de ligne a ajouter.
# Apres avoir cree un NOUVEAU fichier de test : Construire -> Executer qmake.
SOURCES += $$files($$PWD/test_*.cpp)

# SAUF ceux qui ont besoin de QtWidgets. Ce projet-ci compile SANS gui (QT -= gui) : y glisser
# un test de widget fait echouer la compilation sur « QComboBox: No such file or directory »,
# et c'est exactement ce qui est arrive quand test_barre_filtres.cpp est entre dans le depot
# (mesure du 07/12/2026 : tests.pro ne compilait plus, alors qu'il annoncait 423 cas).
# Ces tests-la vivent dans tests_ui.pro, qui demande widgets.
SOURCES -= $$PWD/test_barre_filtres.cpp

# Meme regle pour le dock : test_dock.cpp cree des widgets (QToolButton, QEvent::Enter). Il vit
# dans tests_dock.pro. Le 07/12, l'ajout de ce fichier a fait echouer tests.pro exactement comme
# test_barre_filtres.cpp l'avait fait : un projet QT -= gui ne compile pas d'en-tete de widget.
# C'est la deuxieme fois : la ligne est ici pour que la troisieme n'arrive pas.
SOURCES -= $$PWD/test_dock.cpp
