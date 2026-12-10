# Point d'entree des fonctionnalites additionnelles (bonus).
# Vide pour le MVP. Chaque bonus retenu ajoutera ici une ligne :
#   include($$PWD/<nom>/<nom>.pri)
#
# BO-2 (S10a, 08/12/2026) : l'export CSV des transactions affichees.
# Ne jamais y mettre de module Qt optionnel sans garde qtHaveModule(...) (risque R-2).

include($$PWD/export_csv/export_csv.pri)

# S14 — analyse CSV pur pour l’import, sans nouvelle dépendance Qt.
include($$PWD/import_csv/import_csv.pri)
