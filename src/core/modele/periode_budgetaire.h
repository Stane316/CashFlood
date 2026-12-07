// ----------------------------------------------------------------------------
// periode_budgetaire.h
// Rôle    : une periode de suivi d'un budget : un « mois » qui commence au jour choisi (1 a 28).
// Module  : M5 (budgets)
// Auteur  : Stane            Date : 26/11/2026
// ----------------------------------------------------------------------------
#ifndef PERIODE_BUDGETAIRE_H
#define PERIODE_BUDGETAIRE_H

#include <QDate>

// Une periode de suivi d'un budget : un "mois" qui commence au jour J choisi par l'utilisateur
// (1 a 28). Avec J = 1, on retrouve le mois calendaire.
class PeriodeBudgetaire
{
public:
    // Periode invalide (debut et fin invalides) : sert de valeur "pas encore calculee".
    PeriodeBudgetaire() = default;

    // Fabrique la periode qui contient "date" pour un jour de debut "jour_debut".
    static PeriodeBudgetaire contenant(const QDate &date, int jour_debut);

    PeriodeBudgetaire precedente() const;
    PeriodeBudgetaire suivante() const;

    // Bornes incluses : le premier et le dernier jour appartiennent a la periode.
    bool contient(const QDate &date) const;

    QDate debut() const;
    QDate fin() const;
    bool est_valide() const;

private:
    QDate m_debut;
    QDate m_fin;
    int m_jour_debut = 1;
};

#endif // PERIODE_BUDGETAIRE_H
