// ----------------------------------------------------------------------------
// transaction.h
// Rôle    : une operation d'argent (achat, salaire...) ; elle porte des identifiants, jamais des
//           noms.
//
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
    QDate date_operation;    // invalide par défaut; le service vérifie la date avant enregistrement.
    QString description;
    // les etiquettes portees, par identifiant, dans l'ordre d'affichage.
    // Une operation en porte PLUSIEURS (many-to-many) -- c'est tout l'interet du second axe.
    // Une liste vide signifie qu'aucune étiquette n'est associée; le tableau affiche une case
    // vide plutôt qu'une pastille grisée.
    QList<int> etiquettes_ids;
    // provenance de l’occurrence. 0 / date invalide pour une transaction ordinaire.
    // Ces champs ne sont pas édités par le dialogue transactionnel standard.
    int recurrence_id = 0;
    QDate echeance;
};

#endif // TRANSACTION_H
