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

# Le socle de theme : theme.cpp ne contient plus aucune teinte, il lit palette.cpp.
# Sans cette ligne, le projet ne se lie plus (palette_courante() non definie).
HEADERS += $$PWD/../src/ui/palette.h
SOURCES += $$PWD/../src/ui/palette.cpp
# Lot 1, sprint 02 : les icones SVG. Le MEME .pri que l'application, donc le meme
# drapeau CASHFLOOD_AVEC_ICONES_SVG et la meme ressource : un test ne peut pas
# dessiner autre chose que le produit (lecon de graphiques.pri).
include($$PWD/../src/ui/icones_svg.pri)

HEADERS += $$PWD/../src/ui/composants.h $$PWD/../src/ui/theme.h $$PWD/../src/ui/icones.h
SOURCES += $$PWD/../src/ui/composants.cpp $$PWD/../src/ui/theme.cpp $$PWD/../src/ui/icones.cpp

# BO-3 (BO3-02) : la barre de filtres porte une pastille dans sa liste des
# categories, donc son delegue de rendu fait partie de ses dependances.
HEADERS += $$PWD/../src/ui/delegues/delegue_pastille.h
SOURCES += $$PWD/../src/ui/delegues/delegue_pastille.cpp

# Sprint 08 (BO-3) : la barre de filtres a recu un critere « Etiquette », qui ecrit ses noms
# avec le meme libelle que le tableau (« #maison »). Ce libelle vient de DelegueEtiquettes :
# sans ces deux lignes, ce projet ne se lie plus (undefined reference to
# DelegueEtiquettes::libelle). Aucun cas de test n'a change -- seule la dependance est ajoutee.
HEADERS += $$PWD/../src/ui/delegues/delegue_etiquettes.h
SOURCES += $$PWD/../src/ui/delegues/delegue_etiquettes.cpp

# Correctif C14 : la barre de filtres pose un ChampMontant sur ses deux bornes de montant.
# Sans ces deux lignes, ce projet ne se lie plus (undefined reference to
# ChampMontant::installer). Aucun cas de test n'a change -- seule la dependance est ajoutee.
HEADERS += $$PWD/../src/ui/champs/champ_montant.h
SOURCES += $$PWD/../src/ui/champs/champ_montant.cpp

SOURCES += $$PWD/test_barre_filtres.cpp
