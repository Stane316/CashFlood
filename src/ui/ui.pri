# Liste des fichiers de l'interface graphique (couche "ui").
# Chaque module ajoute ici ses pages et ses dialogues.

# --- Socle visuel (M8-U) : jetons, composants, icones, retours ---
HEADERS += $$PWD/jetons.h
HEADERS += $$PWD/icones.h
SOURCES += $$PWD/icones.cpp
HEADERS += $$PWD/composants.h
SOURCES += $$PWD/composants.cpp
HEADERS += $$PWD/retours.h
SOURCES += $$PWD/retours.cpp

# --- Assemblage (M8) : la fenetre et le theme ---
HEADERS += $$PWD/theme.h
SOURCES += $$PWD/theme.cpp
HEADERS += $$PWD/fenetre_principale.h
SOURCES += $$PWD/fenetre_principale.cpp

# --- Pages ---
HEADERS += $$PWD/pages/page_comptes.h
SOURCES += $$PWD/pages/page_comptes.cpp
HEADERS += $$PWD/pages/page_transactions.h
SOURCES += $$PWD/pages/page_transactions.cpp

# --- Modeles et filtres (M4-U5/U6, lot L3) ------------------------------
HEADERS += $$PWD/modeles/modele_transactions.h
SOURCES += $$PWD/modeles/modele_transactions.cpp
HEADERS += $$PWD/modeles/proxy_transactions.h
SOURCES += $$PWD/modeles/proxy_transactions.cpp
HEADERS += $$PWD/widgets/barre_filtres.h
SOURCES += $$PWD/widgets/barre_filtres.cpp

# --- Dialogues ---
HEADERS += $$PWD/dialogues/dialogue_compte.h
SOURCES += $$PWD/dialogues/dialogue_compte.cpp
HEADERS += $$PWD/dialogues/dialogue_suppression_compte.h
SOURCES += $$PWD/dialogues/dialogue_suppression_compte.cpp
HEADERS += $$PWD/dialogues/dialogue_transaction.h
SOURCES += $$PWD/dialogues/dialogue_transaction.cpp

FORMS += \
    $$PWD/dialogues/dialogue_suppression_compte.ui \
    $$PWD/dialogues/dialogue_compte.ui \
    $$PWD/dialogues/dialogue_transaction.ui \
    $$PWD/pages/page_comptes.ui
# --- Recherche et filtres (M6) : etape U1, seulement la maquette ---
# HEADERS et SOURCES seront ajoutes par l'etape U2 (barre_filtres.h/.cpp n'existent pas encore).
FORMS += $$PWD/widgets/barre_filtres.ui
