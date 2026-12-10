# Liste des fichiers de l'interface graphique (couche "ui").
# Chaque module ajoute ici ses pages et ses dialogues.

# S16 : PDF optionnel, avec repli HTML autonome si Qt PrintSupport est absent.
!contains(CONFIG, no_printsupport):qtHaveModule(printsupport) {
    QT += printsupport
    DEFINES += CASHFLOOD_AVEC_PRINTSUPPORT
}

# --- Socle visuel (M8-U) : jetons, composants, icones, retours ---
# Lot 1, sprint 02 : les icones sont des SVG Lucide embarques (icones_svg.pri pose
# QT += svg, le drapeau CASHFLOOD_AVEC_ICONES_SVG et la ressource icones.qrc).
include($$PWD/icones_svg.pri)

HEADERS += $$PWD/jetons.h
HEADERS += $$PWD/icones.h
SOURCES += $$PWD/icones.cpp
HEADERS += $$PWD/composants.h
SOURCES += $$PWD/composants.cpp
HEADERS += $$PWD/retours.h
SOURCES += $$PWD/retours.cpp
# Sprint 07 (N-6) : les notifications ephemeres. Le widget AVANT la fenetre : elle le pose.
HEADERS += $$PWD/widgets/toast.h
SOURCES += $$PWD/widgets/toast.cpp

# --- Menu et raccourcis (M8-U U-5/U-6, lot M8U_MENUS) -- CRLF : fichier -text
HEADERS += $$PWD/menu.h
SOURCES += $$PWD/menu.cpp

# --- Assemblage (M8) : la fenetre et le theme ---
# La palette AVANT le theme : theme.cpp lit palette.cpp (sprint 01 du Lot 1).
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
# --- Page des categories (M3-U1 a U6, lot L5) ---------------------------
HEADERS += $$PWD/pages/page_categories.h
SOURCES += $$PWD/pages/page_categories.cpp

# --- Modeles et filtres (M4-U5/U6, lot L3) ------------------------------
HEADERS += $$PWD/modeles/modele_transactions.h
SOURCES += $$PWD/modeles/modele_transactions.cpp
HEADERS += $$PWD/modeles/proxy_transactions.h
SOURCES += $$PWD/modeles/proxy_transactions.cpp
HEADERS += $$PWD/widgets/barre_filtres.h
SOURCES += $$PWD/widgets/barre_filtres.cpp

# --- Barre de navigation du bas (M8-U design I, S8a) ---
HEADERS += $$PWD/widgets/barre_navigation.h
SOURCES += $$PWD/widgets/barre_navigation.cpp
HEADERS += $$PWD/widgets/dock.h
SOURCES += $$PWD/widgets/dock.cpp
# Correctif 11 : l'interrupteur anime clair / sombre de l'en-tete (composant Uiverse de
# JkHuger, MIT). Il peint tout au QPainter : aucune feuille, aucune animation CSS.
HEADERS += $$PWD/widgets/interrupteur_theme.h
SOURCES += $$PWD/widgets/interrupteur_theme.cpp

# Sprint 05 (10/12) : la detection du theme systeme et la carte de choix d'apparence.
# Deux fichiers, deux roles : le detecteur lit Windows, la carte montre et demande.
HEADERS += $$PWD/widgets/detecteur_theme_systeme.h
SOURCES += $$PWD/widgets/detecteur_theme_systeme.cpp
HEADERS += $$PWD/widgets/choix_theme.h
SOURCES += $$PWD/widgets/choix_theme.cpp

# --- Modele de la liste des categories (lot L5) -------------------------
# --- Delegues de rendu (BO-3, BO3-02) : la pastille dans les listes deroulantes
HEADERS += $$PWD/delegues/delegue_pastille.h
SOURCES += $$PWD/delegues/delegue_pastille.cpp
HEADERS += $$PWD/modeles/modele_categories.h
SOURCES += $$PWD/modeles/modele_categories.cpp

# --- Dialogues ---
HEADERS += $$PWD/dialogues/dialogue_compte.h
SOURCES += $$PWD/dialogues/dialogue_compte.cpp
HEADERS += $$PWD/dialogues/dialogue_suppression_compte.h
SOURCES += $$PWD/dialogues/dialogue_suppression_compte.cpp
# Correctif C14 : le champ de montant (chiffres seulement, message en cas de refus).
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

