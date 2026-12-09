# Projet de tests du SOCLE DE THEME (Lot 1, sprint 01 : D-0 et D-VARIANTES).
#
# Pourquoi un cinquieme projet : les quatre autres verifient des ECRANS. Celui-ci verifie la
# regle qui les tient tous — une seule source de couleurs, deux modes, des variantes servies
# par la feuille globale. Il ne cree aucune page : deux widgets suffisent.
#
# Usage : ouvrir ce fichier dans Qt Creator, Executer qmake, Construire, Ctrl+R.
# En ligne de commande, sur une machine sans ecran :
#     QT_QPA_PLATFORM=offscreen ./tests_theme

QT += core widgets testlib
CONFIG += c++11 console
gcc: greaterThan(QMAKE_GCC_MAJOR_VERSION, 10): QMAKE_CXXFLAGS += -Wno-template-id-cdtor
CONFIG -= app_bundle

TARGET = tests_theme
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += $$PWD/../src $$PWD

# Le chemin des sources, pour le cas qui refuse une couleur ecrite en dur ailleurs que dans
# palette.cpp. Code en dur dans le .pro : un test qui chercherait « ../src » depuis son
# repertoire d'execution echouerait selon l'endroit d'ou on le lance.
DEFINES += CASHFLOOD_DIR_SRC=\\\"$$PWD/../src\\\"

# Le socle teste : la palette, la feuille, et rien d'autre.
HEADERS += $$PWD/../src/ui/palette.h $$PWD/../src/ui/theme.h
SOURCES += $$PWD/../src/ui/palette.cpp $$PWD/../src/ui/theme.cpp

# Correctif 11 (10/12) : l'interrupteur anime clair / sombre de l'en-tete. Il n'a besoin que
# du socle de theme (il peint avec Theme::interrupteur() et ne connait aucune page), donc il
# tient dans ce projet-ci : pas de huitieme cible a ouvrir dans Qt Creator.
HEADERS += $$PWD/../src/ui/widgets/interrupteur_theme.h
SOURCES += $$PWD/../src/ui/widgets/interrupteur_theme.cpp

SOURCES += $$PWD/test_theme.cpp
