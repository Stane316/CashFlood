# Projet de tests des ETIQUETTES LIBRES (sprint 08, BO-3), separe de tests.pro.
#
# Pourquoi un onzieme projet : test_etiquettes_ui.cpp cree des widgets (DialogueTransaction,
# DialogueEtiquettes, PageTransactions, un QPixmap de puce). Un projet QT -= gui ne compile
# aucun fichier qui touche a l'interface -- neuvieme occurrence de la regle, apres
# test_barre_filtres, test_dock, test_modele_categories, test_graphiques, test_pastilles,
# test_theme, test_icones, test_dialogue_solde et test_toast.
#
# Ce projet demande aussi SQL : les services des etiquettes travaillent sur une base reelle
# (":memory:"), et ce sont eux qui remplissent les listes testees.
#
# Usage : qmake tests_etiquettes.pro && make -j6 && QT_QPA_PLATFORM=offscreen ./tests_etiquettes

QT += core widgets sql testlib
QT -= gui

CONFIG += c++11 console
# Meme bruit d'en-tete QtTest que les autres projets : le drapeau n'est pose que si le
# compilateur le connait (voir tests_dock.pro pour le detail de la mesure).
gcc: greaterThan(QMAKE_GCC_MAJOR_VERSION, 10): QMAKE_CXXFLAGS += -Wno-template-id-cdtor
CONFIG -= app_bundle

TARGET = tests_etiquettes
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += $$PWD/../src $$PWD

# Le MEME noyau que l'application (depots et services des etiquettes compris)...
include($$PWD/../src/core/core.pri)

# ...et les morceaux d'interface reellement testes : le socle visuel, la puce, les trois
# dialogues, le modele et la page des operations.
HEADERS += $$PWD/../src/ui/palette.h $$PWD/../src/ui/theme.h $$PWD/../src/ui/jetons.h
SOURCES += $$PWD/../src/ui/palette.cpp $$PWD/../src/ui/theme.cpp
include($$PWD/../src/ui/icones_svg.pri)
HEADERS += $$PWD/../src/ui/icones.h
SOURCES += $$PWD/../src/ui/icones.cpp
HEADERS += $$PWD/../src/ui/composants.h $$PWD/../src/ui/retours.h
SOURCES += $$PWD/../src/ui/composants.cpp $$PWD/../src/ui/retours.cpp
HEADERS += $$PWD/../src/ui/delegues/delegue_etiquettes.h $$PWD/../src/ui/delegues/delegue_pastille.h
SOURCES += $$PWD/../src/ui/delegues/delegue_etiquettes.cpp $$PWD/../src/ui/delegues/delegue_pastille.cpp
HEADERS += $$PWD/../src/ui/dialogues/dialogue_etiquette.h
SOURCES += $$PWD/../src/ui/dialogues/dialogue_etiquette.cpp
HEADERS += $$PWD/../src/ui/dialogues/dialogue_etiquettes.h
SOURCES += $$PWD/../src/ui/dialogues/dialogue_etiquettes.cpp
# Correctif C14 : le dialogue d'une operation pose un ChampMontant sur son champ montant,
# et la barre de filtres sur ses bornes. Meme dependance que tests_ui.pro.
HEADERS += $$PWD/../src/ui/champs/champ_montant.h
SOURCES += $$PWD/../src/ui/champs/champ_montant.cpp
HEADERS += $$PWD/../src/ui/dialogues/dialogue_transaction.h
SOURCES += $$PWD/../src/ui/dialogues/dialogue_transaction.cpp
FORMS += $$PWD/../src/ui/dialogues/dialogue_transaction.ui
HEADERS += $$PWD/../src/ui/modeles/modele_transactions.h
SOURCES += $$PWD/../src/ui/modeles/modele_transactions.cpp
HEADERS += $$PWD/../src/ui/modeles/proxy_transactions.h
SOURCES += $$PWD/../src/ui/modeles/proxy_transactions.cpp
HEADERS += $$PWD/../src/ui/widgets/barre_filtres.h
SOURCES += $$PWD/../src/ui/widgets/barre_filtres.cpp
FORMS += $$PWD/../src/ui/widgets/barre_filtres.ui
HEADERS += $$PWD/../src/ui/widgets/toast.h
SOURCES += $$PWD/../src/ui/widgets/toast.cpp
HEADERS += $$PWD/../src/ui/pages/page_transactions.h
SOURCES += $$PWD/../src/ui/pages/page_transactions.cpp

# Pas de main_tests.cpp ici : il construit une QCoreApplication, et QPixmap exige une
# QGuiApplication (mesure du 13/12/2026). Le fichier de test porte donc son propre
# QTEST_MAIN, comme test_toast.cpp et test_theme.cpp.
SOURCES += $$PWD/test_etiquettes_ui.cpp

# S12 : la page Transactions utilise aussi la boite de saisie rapide.
HEADERS += $$PWD/../src/ui/widgets/dialogue_saisie_rapide.h
SOURCES += $$PWD/../src/ui/widgets/dialogue_saisie_rapide.cpp
