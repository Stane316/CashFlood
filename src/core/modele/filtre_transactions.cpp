#include "filtre_transactions.h"

bool FiltreTransactions::est_vide() const
{
    // trimmed() : un texte fait uniquement d'espaces ne doit pas compter comme un critere.
    return texte.trimmed().isEmpty()
        && compte_id == 0
        && categorie_id == 0
        && type == TypeFiltre::tous
        && !date_min.isValid()
        && !date_max.isValid()
        && montant_min == 0
        && montant_max == 0;
}
