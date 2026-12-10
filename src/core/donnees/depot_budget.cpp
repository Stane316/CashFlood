// ----------------------------------------------------------------------------
// depot_budget.cpp
// Rôle    : requêtes SQL des tables « budgets » et « budget_categories ».
// Module  : M5 (budgets et réglages)   Exigences : EX-B2 · EX-B4 · RM-B2
// Auteur  : Fulbert                     Date : 03/12/2026
// Remarque: toutes les valeurs sont liées (RT-05). Aucune transaction SQL ici (R-TX).
// ----------------------------------------------------------------------------
#include "depot_budget.h"

#include <QDebug>
#include <QHash>
#include <QSqlError>
#include <QSqlQuery>

#include "core/donnees/gestionnaire_base.h"

DepotBudget::DepotBudget(GestionnaireBase *gestionnaire)
    : m_gestionnaire(gestionnaire)
{
}

QList<Budget> DepotBudget::lister(bool *lecture_reussie) const
{
    if (lecture_reussie) *lecture_reussie = false;
    if (!m_gestionnaire) return QList<Budget>();
    // Deux requêtes (budgets, puis liaisons) au lieu d'une requête par budget : le nombre
    // de requêtes ne grandit pas avec le nombre de budgets.
    QHash<int, QList<int>> categories_par_budget;
    {
        // Le bloc détruit la requête des liaisons avant d'en ouvrir une autre (RT-19 : une
        // requête à la fois par connexion, pas de copie conservée).
        QSqlQuery liaisons(m_gestionnaire->base());
        if (!liaisons.exec(QStringLiteral(
                "SELECT budget_id, categorie_id FROM budget_categories "
                "ORDER BY budget_id, categorie_id"))) {
            qWarning() << "Lecture des liaisons de budgets impossible :"
                       << liaisons.lastError().text();
            return QList<Budget>();
        }
        while (liaisons.next()) {
            categories_par_budget[liaisons.value(0).toInt()].append(liaisons.value(1).toInt());
        }
        if (liaisons.lastError().isValid()) return QList<Budget>();
    }

    QList<Budget> budgets;
    QSqlQuery requete(m_gestionnaire->base());
    if (!requete.exec(QStringLiteral("SELECT id, nom, plafond FROM budgets ORDER BY id"))) {
        qWarning() << "Lecture des budgets impossible :" << requete.lastError().text();
        return budgets;
    }
    while (requete.next()) {
        Budget budget;
        budget.id = requete.value(0).toInt();
        budget.nom = requete.value(1).toString();
        budget.plafond = requete.value(2).toLongLong(); // qint64 : jamais de double (RT-01)
        budget.categories_ids = categories_par_budget.value(budget.id);
        budgets.append(budget);
    }
    if (requete.lastError().isValid()) return QList<Budget>();
    if (lecture_reussie) *lecture_reussie = true;
    return budgets;
}

Budget DepotBudget::trouver(int id) const
{
    // On réutilise lister() : un utilisateur a quelques budgets, pas des milliers, et une
    // seule façon de lire évite que deux fonctions se mettent à lire différemment.
    const QList<Budget> budgets = lister();
    for (const Budget &budget : budgets) {
        if (budget.id == id) {
            return budget;
        }
    }
    return Budget();
}

int DepotBudget::inserer(const Budget &budget)
{
    QSqlQuery requete(m_gestionnaire->base());
    if (!requete.prepare(QStringLiteral("INSERT INTO budgets (nom, plafond) VALUES (?, ?)"))) {
        qWarning() << "Préparation de l'insertion d'un budget impossible :"
                   << requete.lastError().text();
        return 0;
    }
    requete.addBindValue(budget.nom);
    requete.addBindValue(static_cast<qlonglong>(budget.plafond));
    if (!requete.exec()) {
        qWarning() << "Insertion du budget impossible :" << requete.lastError().text();
        return 0;
    }
    const int id = requete.lastInsertId().toInt();
    requete.finish();

    // Si une liaison échoue (catégorie inconnue), le budget vient déjà d'être écrit : le
    // dépôt renvoie 0 mais ne peut PAS l'effacer seul. C'est le service qui annule la
    // transaction.
    if (!inserer_liaisons(id, budget.categories_ids)) {
        return 0;
    }
    return id;
}

