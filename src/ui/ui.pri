# Liste des fichiers de l'interface graphique (couche "ui").
# Chaque module ajoute ici ses pages et ses dialogues.

HEADERS += $$PWD/fenetre_principale.h
SOURCES += $$PWD/fenetre_principale.cpp

FORMS += \
    $$PWD/dialogues/dialogue_suppression_compte.ui \
    $$PWD/dialogues/dialogue_compte.ui \
    $$PWD/pages/page_comptes.ui
