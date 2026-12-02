# Liste des fichiers de la couche "core" : tout ce qui fonctionne SANS interface graphique.
# Ce fichier est inclus par Cashflood.pro ET par tests/tests.pro, afin que le code teste
# soit exactement le code livre.
#
# Regle : ne lister que des fichiers qui existent deja (sinon : "No rule to make target").

# --- Modele (M1) ---
HEADERS += \
    $$PWD/modele/resultat.h \
    $$PWD/modele/type_transaction.h \
    $$PWD/modele/compte.h \
    $$PWD/modele/categorie.h \
    $$PWD/modele/transaction.h \
    $$PWD/modele/budget.h \
    $$PWD/modele/filtre_transactions.h \
    $$PWD/modele/periode_budgetaire.h \
    $$PWD/modele/progression_budget.h

SOURCES += \
    $$PWD/modele/resultat.cpp \
    $$PWD/modele/filtre_transactions.cpp \
    $$PWD/modele/periode_budgetaire.cpp \
    $$PWD/modele/progression_budget.cpp

# --- Outils partages (M2, etape U0) : mise en forme des montants (RT-02, E4) ---
HEADERS += $$PWD/formatage_montant.h
SOURCES += $$PWD/formatage_montant.cpp

# --- Donnees (M1) ---
HEADERS += $$PWD/donnees/gestionnaire_base.h
SOURCES += $$PWD/donnees/gestionnaire_base.cpp

# --- Donnees (M3) : depot des categories ---
HEADERS += $$PWD/donnees/depot_categorie.h
SOURCES += $$PWD/donnees/depot_categorie.cpp

# --- Reinitialisation / parametres (M5) ---
HEADERS += $$PWD/donnees/depot_parametre.h
SOURCES += $$PWD/donnees/depot_parametre.cpp

# --- Services (M5) : reglages et regles ---
HEADERS += $$PWD/services/service_parametres.h
SOURCES += $$PWD/services/service_parametres.cpp

# --- Donnees (M2) : depot des comptes ---
HEADERS += $$PWD/donnees/depot_compte.h
SOURCES += $$PWD/donnees/depot_compte.cpp

# --- Services (M2) : comptes ---
HEADERS += $$PWD/services/service_compte.h
SOURCES += $$PWD/services/service_compte.cpp

# --- Donnees (M4) : depot des transactions ---
HEADERS += $$PWD/donnees/depot_transaction.h
SOURCES += $$PWD/donnees/depot_transaction.cpp

# --- Services (M3) : regles des categories ---
HEADERS += $$PWD/services/service_categorie.h
SOURCES += $$PWD/services/service_categorie.cpp

# --- Socle : comparaison des noms (casse et accents ignores) ---
HEADERS += $$PWD/texte.h
SOURCES += $$PWD/texte.cpp

# --- Services (M4) : regles metier des transactions ---
HEADERS += $$PWD/services/service_transaction.h
SOURCES += $$PWD/services/service_transaction.cpp