bool DepotBudget::mettre_a_jour(const Budget &budget)
{
    QSqlQuery requete(m_gestionnaire->base());
    if (!requete.prepare(QStringLiteral("UPDATE budgets SET nom = ?, plafond = ? WHERE id = ?"))) {
        qWarning() << "Préparation de la modification d'un budget impossible :"
                   << requete.lastError().text();
        return false;
    }
    requete.addBindValue(budget.nom);
    requete.addBindValue(static_cast<qlonglong>(budget.plafond));
    requete.addBindValue(budget.id);
    if (!requete.exec()) {
        qWarning() << "Modification du budget impossible :" << requete.lastError().text();
        return false;
    }
    // Une requête UPDATE « réussit » même si aucun budget n'a cet identifiant : on regarde
    // donc combien de lignes ont été touchées.
    if (requete.numRowsAffected() == 0) {
        return false;
    }
    requete.finish();

    // Plus simple et plus sûr que de comparer ancienne et nouvelle liste : on efface les
    // liaisons du budget, puis on remet exactement celles demandées.
    QSqlQuery effacement(m_gestionnaire->base());
    if (!effacement.prepare(QStringLiteral(
            "DELETE FROM budget_categories WHERE budget_id = ?"))) {
        qWarning() << "Préparation du remplacement des catégories impossible :"
                   << effacement.lastError().text();
        return false;
    }
    effacement.addBindValue(budget.id);
    if (!effacement.exec()) {
        qWarning() << "Remplacement des catégories impossible :"
                   << effacement.lastError().text();
        return false;
    }
    effacement.finish();
    return inserer_liaisons(budget.id, budget.categories_ids);
}

bool DepotBudget::supprimer(int id)
{
    QSqlQuery requete(m_gestionnaire->base());
    if (!requete.prepare(QStringLiteral("DELETE FROM budgets WHERE id = ?"))) {
        qWarning() << "Préparation de la suppression d'un budget impossible :"
                   << requete.lastError().text();
        return false;
    }
    requete.addBindValue(id);
    if (!requete.exec()) {
        qWarning() << "Suppression du budget impossible :" << requete.lastError().text();
        return false;
    }
    return requete.numRowsAffected() > 0;
}

bool DepotBudget::retirer_categorie(int budget_id, int categorie_id)
{
    QSqlQuery requete(m_gestionnaire->base());
    if (!requete.prepare(QStringLiteral(
            "DELETE FROM budget_categories WHERE budget_id = ? AND categorie_id = ?"))) {
        qWarning() << "Préparation du retrait d'une catégorie impossible :"
                   << requete.lastError().text();
        return false;
    }
    requete.addBindValue(budget_id);
    requete.addBindValue(categorie_id);
    if (!requete.exec()) {
        qWarning() << "Retrait de la catégorie impossible :" << requete.lastError().text();
        return false;
    }
    return requete.numRowsAffected() > 0;
}

bool DepotBudget::inserer_liaisons(int budget_id, const QList<int> &categories_ids)
{
    if (categories_ids.isEmpty()) {
        return true;
    }

    QSqlQuery requete(m_gestionnaire->base());
    if (!requete.prepare(QStringLiteral(
            "INSERT INTO budget_categories (budget_id, categorie_id) VALUES (?, ?)"))) {
        qWarning() << "Préparation de la liaison budget-catégorie impossible :"
                   << requete.lastError().text();
        return false;
    }
    for (int categorie_id : categories_ids) {
        // bindValue(position, ...) et non addBindValue : on réutilise la même requête
        // préparée pour chaque catégorie, et addBindValue AJOUTERAIT des valeurs aux
        // précédentes.
        requete.bindValue(0, budget_id);
        requete.bindValue(1, categorie_id);
        if (!requete.exec()) {
            qWarning() << "Liaison budget-catégorie impossible :"
                       << requete.lastError().text();
            return false;
        }
    }
    return true;
}
