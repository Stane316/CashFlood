# ---------------------------------------------------------------------------
# graphiques.pri — BO-1, les graphiques sous garde (S11a)
#
# Qt Charts n'appartient PAS a qtbase : une installation de Qt 5.12.12 faite
# sans le module (`--modules qtcharts`) ne le contient pas. Ecrire QT += charts
# dans ce cas ne configure plus le projet du tout — c'est le risque R-2 du
# Dossier 01, et c'est exactement ce qui ne doit pas arriver chez le professeur.
#
# La regle est donc ecrite ICI, une seule fois :
#   - le module est la   -> QT += charts et DEFINES += CASHFLOOD_AVEC_GRAPHIQUES,
#                           les fichiers qui dessinent sont compiles ;
#   - il n'est pas la    -> aucun fichier de graphique n'est compile, et le
#                           produit affiche une ligne d'explication a la place.
#
# Ce .pri est inclus par ui.pri (l'application) et par tests_pastilles.pro (le
# projet de tests qui porte un main() multi-classes) : les deux voient donc
# EXACTEMENT le meme drapeau, et un test ne peut pas affirmer autre chose que ce
# que l'application fait.
# ---------------------------------------------------------------------------

!contains(CONFIG, no_charts):qtHaveModule(charts) {
    QT += charts
    DEFINES += CASHFLOOD_AVEC_GRAPHIQUES

    HEADERS += $$PWD/vue_graphiques.h $$PWD/pourcentage_s22.h
    SOURCES += $$PWD/vue_graphiques.cpp
}

# L'adaptateur est compile DANS LES DEUX CAS : c'est lui qui repond « disponible »
# ou non et qui porte la ligne d'explication. Son corps est entierement sous
# #ifdef ; hors du module, il ne cite QtCharts nulle part.
HEADERS += $$PWD/graphiques.h
SOURCES += $$PWD/graphiques.cpp
