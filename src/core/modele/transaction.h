// ----------------------------------------------------------------------------
// transaction.h
// Rôle    : une operation d'argent (achat, salaire...) ; elle porte des identifiants, jamais des
//           noms.
// Module  : M1 (modele)
// Auteur  : Stane            Date : 26/11/2026
// ----------------------------------------------------------------------------
#ifndef TRANSACTION_H
#define TRANSACTION_H

#include <QDate>
#include <QList>
#include <QString>
#include "type_transaction.h"

// Une operation d'argent (achat, salaire...). Ne pas confondre avec une "transaction SQL"
// (groupe d'ordres atomique) : celle-ci se gere avec GestionnaireBase::commencer/valider/annuler.
// Une transaction porte des IDENTIFIANTS de compte et de categorie, jamais leurs noms.
struct Transaction
{
    int id = 0;
    int compte_id = 0;
    int categorie_id = 0;
    TypeTransaction type = TypeTransaction::depense;
    qint64 montant = 0;      // strictement positif une fois enregistre : le signe vient du type
    QDate date_operation;    // invalide par defaut : le service doit la verifier (M4)
    QString description;
    // Sprint 08 (BO-3) : les etiquettes portees, par identifiant, dans l'ordre d'affichage.
    // Une operation en porte PLUSIEURS (many-to-many) -- c'est tout l'interet du second axe.
    // Liste vide = aucune etiquette : ce n'est pas une erreur (cas limite de la fiche, §7),
    // et le tableau affiche alors une case vide, jamais une pastille grise.
    QList<int> etiquettes_ids;
    // S15 : provenance de l’occurrence. 0 / date invalide pour une transaction ordinaire.
    // Ces champs ne sont pas édités par le dialogue transactionnel standard.
    int recurrence_id = 0;
    QDate echeance;
};

#endif // TRANSACTION_H
