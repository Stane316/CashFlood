// ----------------------------------------------------------------------------
// depense_jour.h
// Rôle : total et nombre de dépenses d'une date, résultat de l'agrégation.
// ----------------------------------------------------------------------------
#ifndef DEPENSE_JOUR_H
#define DEPENSE_JOUR_H
#include <QDate>
#include <QtGlobal>
struct DepenseJour
{
    QDate date;
    qint64 montant = 0;
    int nombre = 0; // nombre de dépenses
    qint64 revenus = 0;
    int nombre_revenus = 0;
};
#endif // DEPENSE_JOUR_H
