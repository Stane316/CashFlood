# Point d’entrée des fonctionnalités additionnelles.
# Chaque module additionnel est inclus ici à partir de son fichier .pri :
#   include($$PWD/<nom>/<nom>.pri)
#
# Export des transactions affichées au format CSV.
# Tout module Qt facultatif doit être protégé par qtHaveModule(...).

include($$PWD/export_csv/export_csv.pri)

# Analyse des fichiers CSV sans dépendance Qt supplémentaire.
include($$PWD/import_csv/import_csv.pri)
