# Fichiers de l’interface graphique : fenêtres, pages, dialogues et widgets.
# Les inclusions conditionnelles gardent les modules optionnels facultatifs.

# PrintSupport est facultatif : en son absence, les rapports sont exportés en HTML.
!contains(CONFIG, no_printsupport):qtHaveModule(printsupport) {
    QT += printsupport
    DEFINES += CASHFLOOD_AVEC_PRINTSUPPORT
}

# --- Socle visuel : jetons, composants, icônes et retours ---
# Les icônes SVG sont embarquées par icones_svg.pri lorsque le module est présent.
include($$PWD/icones_svg.pri)

HEADERS += $$PWD/jetons.h
HEADERS += $$PWD/icones.h
SOURCES += $$PWD/icones.cpp
HEADERS += $$PWD/composants.h
SOURCES += $$PWD/composants.cpp
HEADERS += $$PWD/retours.h
SOURCES += $$PWD/retours.cpp
# Les notifications sont déclarées avant la fenêtre qui les installe.
HEADERS += $$PWD/widgets/toast.h
SOURCES += $$PWD/widgets/toast.cpp

# --- Menu et raccourcis clavier
HEADERS += $$PWD/menu.h
SOURCES += $$PWD/menu.cpp

# --- Fenêtre principale et thème ---
# La palette est déclarée avant le thème, qui s’appuie sur ses couleurs.
HEADERS += $$PWD/palette.h
SOURCES += $$PWD/palette.cpp
HEADERS += $$PWD/theme.h
SOURCES += $$PWD/theme.cpp
HEADERS += $$PWD/fenetre_principale.h
SOURCES += $$PWD/fenetre_principale.cpp

# --- Pages ---
HEADERS += $$PWD/pages/page_comptes.h
SOURCES += $$PWD/pages/page_comptes.cpp
HEADERS += $$PWD/pages/page_transactions.h
SOURCES += $$PWD/pages/page_transactions.cpp
# --- Page des catégories ---------------------------
HEADERS += $$PWD/pages/page_categories.h
SOURCES += $$PWD/pages/page_categories.cpp

# --- Modèles de transactions et filtres ------------------------------
HEADERS += $$PWD/modeles/modele_transactions.h
SOURCES += $$PWD/modeles/modele_transactions.cpp
HEADERS += $$PWD/modeles/proxy_transactions.h
SOURCES += $$PWD/modeles/proxy_transactions.cpp
HEADERS += $$PWD/widgets/barre_filtres.h
SOURCES += $$PWD/widgets/barre_filtres.cpp

# --- Navigation principale ---
HEADERS += $$PWD/widgets/barre_navigation.h
SOURCES += $$PWD/widgets/barre_navigation.cpp
HEADERS += $$PWD/widgets/dock.h
SOURCES += $$PWD/widgets/dock.cpp
# L’interrupteur clair/sombre est adapté d’un composant Uiverse de JkHuger (licence MIT).
# Il est peint avec QPainter, sans feuille de style ni animation CSS.
HEADERS += $$PWD/widgets/interrupteur_theme.h
SOURCES += $$PWD/widgets/interrupteur_theme.cpp

# Détection du thème système et choix de l’apparence.
# Deux fichiers, deux roles : le detecteur lit Windows, la carte montre et demande.
HEADERS += $$PWD/widgets/detecteur_theme_systeme.h
SOURCES += $$PWD/widgets/detecteur_theme_systeme.cpp
HEADERS += $$PWD/widgets/choix_theme.h
SOURCES += $$PWD/widgets/choix_theme.cpp

# --- Modèle de la liste des catégories -------------------------
# --- Délégués de rendu des catégories et étiquettes
HEADERS += $$PWD/delegues/delegue_pastille.h
SOURCES += $$PWD/delegues/delegue_pastille.cpp
HEADERS += $$PWD/modeles/modele_categories.h
SOURCES += $$PWD/modeles/modele_categories.cpp

# --- Dialogues ---
HEADERS += $$PWD/dialogues/dialogue_compte.h
SOURCES += $$PWD/dialogues/dialogue_compte.cpp
HEADERS += $$PWD/dialogues/dialogue_suppression_compte.h
SOURCES += $$PWD/dialogues/dialogue_suppression_compte.cpp
# Champ de montant avec validation et message explicite en cas de refus.
HEADERS += $$PWD/champs/champ_montant.h
SOURCES += $$PWD/champs/champ_montant.cpp
HEADERS += $$PWD/dialogues/dialogue_transaction.h
SOURCES += $$PWD/dialogues/dialogue_transaction.cpp
HEADERS += $$PWD/dialogues/dialogue_categorie.h
SOURCES += $$PWD/dialogues/dialogue_categorie.cpp
HEADERS += $$PWD/dialogues/dialogue_suppression_categorie.h
SOURCES += $$PWD/dialogues/dialogue_suppression_categorie.cpp