# --- Budgets et reglages (M5, etage U, lot L8) ---------------------------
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

# --- Reglages (M5-U-2, lot L9) -- CRLF : fichier -text (.gitattributes 3)
# BO-8 (S9b) : l'ecran d'accueil. Pas de .ui : trois cartes et deux listes se decrivent plus
# courtement en code, et cela evite un en-tete genere de plus a nettoyer.
HEADERS += $$PWD/pages/page_tableau_de_bord.h
SOURCES += $$PWD/pages/page_tableau_de_bord.cpp

HEADERS += $$PWD/pages/page_reglages.h
SOURCES += $$PWD/pages/page_reglages.cpp
FORMS += $$PWD/pages/page_reglages.ui

# --- Reinitialisation et sauvegarde (M7-U, lot M7U) ----- CRLF : fichier -text
HEADERS += $$PWD/dialogues/dialogue_reinitialisation.h
SOURCES += $$PWD/dialogues/dialogue_reinitialisation.cpp
HEADERS += $$PWD/dialogues/sauvegarde_base.h
SOURCES += $$PWD/dialogues/sauvegarde_base.cpp

# S14 : import CSV progressif et restauration à deux confirmations.
HEADERS += $$PWD/dialogues/dialogue_import_csv.h
SOURCES += $$PWD/dialogues/dialogue_import_csv.cpp
HEADERS += $$PWD/dialogues/dialogue_restauration.h
SOURCES += $$PWD/dialogues/dialogue_restauration.cpp
FORMS += \
    $$PWD/dialogues/dialogue_reinitialisation.ui

# --- Recherche et filtres (M6) : etape U1, seulement la maquette ---
# HEADERS et SOURCES seront ajoutes par l'etape U2 (barre_filtres.h/.cpp n'existent pas encore).
FORMS += $$PWD/widgets/barre_filtres.ui

# --- BO-1 (S11a) : les graphiques du tableau de bord, sous garde -------------
# Le .pri decide seul : avec Qt Charts il demande QT += charts et pose le drapeau
# CASHFLOOD_AVEC_GRAPHIQUES ; sans le module il ne compile que l'adaptateur, qui
# repond « indisponible » et fournit la ligne d'explication.
include($$PWD/graphiques/graphiques.pri)

# --- BO-3 (sprint 08) : les etiquettes libres ----------------------------
# Trois fichiers neufs, aucun .ui : le dialogue de saisie d'une etiquette, celui de gestion,
# et le delegue qui peint les puces du tableau.
HEADERS += $$PWD/delegues/delegue_etiquettes.h
SOURCES += $$PWD/delegues/delegue_etiquettes.cpp
HEADERS += $$PWD/dialogues/dialogue_etiquette.h
SOURCES += $$PWD/dialogues/dialogue_etiquette.cpp
HEADERS += $$PWD/dialogues/dialogue_etiquettes.h
SOURCES += $$PWD/dialogues/dialogue_etiquettes.cpp

# S09 : assistant de premier lancement
HEADERS += $$PWD/dialogues/dialogue_accueil.h
SOURCES += $$PWD/dialogues/dialogue_accueil.cpp
FORMS += $$PWD/dialogues/dialogue_accueil.ui
# S10 : calendrier thermique dessiné
HEADERS += $$PWD/widgets/calendrier_thermique.h
SOURCES += $$PWD/widgets/calendrier_thermique.cpp
HEADERS += $$PWD/pages/page_analyses.h
SOURCES += $$PWD/pages/page_analyses.cpp

# S11 : palette de commandes native
HEADERS += $$PWD/widgets/catalogue_commandes.h $$PWD/widgets/palette_commandes.h
SOURCES += $$PWD/widgets/catalogue_commandes.cpp $$PWD/widgets/palette_commandes.cpp

# S12 : boite native
HEADERS += $$PWD/widgets/dialogue_saisie_rapide.h
SOURCES += $$PWD/widgets/dialogue_saisie_rapide.cpp
