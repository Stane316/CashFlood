// ----------------------------------------------------------------------------
// progression_budget.cpp
// Rôle    : implementation de progression_budget.h : pourcentage, reste, etat du budget.
// Module  : M5 (budgets)
// Auteur  : Stane            Date : 26/11/2026
// ----------------------------------------------------------------------------
#include "progression_budget.h"

qint64 ProgressionBudget::reste() const
{
    return budget.plafond - depense;
}

int ProgressionBudget::pourcentage() const
{
    // Un plafond nul n'existe pas en base (CHECK plafond > 0) ; on evite quand meme une
    // division par zero si une valeur par defaut non remplie arrive ici.
    if (budget.plafond <= 0) {
        return 0;
    }

    // La division entiere COUPE au lieu d'arrondir. Ajouter la moitie du diviseur avant de
    // diviser donne l'arrondi au plus proche, sans nombre a virgule (RT-01).
    return static_cast<int>((depense * 100 + budget.plafond / 2) / budget.plafond);
}

bool ProgressionBudget::est_depasse() const
{
    return depense > budget.plafond;
}
