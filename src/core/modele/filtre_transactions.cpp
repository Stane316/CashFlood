// ----------------------------------------------------------------------------
// filtre_transactions.cpp
// Rôle    : les deux operations du filtre : comparer une operation aux criteres, et decrire le
//           filtre.
// Module  : M6 (recherche et filtres)
// Auteur  : Stane            Date : 26/11/2026
// ----------------------------------------------------------------------------
#include "filtre_transactions.h"

bool FiltreTransactions::est_vide() const
{
    // trimmed() : un texte fait uniquement d'espaces ne doit pas compter comme un critere.
    return texte.trimmed().isEmpty()
        && compte_id == 0
        && categorie_id == 0
        && etiquette_id == 0
        && type == TypeFiltre::tous
        && !date_min.isValid()
        && !date_max.isValid()
        && montant_min == 0
        && montant_max == 0;
}
