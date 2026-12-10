# ---------------------------------------------------------------------------
# core.pri — la couche « core » : tout ce qui fonctionne SANS interface.
# Inclus par Cashflood.pro ET par tests/tests.pro : le code teste est donc
# exactement le code livre.
#
# Quatre regles, apprises le 02/12/2026 (27 erreurs de liaison en une passe) :
#   1. Un fichier n'apparait qu'UNE seule fois. Deux fois => « multiple
#      definition of ... » a l'edition de liens, et « overriding recipe for
#      target moc_xxx.cpp » au moment de la generation du Makefile.
#   2. Un fichier ABSENT de cette liste => « undefined reference to ... » dans
#      tous les fichiers qui l'appellent. La liste doit correspondre exactement
#      aux fichiers du disque.
#   3. Ne lister que des fichiers qui existent deja, sinon :
#      « No rule to make target ... ».
#   4. Une entree par ligne, sans caractere de continuation a la fin : une ligne
#      oubliee se voit a l'oeil, et un conflit Git se resout ligne par ligne au
#      lieu de casser silencieusement toute la suite de la liste.
#
# Controle automatique : tools/verifier_pri.ps1 (doublons / manquants / oublis).
# ---------------------------------------------------------------------------

# --- M1 : modele (structures pures) -----------------------------------------
HEADERS += $$PWD/modele/resultat.h
HEADERS += $$PWD/modele/type_transaction.h
HEADERS += $$PWD/modele/compte.h
HEADERS += $$PWD/modele/categorie.h
HEADERS += $$PWD/modele/transaction.h
HEADERS += $$PWD/modele/recurrence.h
SOURCES += $$PWD/modele/recurrence.cpp
HEADERS += $$PWD/modele/budget.h
HEADERS += $$PWD/modele/filtre_transactions.h
HEADERS += $$PWD/modele/periode_budgetaire.h
HEADERS += $$PWD/modele/alerte_budget.h
HEADERS += $$PWD/modele/progression_budget.h
# --- S13 : objectifs et versements explicites d'épargne ----------------------
HEADERS += $$PWD/modele/objectif_epargne.h
HEADERS += $$PWD/modele/versement_epargne.h
HEADERS += $$PWD/donnees/depot_objectif_epargne.h
SOURCES += $$PWD/donnees/depot_objectif_epargne.cpp
HEADERS += $$PWD/services/service_epargne.h
SOURCES += $$PWD/services/service_epargne.cpp
# --- BO-3 : palette des couleurs de categories (noyau, sans interface) ----
HEADERS += $$PWD/modele/palette_categories.h
SOURCES += $$PWD/modele/palette_categories.cpp

# --- BO-3 : etiquettes libres (sprint 08, schema v4) ------------------------
HEADERS += $$PWD/modele/etiquette.h
HEADERS += $$PWD/donnees/depot_etiquette.h
SOURCES += $$PWD/donnees/depot_etiquette.cpp
HEADERS += $$PWD/services/service_etiquette.h
SOURCES += $$PWD/services/service_etiquette.cpp
SOURCES += $$PWD/modele/resultat.cpp
SOURCES += $$PWD/modele/filtre_transactions.cpp
SOURCES += $$PWD/modele/periode_budgetaire.cpp
SOURCES += $$PWD/modele/progression_budget.cpp

# --- M6-T1 : outil partage de la recherche par texte (EX-R1, PQ-1) --------
HEADERS += $$PWD/texte_recherche.h
SOURCES += $$PWD/texte_recherche.cpp

# --- M2-U0 : outil partage, mise en forme des montants (RT-02, E4) ----------
HEADERS += $$PWD/formatage_montant.h
SOURCES += $$PWD/formatage_montant.cpp
HEADERS += $$PWD/variation_periode.h
SOURCES += $$PWD/variation_periode.cpp

