# Bonus BO-2 — export CSV des transactions (S10a).
#
# Un bonus tient dans UN dossier, avec SON .pri, et s'ajoute par UNE ligne dans bonus.pri :
# c'est la regle ecrite dans src/bonus/bonus.pri depuis le premier jour. Retirer le bonus =
# retirer la ligne et le dossier.
#
# Aucun module Qt optionnel ici : seulement QtCore (QString, QFile, QSaveFile, QTextStream).
# Rien a proteger par qtHaveModule(...), donc aucun risque R-2.
#
# Le fichier est compile par l'application (Cashflood.pro inclut bonus.pri), par les tests
# (tests.pro inclut bonus.pri) et par les outils (src/outils/*, qui incluent bonus.pri aussi).

# Le dossier du bonus dans le chemin de recherche : `#include "export_csv.h"` marche
# depuis n'importe ou (tests, outils, application), comme `#include "core/..."`.
INCLUDEPATH += $$PWD

HEADERS += $$PWD/export_csv.h
SOURCES += $$PWD/export_csv.cpp
