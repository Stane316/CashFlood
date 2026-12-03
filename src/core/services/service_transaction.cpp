// ----------------------------------------------------------------------------
// service_transaction.cpp
// Role : appliquer les regles metier des transactions, puis deleguer au depot.
// Module : M4 (transactions) Exigences : EX-T1 a EX-T5, EX-R2, RM-T1 a RM-T4
// Auteur : Flavia Date : 02/12/2026
// ----------------------------------------------------------------------------
#include "service_transaction.h"

#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_transaction.h"

namespace
{
// RM-T1 : montant entier strictement positif, au plus 1 000 000 000 000.
const qint64 MONTANT_MAXIMUM = Q_INT64_C(1000000000000);

// RM-T3 : description facultative, 200 caracteres au plus apres nettoyage.
const int LONGUEUR_DESCRIPTION_MAXIMUM = 200;
}

ServiceTransaction::ServiceTransaction(DepotTransaction *depotTransaction,
                                       DepotCompte *depotCompte,
                                       DepotCategorie *depotCategorie,
                                       QObject *parent)
    : QObject(parent)
    , m_depotTransaction(depotTransaction)
    , m_depotCompte(depotCompte)
    , m_depotCategorie(depotCategorie)
{
}

QList<Transaction> ServiceTransaction::rechercher(const FiltreTransactions &filtre) const
{
    return m_depotTransaction->lister(filtre);
}

Resultat ServiceTransaction::ajouter(const Transaction &transaction)
{
    const Resultat verification = valider(transaction);
    if (!verification.est_succes())
    {
        return verification;
    }

    // L'identifiant est donne par la base, pas par l'appelant.
    Transaction a_enregistrer = transaction;
    a_enregistrer.id = 0;
    a_enregistrer.description = transaction.description.trimmed();

    const int id = m_depotTransaction->inserer(a_enregistrer);
    if (id == 0)
    {
        return Resultat::erreur(tr("Impossible d'enregistrer la transaction."));
    }

    emit transactions_modifiees();          // S6 : un signal, apres le succes
    return Resultat::ok(id);
}

Resultat ServiceTransaction::modifier(const Transaction &transaction)
{
    // Une transaction supprimee entre-temps doit etre refusee, pas recreee.
    if (m_depotTransaction->trouver(transaction.id).id == 0)
    {
        return Resultat::erreur(tr("Cette transaction n'existe plus."));
    }

    const Resultat verification = valider(transaction);
    if (!verification.est_succes())
    {
        return verification;
    }

    Transaction a_enregistrer = transaction;
    a_enregistrer.description = transaction.description.trimmed();

    if (!m_depotTransaction->mettre_a_jour(a_enregistrer))
    {
        return Resultat::erreur(tr("Impossible d'enregistrer les modifications de la transaction."));
    }

    emit transactions_modifiees();
    return Resultat::ok();
}

Resultat ServiceTransaction::supprimer(int id)
{
    if (m_depotTransaction->trouver(id).id == 0)
    {
        return Resultat::erreur(tr("Cette transaction n'existe plus."));
    }

    if (!m_depotTransaction->supprimer(id))
    {
        return Resultat::erreur(tr("Impossible de supprimer la transaction."));
    }

    emit transactions_modifiees();
    return Resultat::ok();
}

Resultat ServiceTransaction::valider(const Transaction &transaction) const
{
    // Garde : un depot nul ne doit pas faire planter l'application (revue 03/12).
    if (m_depotCompte == nullptr || m_depotCategorie == nullptr || m_depotTransaction == nullptr)
    {
        return Resultat::erreur(tr("Le service des transactions n'est pas initialise."));
    }

    // 1. RM-T1 : le montant est toujours positif, le signe vient du type (D-05).
    if (transaction.montant <= 0)
    {
        return Resultat::erreur(tr("Le montant doit être strictement positif."));
    }

    // 2. RM-T1 : borne haute.
    if (transaction.montant > MONTANT_MAXIMUM)
    {
        return Resultat::erreur(tr("Le montant est trop élevé."));
    }

    // 3. RM-T2 : une date future est acceptee (PQ-7), une date invalide non.
    if (!transaction.date_operation.isValid())
    {
        return Resultat::erreur(tr("La date est invalide."));
    }

    // 4. RM-T3 : le compte doit exister.
    if (m_depotCompte->trouver(transaction.compte_id).id == 0)
    {
        return Resultat::erreur(tr("Choisissez un compte existant."));
    }

    // 5. RM-T3 : la categorie doit exister.
    if (m_depotCategorie->trouver(transaction.categorie_id).id == 0)
    {
        return Resultat::erreur(tr("Choisissez une catégorie existante."));
    }

    // 6. RM-T3 : description facultative, 200 caracteres au plus (espaces exclus).
    if (transaction.description.trimmed().size() > LONGUEUR_DESCRIPTION_MAXIMUM)
    {
        return Resultat::erreur(tr("La description ne peut pas dépasser %1 caractères.")
                                    .arg(LONGUEUR_DESCRIPTION_MAXIMUM));
    }

    return Resultat::ok();
}
