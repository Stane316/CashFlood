// ----------------------------------------------------------------------------
// progression_budget.h
// Rôle    : le suivi d'un budget sur une periode ; rien n'est stocke, la depense est recalculee.
// Module  : M5 (budgets)
// Auteur  : Stane            Date : 26/11/2026
// ----------------------------------------------------------------------------
#ifndef PROGRESSION_BUDGET_H
#define PROGRESSION_BUDGET_H

#include "budget.h"
#include "periode_budgetaire.h"

// Le suivi d'un budget sur une periode. Rien n'est stocke : "depense" est recalculee depuis
// les transactions a chaque affichage, donc toujours exacte.
struct ProgressionBudget
{
    Budget budget;
    PeriodeBudgetaire periode;
    qint64 depense = 0;

    // plafond - depense : peut etre NEGATIF (budget depasse).
    qint64 reste() const;

    // depense * 100 / plafond, arrondi a l'entier le plus proche (0,5 vers le haut).
    int pourcentage() const;

    // Vrai seulement si la depense est STRICTEMENT superieure au plafond.
    bool est_depasse() const;
};

#endif // PROGRESSION_BUDGET_H
