// ----------------------------------------------------------------------------
// type_transaction.h
// Rôle    : la nature d'une transaction (revenu ou depense), en « enum class ».
// Module  : M1 (modele)
// Auteur  : Stane            Date : 26/11/2026
// ----------------------------------------------------------------------------
#ifndef TYPE_TRANSACTION_H
#define TYPE_TRANSACTION_H

// Nature d'une transaction enregistree. "enum class" : les valeurs ne se melangent pas
// avec des entiers ou d'autres enumerations par accident.
enum class TypeTransaction
{
    revenu,
    depense
};

// Type utilise pour FILTRER : "tous" n'a de sens que dans une recherche, jamais pour une
// transaction enregistree. C'est pourquoi c'est une enumeration distincte de TypeTransaction.
enum class TypeFiltre
{
    tous,
    revenu,
    depense
};

#endif // TYPE_TRANSACTION_H
