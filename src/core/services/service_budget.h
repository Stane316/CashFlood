// ----------------------------------------------------------------------------
// service_budget.h
// Rôle    : règles des budgets (RM-B1, RM-B2) et calcul de leur progression (M5, S1-S2).
// Module  : M5 (budgets et réglages)   Exigences : EX-B2 à EX-B5 · RM-B1 · RM-B2
// Auteur  : Fulbert                     Date : 03/12/2026
// Remarque: n'affiche rien (pas de QtWidgets). Il ouvre lui-même les transactions SQL
//           (R-TX), car créer ou modifier un budget écrit deux tables : le budget et ses
//           liaisons avec les catégories.
// ----------------------------------------------------------------------------
#ifndef SERVICE_BUDGET_H
#define SERVICE_BUDGET_H

#include <QDate>
#include <QList>
#include <QObject>

#include "core/modele/budget.h"
#include "core/modele/progression_budget.h"
#include "core/modele/resultat.h"

class DepotBudget;
class DepotTransaction;
class GestionnaireBase;
class ServiceParametres;

// Les règles des budgets (RM-B1, RM-B2) et le calcul de leur progression.
class ServiceBudget : public QObject
{
    Q_OBJECT

public:
    // Limites des règles, publiques pour que l'interface et les tests parlent des mêmes
    // nombres.
    enum { NOM_LONGUEUR_MAX = 50 };
    static qint64 plafond_max() { return 1000000000000; } // même borne que les montants (RM-T1)

    ServiceBudget(DepotBudget *depot_budget, DepotTransaction *depot_transaction,
                  ServiceParametres *parametres, GestionnaireBase *gestionnaire,
                  QObject *parent = nullptr);

    QList<Budget> lister() const;

    // Crée un budget ; en cas de succès, id_cree() du Résultat donne son identifiant.
    Resultat creer(const QString &nom, qint64 plafond, const QList<int> &categories_ids);

    // Modifie nom, plafond et catégories du budget « budget.id ».
    Resultat modifier(const Budget &budget);

    Resultat supprimer(int id);

    // La période qui contient « date_reference » avec le jour de début choisi par
    // l'utilisateur. Une seule fonction pour la page (qui affiche les dates) et pour
    // progressions() (qui les utilise) : les deux ne peuvent donc jamais se contredire.
    PeriodeBudgetaire periode_courante(const QDate &date_reference) const;

    // Le suivi de chaque budget sur la période qui contient « date_reference ». Rien n'est
    // stocké : tout est recalculé depuis les transactions, donc toujours exact (RM-B2).
    QList<ProgressionBudget> progressions(const QDate &date_reference) const;

signals:
    // Émis après chaque création, modification ou suppression réussie, jamais après un
    // échec.
    void budgets_modifies();

private:
    // Applique RM-B1 à la saisie. En cas de succès, « nom » et « categories_ids » sont
    // remplacés par leur version nettoyée (espaces retirés, doublons retirés).
    Resultat valider(QString *nom, qint64 plafond, QList<int> *categories_ids) const;

    // Enregistre via une fonction du dépôt, entourée d'une transaction (tout ou rien).
    Resultat enregistrer_en_transaction(const Budget &budget, bool est_creation);

    DepotBudget *m_depot_budget;
    DepotTransaction *m_depot_transaction;
    ServiceParametres *m_parametres;
    GestionnaireBase *m_gestionnaire;

    Q_DISABLE_COPY(ServiceBudget)
};

#endif // SERVICE_BUDGET_H
