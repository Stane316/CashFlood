# Projet de tests des PASTILLES et du choix de couleur (BO-3, BO3-02), separe des trois autres.
#
# Pourquoi un quatrieme projet : les deux modeles decores (categories, transactions) ont besoin
# de QtGui pour rendre un QPixmap, et le dialogue des categories a besoin de QtWidgets. Ni
# tests.pro (QT -= gui) ni tests_ui.pro ni tests_dock.pro (un QTEST_MAIN chacun, donc une seule
# classe) ne peuvent les accueillir. Ici, deux classes de test passent par le REGISTRE, comme
# tests.pro : un main unique (main_tests_ui.cpp), aucune classe oubliee.
#
# Usage : ouvrir ce fichier dans Qt Creator, Executer qmake, Construire, Ctrl+R.
# En ligne de commande, sur une machine sans ecran :
#     QT_QPA_PLATFORM=offscreen ./tests_pastilles

QT += core widgets sql testlib
# Pas de « QT -= gui » : c'est justement QtGui que ce projet teste (QPixmap, QIcon).

CONFIG += c++11 console
# Meme correctif que dans les trois autres projets : le seul avertissement vient de
# QtCore/qfutureinterface.h, tire par <QtTest>, et n'appartient pas au depot. Le drapeau
# n'existe qu'a partir de GCC 11 : en dessous, GCC ne le connait pas et l'ajoute aux erreurs
# des qu'une autre erreur survient. On ne le pose donc que si la version le justifie.
gcc: greaterThan(QMAKE_GCC_MAJOR_VERSION, 10): QMAKE_CXXFLAGS += -Wno-template-id-cdtor
CONFIG -= app_bundle

TARGET = tests_pastilles
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += $$PWD/../src $$PWD

# Le MEME core que l'application : aucune regle n'est recopiee dans les tests.
include($$PWD/../src/core/core.pri)

HEADERS += $$PWD/registre_tests.h
SOURCES += $$PWD/main_tests_ui.cpp

# Le socle visuel dont dependent les pastilles (aucune page, aucune fenetre complete).
HEADERS += $$PWD/../src/ui/composants.h $$PWD/../src/ui/theme.h $$PWD/../src/ui/icones.h
SOURCES += $$PWD/../src/ui/composants.cpp $$PWD/../src/ui/theme.cpp $$PWD/../src/ui/icones.cpp

# Le delegue de pastille des listes deroulantes.
HEADERS += $$PWD/../src/ui/delegues/delegue_pastille.h
SOURCES += $$PWD/../src/ui/delegues/delegue_pastille.cpp

# Les deux modeles decores.
HEADERS += $$PWD/../src/ui/modeles/modele_categories.h
SOURCES += $$PWD/../src/ui/modeles/modele_categories.cpp
HEADERS += $$PWD/../src/ui/modeles/modele_transactions.h
SOURCES += $$PWD/../src/ui/modeles/modele_transactions.cpp

# Le dialogue qui offre les neuf choix.
HEADERS += $$PWD/../src/ui/dialogues/dialogue_categorie.h
SOURCES += $$PWD/../src/ui/dialogues/dialogue_categorie.cpp
FORMS   += $$PWD/../src/ui/dialogues/dialogue_categorie.ui

# Les cas : le modele des categories quitte tests.pro (il rend desormais un QPixmap), et les
# pastilles arrivent.
SOURCES += $$PWD/test_modele_categories.cpp
SOURCES += $$PWD/test_pastilles.cpp
