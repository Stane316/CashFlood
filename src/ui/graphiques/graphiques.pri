# ---------------------------------------------------------------------------
# graphiques.pri — intégration conditionnelle de Qt Charts.
#
# Qt Charts n’appartient pas à Qt Base. Si le module est absent, une déclaration
# directe `QT += charts` ferait échouer QMake; le test de disponibilité l’évite.
#
# Cette règle est centralisée ici :
#   - le module est la   -> QT += charts et DEFINES += CASHFLOOD_AVEC_GRAPHIQUES,
#                           les fichiers qui dessinent sont compiles ;
#   - il n'est pas la    -> aucun fichier de graphique n'est compile, et le
#                           produit affiche une ligne d'explication a la place.
#
# Ce fichier est inclus par ui.pri et par tests_pastilles.pro afin que
# l’application et les tests utilisent les mêmes options et définitions.
#
#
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
