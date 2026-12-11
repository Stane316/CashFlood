# ---------------------------------------------------------------------------
# core.pri — modèle métier, accès SQLite et services sans interface graphique.
# Inclus par l’application et par tests/tests.pro afin que ces cibles partagent
# les mêmes fichiers métier et d’accès aux données.
#
# Règles de maintenance de cette liste :
#   1. Chaque fichier source est déclaré une seule fois pour éviter les doublons
#      à l’édition des liens et les conflits de génération de Makefile.
#   2. Tout fichier compilé doit figurer ici, sinon ses symboles ne seront pas liés.
#   3. Ne référencer que des fichiers qui existent.
#   4. Garder une entrée par ligne pour faciliter la revue et la résolution des conflits.
#
# Après une modification, relancer QMake puis construire l’application et les tests.
# ---------------------------------------------------------------------------

# --- Modèle métier (structures et règles indépendantes de l’interface) -----------------------------------------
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
# --- Objectifs d’épargne et versements ----------------------
HEADERS += $$PWD/modele/objectif_epargne.h
HEADERS += $$PWD/modele/versement_epargne.h
HEADERS += $$PWD/donnees/depot_objectif_epargne.h
SOURCES += $$PWD/donnees/depot_objectif_epargne.cpp
HEADERS += $$PWD/services/service_epargne.h
SOURCES += $$PWD/services/service_epargne.cpp
# --- Palette des catégories (règles métier, sans interface) ----
HEADERS += $$PWD/modele/palette_categories.h
SOURCES += $$PWD/modele/palette_categories.cpp

# --- Étiquettes libres et progression du schéma ------------------------
HEADERS += $$PWD/modele/etiquette.h
HEADERS += $$PWD/donnees/depot_etiquette.h
SOURCES += $$PWD/donnees/depot_etiquette.cpp
HEADERS += $$PWD/services/service_etiquette.h
SOURCES += $$PWD/services/service_etiquette.cpp
SOURCES += $$PWD/modele/resultat.cpp
SOURCES += $$PWD/modele/filtre_transactions.cpp
SOURCES += $$PWD/modele/periode_budgetaire.cpp
SOURCES += $$PWD/modele/progression_budget.cpp

# --- Normalisation partagée du texte de recherche --------
HEADERS += $$PWD/texte_recherche.h
SOURCES += $$PWD/texte_recherche.cpp

# --- Mise en forme partagée des montants ----------
HEADERS += $$PWD/formatage_montant.h
SOURCES += $$PWD/formatage_montant.cpp
HEADERS += $$PWD/variation_periode.h
SOURCES += $$PWD/variation_periode.cpp

# --- Comparaison des noms sans distinction de casse ni d’accents ---------------
HEADERS += $$PWD/texte.h
SOURCES += $$PWD/texte.cpp

# --- Connexion SQLite et gestion du schéma ----------------------
HEADERS += $$PWD/donnees/gestionnaire_base.h
SOURCES += $$PWD/donnees/gestionnaire_base.cpp

# --- Dépôt des comptes ----------------------------------------------
HEADERS += $$PWD/donnees/depot_compte.h
SOURCES += $$PWD/donnees/depot_compte.cpp

# --- Dépôt des catégories -------------------------------------------
HEADERS += $$PWD/donnees/depot_categorie.h
SOURCES += $$PWD/donnees/depot_categorie.cpp

# --- Dépôts des transactions et récurrences -----------------------------------------
HEADERS += $$PWD/donnees/depot_transaction.h
SOURCES += $$PWD/donnees/depot_transaction.cpp
HEADERS += $$PWD/donnees/depot_recurrence.h
SOURCES += $$PWD/donnees/depot_recurrence.cpp

# --- Dépôt des paramètres ---------------------------------------------
HEADERS += $$PWD/donnees/depot_parametre.h
SOURCES += $$PWD/donnees/depot_parametre.cpp

# --- Service des comptes --------------------------------------------
HEADERS += $$PWD/services/service_compte.h
SOURCES += $$PWD/services/service_compte.cpp

# --- Service des catégories -----------------------------------------
HEADERS += $$PWD/services/service_categorie.h
SOURCES += $$PWD/services/service_categorie.cpp

  # --- Service des transactions ----------------------------------------
  HEADERS += $$PWD/services/service_transaction.h
  SOURCES += $$PWD/services/service_transaction.cpp
HEADERS += $$PWD/services/service_recurrence.h
SOURCES += $$PWD/services/service_recurrence.cpp

# --- Service des paramètres ---
HEADERS += $$PWD/services/service_parametres.h
SOURCES += $$PWD/services/service_parametres.cpp

# --- Dépôt des budgets --------------------------------
HEADERS += $$PWD/donnees/depot_budget.h
SOURCES += $$PWD/donnees/depot_budget.cpp

# --- Services des budgets et rapports ------------------------------
HEADERS += $$PWD/services/service_budget.h
SOURCES += $$PWD/services/service_budget.cpp
HEADERS += $$PWD/services/service_rapport.h
SOURCES += $$PWD/services/service_rapport.cpp

# --- Sauvegarde et restauration des données -------------------
HEADERS += $$PWD/services/service_donnees.h
SOURCES += $$PWD/services/service_donnees.cpp

# Inspection et restauration contrôlée des sauvegardes SQLite.
HEADERS += $$PWD/services/service_restauration.h
SOURCES += $$PWD/services/service_restauration.cpp

# --- Contexte de l’application (références vers les services) ------
# Une structure seule : aucun .cpp, elle ne cree rien et ne possede rien.
HEADERS += $$PWD/contexte_application.h

# Données reproductibles pour les profils de démonstration
HEADERS += $$PWD/services/plan_demo.h
SOURCES += $$PWD/services/plan_demo.cpp
HEADERS += $$PWD/services/service_demo.h
SOURCES += $$PWD/services/service_demo.cpp

# Valeurs agrégées par jour
HEADERS += $$PWD/modele/depense_jour.h
# Calculs métier d’analyse
HEADERS += $$PWD/services/service_analyses.h
SOURCES += $$PWD/services/service_analyses.cpp
HEADERS += $$PWD/modele/activite_jour.h

# Analyseur de saisie indépendant de l’interface
HEADERS += $$PWD/modele/analyseur_saisie.h
SOURCES += $$PWD/modele/analyseur_saisie.cpp