# --- M2 / M3 : comparaison des noms, casse et accents ignores ---------------
HEADERS += $$PWD/texte.h
SOURCES += $$PWD/texte.cpp

# --- M1 : acces a la base (une seule connexion, RT-13) ----------------------
HEADERS += $$PWD/donnees/gestionnaire_base.h
SOURCES += $$PWD/donnees/gestionnaire_base.cpp

# --- M2-D : depot des comptes ----------------------------------------------
HEADERS += $$PWD/donnees/depot_compte.h
SOURCES += $$PWD/donnees/depot_compte.cpp

# --- M3-D : depot des categories -------------------------------------------
HEADERS += $$PWD/donnees/depot_categorie.h
SOURCES += $$PWD/donnees/depot_categorie.cpp

# --- M4-D : depot des transactions -----------------------------------------
HEADERS += $$PWD/donnees/depot_transaction.h
SOURCES += $$PWD/donnees/depot_transaction.cpp
HEADERS += $$PWD/donnees/depot_recurrence.h
SOURCES += $$PWD/donnees/depot_recurrence.cpp

# --- M5-R : depot des reglages ---------------------------------------------
HEADERS += $$PWD/donnees/depot_parametre.h
SOURCES += $$PWD/donnees/depot_parametre.cpp

# --- M2-S : service des comptes --------------------------------------------
HEADERS += $$PWD/services/service_compte.h
SOURCES += $$PWD/services/service_compte.cpp

# --- M3-S : service des categories -----------------------------------------
HEADERS += $$PWD/services/service_categorie.h
SOURCES += $$PWD/services/service_categorie.cpp

  # --- M4-S : service des transactions ----------------------------------------
  HEADERS += $$PWD/services/service_transaction.h
  SOURCES += $$PWD/services/service_transaction.cpp
HEADERS += $$PWD/services/service_recurrence.h
SOURCES += $$PWD/services/service_recurrence.cpp

# --- M5-R : service des reglages -------------------------------------------
HEADERS += $$PWD/services/service_parametres.h
SOURCES += $$PWD/services/service_parametres.cpp

# --- M5-D : depot des budgets (etapes D1-D2) --------------------------------
HEADERS += $$PWD/donnees/depot_budget.h
SOURCES += $$PWD/donnees/depot_budget.cpp

# --- M5-S : service des budgets (etapes S1-S2) ------------------------------
HEADERS += $$PWD/services/service_budget.h
SOURCES += $$PWD/services/service_budget.cpp
HEADERS += $$PWD/services/service_rapport.h
SOURCES += $$PWD/services/service_rapport.cpp

# --- M7-S : reinitialisation et sauvegarde (etapes S1-S2) -------------------
HEADERS += $$PWD/services/service_donnees.h
SOURCES += $$PWD/services/service_donnees.cpp

# S14 : inspection et restauration contrôlée de sauvegardes SQLite.
HEADERS += $$PWD/services/service_restauration.h
SOURCES += $$PWD/services/service_restauration.cpp

# --- M8-ASM : contexte d'application (structure de pointeurs, RT-13) ------
# Une structure seule : aucun .cpp, elle ne cree rien et ne possede rien.
HEADERS += $$PWD/contexte_application.h

# S09 : plan reproductible (travail en cours)
HEADERS += $$PWD/services/plan_demo.h
SOURCES += $$PWD/services/plan_demo.cpp
HEADERS += $$PWD/services/service_demo.h
SOURCES += $$PWD/services/service_demo.cpp

# S10 : valeurs agregees par jour
HEADERS += $$PWD/modele/depense_jour.h
# S10 : calculs purs d'analyse
HEADERS += $$PWD/services/service_analyses.h
SOURCES += $$PWD/services/service_analyses.cpp
HEADERS += $$PWD/modele/activite_jour.h

# S12 : analyseur pur
HEADERS += $$PWD/modele/analyseur_saisie.h
SOURCES += $$PWD/modele/analyseur_saisie.cpp
