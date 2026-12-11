// ----------------------------------------------------------------------------
// depot_budget.h
// Rôle : accès SQL aux tables « budgets » et « budget_categories ».
//
// Les règles de validation appartiennent au service. Le dépôt n'ouvre pas de transaction :
// les opérations qui écrivent dans les deux tables doivent être regroupées par le service,
// afin que tout soit enregistré ou que rien ne le soit.
// ----------------------------------------------------------------------------
#ifndef DEPOT_BUDGET_H
#define DEPOT_BUDGET_H

#include <QList>

#include "core/modele/budget.h"

class GestionnaireBase;

// Traduit les budgets en lignes SQL (tables « budgets » et « budget_categories ») et
// inversement. Toutes les valeurs sont liées : un nom comme « L'essentiel » ne
// peut jamais casser une requête.
class DepotBudget
{
public:
    // Le gestionnaire doit déjà être ouvert et vivre plus longtemps que le dépôt.
    explicit DepotBudget(GestionnaireBase *gestionnaire);

    // Tous les budgets, avec leurs catégories, dans l'ordre de création.
    QList<Budget> lister(bool *lecture_reussie = nullptr) const;

    // Un budget avec ses catégories ; si l'identifiant n'existe pas, le budget renvoyé
    // a id == 0.
    Budget trouver(int id) const;

    // Ajoute le budget ET ses liaisons avec les catégories. Renvoie l'identifiant, ou 0
    // en cas d'échec. En cas d'échec d'une liaison, le budget déjà écrit reste en base :
    // c'est au service d'annuler la transaction.
    int inserer(const Budget &budget);

    // Remplace nom, plafond ET catégories. Faux si le budget n'existe pas ou si la base
    // refuse.
    bool mettre_a_jour(const Budget &budget);

    // Supprime le budget ; ses liaisons partent avec lui (cascade). Faux si l'identifiant
    // est inconnu.
    bool supprimer(int id);

    // Retire UNE catégorie d'UN budget (utilisée quand on supprime une catégorie: catégories).
    bool retirer_categorie(int budget_id, int categorie_id);

private:
    // Insère les liaisons d'un budget déjà écrit. Faux dès qu'une liaison est refusée.
    bool inserer_liaisons(int budget_id, const QList<int> &categories_ids);

    GestionnaireBase *m_gestionnaire; // prêté, jamais possédé

    Q_DISABLE_COPY(DepotBudget)
};

#endif // DEPOT_BUDGET_H
