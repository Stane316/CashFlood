#ifndef SERVICE_RAPPORT_H
#define SERVICE_RAPPORT_H

#include <QList>
#include <QString>
#include "core/modele/periode_budgetaire.h"
#include "core/services/service_budget.h"

struct CategorieRapport
{
    int id = 0;
    QString nom;
    QString couleur;
    qint64 montant = 0;
};

struct BudgetRapport
{
    int id = 0;
    QString nom;
    qint64 plafond = 0;
    qint64 consomme = 0;
    int pourcentage = 0;
};

struct DonneesRapport
{
    PeriodeBudgetaire periode;
    ServiceBudget::TotauxPeriode courant;
    ServiceBudget::TotauxPeriode precedent;
    bool comparaison_disponible = false;
    qint64 budget_restant = 0;
    QString variation_revenus;
    QString variation_depenses;
    QString variation_flux;
    QList<CategorieRapport> categories;
    int autres_categories = 0;
    int nombre_categories = 0;
    QList<BudgetRapport> budgets;
    int autres_budgets = 0;
    int nombre_budgets = 0;
};

// Assemble les agrégats existants; ne lit pas de widgets et ne contient pas de SQL.
class ServiceRapport
{
public:
    explicit ServiceRapport(ServiceBudget *budgets);

    // `reference` doit appartenir à la période budgétaire demandée. Les erreurs de
    // lecture sont distinguées d’une période réellement vide.
    bool construire(const QDate &reference, DonneesRapport *donnees,
                    QString *erreur = nullptr) const;

private:
    ServiceBudget *m_budgets; // prêté, jamais possédé
};

#endif // SERVICE_RAPPORT_H
