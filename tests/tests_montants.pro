# Projet de tests de la SAISIE DES MONTANTS (correctif C14), separe de tests.pro.
#
# Pourquoi un douzieme projet : test_saisie_montants.cpp cree des dialogues (comptes,
# operations), donc des widgets. Un projet QT -= gui ne compile aucun fichier qui touche a
# l'interface -- dixieme occurrence de la regle, apres test_barre_filtres, test_dock,
# test_modele_categories, test_graphiques, test_pastilles, test_theme, test_icones,
# test_dialogue_solde, test_toast et test_etiquettes.
#
# Ce projet demande aussi SQL : les services travaillent sur une base reelle (":memory:"), et
# c'est le service qui decide si un montant nul est accepte.
#
# Usage : qmake tests_montants.pro && make -j2 && QT_QPA_PLATFORM=offscreen ./tests_montants

QT += core widgets sql testlib
QT -= gui

CONFIG += c++11 console
# Meme bruit d'en-tete QtTest que les autres projets : le drapeau n'est pose que si le
# compilateur le connait (voir tests_dock.pro pour le detail de la mesure).
gcc: greaterThan(QMAKE_GCC_MAJOR_VERSION, 10): QMAKE_CXXFLAGS += -Wno-template-id-cdtor
CONFIG -= app_bundle

TARGET = tests_montants
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += $$PWD/../src $$PWD

# Le MEME noyau que l'application (depots et services des comptes et des operations compris).
include($$PWD/../src/core/core.pri)

# Le socle visuel et les morceaux d'interface reellement testes : le champ de montant, les
# deux dialogues, et le theme (pour verifier ce que la feuille ne contient plus).
HEADERS += $$PWD/../src/ui/palette.h $$PWD/../src/ui/theme.h $$PWD/../src/ui/jetons.h
SOURCES += $$PWD/../src/ui/palette.cpp $$PWD/../src/ui/theme.cpp
include($$PWD/../src/ui/icones_svg.pri)
HEADERS += $$PWD/../src/ui/icones.h
SOURCES += $$PWD/../src/ui/icones.cpp
HEADERS += $$PWD/../src/ui/composants.h $$PWD/../src/ui/retours.h
SOURCES += $$PWD/../src/ui/composants.cpp $$PWD/../src/ui/retours.cpp
HEADERS += $$PWD/../src/ui/champs/champ_montant.h
SOURCES += $$PWD/../src/ui/champs/champ_montant.cpp
HEADERS += $$PWD/../src/ui/dialogues/dialogue_compte.h
SOURCES += $$PWD/../src/ui/dialogues/dialogue_compte.cpp
FORMS += $$PWD/../src/ui/dialogues/dialogue_compte.ui
HEADERS += $$PWD/../src/ui/dialogues/dialogue_transaction.h
SOURCES += $$PWD/../src/ui/dialogues/dialogue_transaction.cpp
FORMS += $$PWD/../src/ui/dialogues/dialogue_transaction.ui
HEADERS += $$PWD/../src/ui/delegues/delegue_pastille.h
SOURCES += $$PWD/../src/ui/delegues/delegue_pastille.cpp
HEADERS += $$PWD/../src/ui/delegues/delegue_etiquettes.h
SOURCES += $$PWD/../src/ui/delegues/delegue_etiquettes.cpp
# Sprint 08 : le dialogue d'une operation ouvre le dialogue d'une etiquette (« Nouvelle
# etiquette... »), donc il faut le livrer ici aussi, sinon le projet ne se lie pas.
HEADERS += $$PWD/../src/ui/dialogues/dialogue_etiquette.h
SOURCES += $$PWD/../src/ui/dialogues/dialogue_etiquette.cpp

# Pas de main_tests.cpp ici : il construit une QCoreApplication, et les widgets exigent une
# QGuiApplication. Le fichier de test porte donc son propre QTEST_MAIN.
SOURCES += $$PWD/test_saisie_montants.cpp
