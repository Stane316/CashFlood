// ----------------------------------------------------------------------------
// service_compte.cpp
// Role : appliquer les regles metier des comptes, puis deleguer le stockage au depot.
// Module : M2 (comptes) Exigences : EX-C1, EX-C2, EX-C3, EX-C4, RM-C1, RM-C2, RM-C3
// Auteur : Flavia Date : 01/12/2026
//          CORRIGE le 02/12/2026 (audit B3) :
//          1. QVector -> QList (5 occurrences) : le depot livre renvoie QList<Compte>
//             et prend const QList<int>& (defaut M2-5, la branche ne compilait pas).
//          2. creer() : ordre = dernier ordre + 1 au lieu de taille + 1 (defaut M2-8 :
//             avec des ordres 5 et 6, taille + 1 donnait 3 et le compte passait devant).
//          Aucune autre ligne n'a change.
// ----------------------------------------------------------------------------
#include "service_compte.h"

#include <utility>

#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/modele/type_transaction.h"

namespace
{
// Longueur maximale du nom d'un compte (RM-C1).
const int LONGUEUR_NOM_MAXIMUM = 50;
}

ServiceCompte::ServiceCompte(DepotCompte *depotCompte,
                             DepotTransaction *depotTransaction,
                             GestionnaireBase *gestionnaireBase,
                             QObject *parent)
    : QObject(parent)
    , m_depotCompte(depotCompte)
    , m_depotTransaction(depotTransaction)
    , m_gestionnaireBase(gestionnaireBase)
{
}

QList<Compte> ServiceCompte::lister() const
{
    return m_depotCompte->lister();
}

qint64 ServiceCompte::solde(const Compte &compte) const
{
    // Aucune regle metier nouvelle : le solde initial vient du compte, le reste est deja
    // compte par le depot des operations (somme des revenus, somme des depenses).
    return compte.solde_initial
           + m_depotTransaction->somme(compte.id, TypeTransaction::revenu)
           - m_depotTransaction->somme(compte.id, TypeTransaction::depense);
}

int ServiceCompte::nombre_transactions(int compte_id) const
{
    return m_depotTransaction->compter_par_compte(compte_id);
}

Resultat ServiceCompte::creer(const QString &nom, qint64 solde_initial)
{
    // RM-C1 : les espaces de debut et de fin ne font pas partie du nom.
    const QString nom_nettoye = nom.trimmed();

    const Resultat verification = verifier_nom(nom_nettoye, 0);
    if (!verification.est_succes())
    {
        return verification;
    }

    Compte compte;
    compte.nom = nom_nettoye;
    compte.solde_initial = solde_initial;       // RM-C2 : entier, negatif autorise

    // RM-C3 : le nouveau compte va en dernier. On part du DERNIER ordre, pas du nombre de
    // comptes : si un trou existe (compte supprime par le depot directement, ordre pose a
    // la main), « taille + 1 » placerait le nouveau compte devant les anciens.
    const QList<Compte> comptes = lister();
    compte.ordre = comptes.isEmpty() ? 1 : comptes.last().ordre + 1;

    const int id = m_depotCompte->inserer(compte);
    if (id == 0)
    {
        return Resultat::erreur(tr("Impossible d'enregistrer le compte."));
    }

    emit comptes_modifies();                    // S5 : un signal, apres le succes
    return Resultat::ok(id);
}

Resultat ServiceCompte::modifier(const Compte &compte)
{
    // Un compte supprime entre-temps doit etre refuse, pas recree.
    const Compte existant = m_depotCompte->trouver(compte.id);
    if (existant.id == 0)
    {
        return Resultat::erreur(tr("Ce compte n'existe plus."));
    }

    const QString nom_nettoye = compte.nom.trimmed();
    const Resultat verification = verifier_nom(nom_nettoye, compte.id);
    if (!verification.est_succes())
    {
        return verification;
    }

    Compte modifie = compte;
    modifie.nom = nom_nettoye;
    modifie.ordre = existant.ordre;             // RM-C3 : modifier ne change pas l'ordre

    if (!m_depotCompte->mettre_a_jour(modifie))
    {
        return Resultat::erreur(tr("Impossible d'enregistrer les modifications du compte."));
    }

    emit comptes_modifies();
    return Resultat::ok();
}

