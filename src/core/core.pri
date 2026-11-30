# Liste des fichiers de la couche "core" : tout ce qui fonctionne SANS interface graphique.
# Ce fichier est inclus par Cashflood.pro ET par tests/tests.pro, afin que le code teste
# soit exactement le code livre.
#
# Vide au jalon M0 : chaque module y ajoutera ses fichiers, une fois ceux-ci ecrits.
# Regle : ne lister que des fichiers qui existent deja (sinon : "No rule to make target").

HEADERS += $$PWD/modele/resultat.h
SOURCES += $$PWD/modele/resultat.cpp

HEADERS += \
    $$PWD/modele/type_transaction.h \
    $$PWD/modele/compte.h \
    $$PWD/modele/categorie.h \
    $$PWD/modele/transaction.h \
    $$PWD/modele/budget.h

HEADERS += $$PWD/modele/filtre_transactions.h
SOURCES += $$PWD/modele/filtre_transactions.cpp

HEADERS += $$PWD/donnees/gestionnaire_base.h
SOURCES += $$PWD/donnees/gestionnaire_base.cpp
