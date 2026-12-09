# Projet de tests du DIALOGUE DE TRANSACTION (correctif C13, 11/12/2026).
#
# Pourquoi un neuvieme projet : test_dialogue_solde.cpp porte son propre QTEST_MAIN, et un
# projet ne peut pas avoir deux main(). Il faut aussi le coeur ET l'interface (le dialogue
# interroge le service des comptes et lit la feuille de style), ce qu'aucun projet existant
# ne fournit ensemble : tests_theme ne monte que le socle, tests_mise_en_page monte la
# fenetre entiere avec Qt Charts.
#
# Ce que ce projet verifie : le solde du compte choisi s'affiche dans le dialogue de
# transaction, l'avertissement de decouvert apparait quand la depense depasse le solde, et
# l'enregistrement reste possible (decision PQ-3, aucun blocage).
#
# Usage : qmake tests_solde.pro && make -j6 && QT_QPA_PLATFORM=offscreen ./tests_solde

QT += core widgets sql testlib
QT -= gui

CONFIG += c++11 console
# Meme bruit d'en-tete QtTest que les autres projets de test : le drapeau n'est pose que
# si le compilateur le connait (voir tests_dock.pro pour le detail de la mesure).
gcc: greaterThan(QMAKE_GCC_MAJOR_VERSION, 10): QMAKE_CXXFLAGS += -Wno-template-id-cdtor
CONFIG -= app_bundle

TARGET = tests_solde
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += $$PWD/../src $$PWD

# Le MEME coeur et la MEME interface que l'application : un test ne peut pas mesurer
# autre chose que le produit (lecon du 08/12 sur les feuilles locales).
include($$PWD/../src/core/core.pri)
include($$PWD/../src/ui/ui.pri)
include($$PWD/../src/bonus/bonus.pri)

SOURCES += $$PWD/test_dialogue_solde.cpp
