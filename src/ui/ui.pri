# Liste des fichiers de l'interface graphique (couche "ui").
# Chaque module ajoute ici ses pages et ses dialogues.

HEADERS += $$PWD/fenetre_principale.h
SOURCES += $$PWD/fenetre_principale.cpp

FORMS += \
    $$PWD/dialogues/dialogue_suppression_compte.ui \
    $$PWD/dialogues/dialogue_compte.ui \
    $$PWD/pages/page_comptes.ui
# --- Recherche et filtres (M6) : etape U1, seulement la maquette ---
# HEADERS et SOURCES seront ajoutes par l'etape U2 (barre_filtres.h/.cpp n'existent pas encore).
FORMS += $$PWD/widgets/barre_filtres.ui
