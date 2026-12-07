// ----------------------------------------------------------------------------
// periode_budgetaire.cpp
// Rôle    : implementation de periode_budgetaire.h : bornes de la periode, avancement, duree.
// Module  : M5 (budgets)
// Auteur  : Stane            Date : 26/11/2026
// ----------------------------------------------------------------------------
#include "periode_budgetaire.h"

PeriodeBudgetaire PeriodeBudgetaire::contenant(const QDate &date, int jour_debut)
{
    PeriodeBudgetaire periode;
    if (!date.isValid()) {
        return periode;
    }

    // Le service des parametres (M5) garantit 1..28 : on se protege quand meme : un jour hors
    // plage ramene a 1 (mois calendaire) plutot que de produire une date de debut inexistante
    // (le 31 fevrier). Le plafond de 28 evite justement les mois courts.
    if (jour_debut < 1 || jour_debut > 28) {
        jour_debut = 1;
    }

    // Si on est avant le jour J, la periode a commence le jour J du mois PRECEDENT.
    QDate debut(date.year(), date.month(), jour_debut);
    if (date.day() < jour_debut) {
        debut = debut.addMonths(-1);
    }

    periode.m_debut = debut;
    // Elle finit la veille du jour J du mois suivant (donc le 28 fevrier ou 29 en bissextile
    // si J = 1 : addMonths/addDays gerent les longueurs de mois a notre place).
    periode.m_fin = debut.addMonths(1).addDays(-1);
    periode.m_jour_debut = jour_debut;
    return periode;
}

PeriodeBudgetaire PeriodeBudgetaire::precedente() const
{
    // La veille du debut appartient forcement a la periode d'avant.
    return contenant(m_debut.addDays(-1), m_jour_debut);
}

PeriodeBudgetaire PeriodeBudgetaire::suivante() const
{
    // Le lendemain de la fin ouvre forcement la periode suivante.
    return contenant(m_fin.addDays(1), m_jour_debut);
}

bool PeriodeBudgetaire::contient(const QDate &date) const
{
    return est_valide() && date.isValid() && date >= m_debut && date <= m_fin;
}

QDate PeriodeBudgetaire::debut() const
{
    return m_debut;
}

QDate PeriodeBudgetaire::fin() const
{
    return m_fin;
}

bool PeriodeBudgetaire::est_valide() const
{
    return m_debut.isValid() && m_fin.isValid();
}
