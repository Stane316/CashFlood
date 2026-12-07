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
};

#endif // TRANSACTION_H