Resultat ServiceCompte::supprimer(int id)
{
    if (m_depotCompte->trouver(id).id == 0)
    {
        return Resultat::erreur(tr("Ce compte n'existe plus."));
    }

    // R-TX : c'est le service qui ouvre la transaction, jamais le depot.
    if (!m_gestionnaireBase->commencer())
    {
        return Resultat::erreur(tr("Impossible de démarrer la suppression du compte."));
    }

    if (!m_depotCompte->supprimer(id))
    {
        m_gestionnaireBase->annuler();
        return Resultat::erreur(tr("Impossible de supprimer le compte."));
    }

    // RM-C3 : les comptes restants reprennent les ordres 1, 2, 3...
    QList<int> ids;
    const QList<Compte> restants = m_depotCompte->lister();
    ids.reserve(restants.size());
    for (const Compte &compte : restants)
    {
        ids.append(compte.id);
    }

    if (!m_depotCompte->enregistrer_ordre(ids))
    {
        m_gestionnaireBase->annuler();
        return Resultat::erreur(tr("Impossible de réorganiser les comptes après la suppression."));
    }

    if (!m_gestionnaireBase->valider())
    {
        m_gestionnaireBase->annuler();
        return Resultat::erreur(tr("Impossible de valider la suppression du compte."));
    }

    emit comptes_modifies();
    return Resultat::ok();
}

Resultat ServiceCompte::deplacer(int id, DirectionDeplacement direction)
{
    QList<Compte> comptes = m_depotCompte->lister();

    int position = -1;
    for (int i = 0; i < comptes.size(); ++i)
    {
        if (comptes.at(i).id == id)
        {
            position = i;
            break;
        }
    }

    if (position < 0)
    {
        return Resultat::erreur(tr("Ce compte n'existe plus."));
    }

    const int voisin = (direction == haut) ? position - 1 : position + 1;

    // Aux extremites : rien a faire, et ce n'est pas une erreur (RM-C3).
    if (voisin < 0 || voisin >= comptes.size())
    {
        return Resultat::ok();
    }

    // Echange manuel : swapItemsAt n'existe qu'a partir de Qt 5.13.
    std::swap(comptes[position], comptes[voisin]);

    QList<int> ids;
    ids.reserve(comptes.size());
    for (const Compte &compte : comptes)
    {
        ids.append(compte.id);
    }

    if (!m_gestionnaireBase->commencer())
    {
        return Resultat::erreur(tr("Impossible de démarrer le déplacement du compte."));
    }

    if (!m_depotCompte->enregistrer_ordre(ids))
    {
        m_gestionnaireBase->annuler();
        return Resultat::erreur(tr("Impossible d'enregistrer le nouvel ordre des comptes."));
    }

    if (!m_gestionnaireBase->valider())
    {
        m_gestionnaireBase->annuler();
        return Resultat::erreur(tr("Impossible de valider le déplacement du compte."));
    }

    emit comptes_modifies();
    return Resultat::ok();
}

Resultat ServiceCompte::verifier_nom(const QString &nom, int ignorer_id) const
{
    if (nom.isEmpty())
    {
        return Resultat::erreur(tr("Le nom du compte est obligatoire."));
    }

    if (nom.size() > LONGUEUR_NOM_MAXIMUM)
    {
        return Resultat::erreur(tr("Le nom du compte ne peut pas dépasser 50 caractères."));
    }

    // La comparaison sans casse ni accents est faite par le depot (D4) : le service
    // ne reecrit pas cette regle, il la demande.
    if (m_depotCompte->nom_existe(nom, ignorer_id))
    {
        return Resultat::erreur(tr("Un compte porte déjà ce nom."));
    }

    return Resultat::ok();
}