FORMS += \
    $$PWD/dialogues/dialogue_suppression_compte.ui \
    $$PWD/dialogues/dialogue_compte.ui \
    $$PWD/dialogues/dialogue_transaction.ui \
    $$PWD/pages/page_comptes.ui \
    $$PWD/pages/page_categories.ui \
    $$PWD/dialogues/dialogue_categorie.ui \
    $$PWD/dialogues/dialogue_suppression_categorie.ui

# --- Budgets, récurrences, objectifs et réglages ---------------------------
HEADERS += $$PWD/pages/page_budgets.h
SOURCES += $$PWD/pages/page_budgets.cpp
HEADERS += $$PWD/dialogues/dialogue_budget.h
SOURCES += $$PWD/dialogues/dialogue_budget.cpp
HEADERS += $$PWD/dialogues/dialogue_rapport.h $$PWD/dialogues/generateur_pdf.h
SOURCES += $$PWD/dialogues/dialogue_rapport.cpp $$PWD/dialogues/generateur_pdf.cpp
HEADERS += $$PWD/dialogues/dialogue_recurrence.h
SOURCES += $$PWD/dialogues/dialogue_recurrence.cpp
HEADERS += $$PWD/dialogues/dialogue_objectif.h
SOURCES += $$PWD/dialogues/dialogue_objectif.cpp
HEADERS += $$PWD/dialogues/dialogue_versement.h
SOURCES += $$PWD/dialogues/dialogue_versement.cpp
HEADERS += $$PWD/dialogues/dialogue_parametres.h
SOURCES += $$PWD/dialogues/dialogue_parametres.cpp
FORMS += \
    $$PWD/pages/page_budgets.ui \
    $$PWD/dialogues/dialogue_budget.ui \
    $$PWD/dialogues/dialogue_parametres.ui

# --- Tableau de bord et réglages
# L’accueil est construit en C++ : ses cartes et listes sont plus directes à décrire ainsi
# et ne nécessitent pas de fichier de formulaire généré.
HEADERS += $$PWD/pages/page_tableau_de_bord.h
SOURCES += $$PWD/pages/page_tableau_de_bord.cpp

HEADERS += $$PWD/pages/page_reglages.h
SOURCES += $$PWD/pages/page_reglages.cpp
FORMS += $$PWD/pages/page_reglages.ui

# --- Réinitialisation, sauvegarde et restauration
HEADERS += $$PWD/dialogues/dialogue_reinitialisation.h
SOURCES += $$PWD/dialogues/dialogue_reinitialisation.cpp
HEADERS += $$PWD/dialogues/sauvegarde_base.h
SOURCES += $$PWD/dialogues/sauvegarde_base.cpp

# Import CSV progressif et restauration avec confirmation.
HEADERS += $$PWD/dialogues/dialogue_import_csv.h
SOURCES += $$PWD/dialogues/dialogue_import_csv.cpp
HEADERS += $$PWD/dialogues/dialogue_restauration.h
SOURCES += $$PWD/dialogues/dialogue_restauration.cpp
FORMS += \
    $$PWD/dialogues/dialogue_reinitialisation.ui

# --- Recherche et filtres ---
# Le formulaire et le code de la barre de filtres sont inclus dans cette couche.
FORMS += $$PWD/widgets/barre_filtres.ui

# --- Graphiques du tableau de bord (module facultatif) -------------
# Le .pri decide seul : avec Qt Charts il demande QT += charts et pose le drapeau
# CASHFLOOD_AVEC_GRAPHIQUES ; sans le module il ne compile que l'adaptateur, qui
# repond « indisponible » et fournit la ligne d'explication.
include($$PWD/graphiques/graphiques.pri)

# --- Étiquettes libres ----------------------------
# Les dialogues de saisie et de gestion utilisent un délégué commun pour peindre les étiquettes.
HEADERS += $$PWD/delegues/delegue_etiquettes.h
SOURCES += $$PWD/delegues/delegue_etiquettes.cpp
HEADERS += $$PWD/dialogues/dialogue_etiquette.h
SOURCES += $$PWD/dialogues/dialogue_etiquette.cpp
HEADERS += $$PWD/dialogues/dialogue_etiquettes.h
SOURCES += $$PWD/dialogues/dialogue_etiquettes.cpp

# Assistant de premier lancement
HEADERS += $$PWD/dialogues/dialogue_accueil.h
SOURCES += $$PWD/dialogues/dialogue_accueil.cpp
FORMS += $$PWD/dialogues/dialogue_accueil.ui
# Calendrier thermique et page d’analyse
HEADERS += $$PWD/widgets/calendrier_thermique.h
SOURCES += $$PWD/widgets/calendrier_thermique.cpp
HEADERS += $$PWD/pages/page_analyses.h
SOURCES += $$PWD/pages/page_analyses.cpp

# Palette de commandes native
HEADERS += $$PWD/widgets/catalogue_commandes.h $$PWD/widgets/palette_commandes.h
SOURCES += $$PWD/widgets/catalogue_commandes.cpp $$PWD/widgets/palette_commandes.cpp

# Boîte de saisie rapide
HEADERS += $$PWD/widgets/dialogue_saisie_rapide.h
SOURCES += $$PWD/widgets/dialogue_saisie_rapide.cpp
