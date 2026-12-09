// ----------------------------------------------------------------------------
// filtre_transactions.h
// Rôle    : les criteres d'une recherche d'operations ; la valeur neutre veut dire « critere non
//           utilise ».
// Module  : M6 (recherche et filtres)
// Auteur  : Stane            Date : 26/11/2026
// ----------------------------------------------------------------------------
#ifndef FILTRE_TRANSACTIONS_H
#define FILTRE_TRANSACTIONS_H

#include <QDate>
#include <QString>
#include "type_transaction.h"

// Les criteres d'une recherche. Une valeur "neutre" signifie "ce critere n'est pas utilise".
struct FiltreTransactions
{
    QString texte;
    int compte_id = 0;                  // 0 = tous les comptes
    int categorie_id = 0;               // 0 = toutes les categories
    // Sprint 08 (BO-3) : UNE etiquette a la fois, jamais un « OU » entre plusieurs -- la
    // fiche (§12) redoute l'explosion combinatoire, et un critere unique la rend impossible.
    int etiquette_id = 0;               // 0 = toutes les etiquettes
    TypeFiltre type = TypeFiltre::tous;
    QDate date_min;                     // invalide = pas de borne
    QDate date_max;                     // invalide = pas de borne
    qint64 montant_min = 0;             // 0 = pas de borne (un montant enregistre est > 0)
    qint64 montant_max = 0;             // 0 = pas de borne

    // Vrai si AUCUN critere n'est actif : permet d'eviter une requete filtree inutile.
    bool est_vide() const;
};

#endif // FILTRE_TRANSACTIONS_H
