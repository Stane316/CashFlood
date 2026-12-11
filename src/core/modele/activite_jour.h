// ----------------------------------------------------------------------------
// activite_jour.h
// Rôle : groupe journalier par catégorie et type pour les calculs.
// ----------------------------------------------------------------------------
#ifndef ACTIVITE_JOUR_H
#define ACTIVITE_JOUR_H
#include <QDate>
#include <QString>
#include "type_transaction.h"
struct ActiviteJour
{
    QDate date;
    int categorie_id = 0;
    QString categorie_nom;
    TypeTransaction type = TypeTransaction::depense;
    qint64 montant = 0;
    int nombre = 0;
};
#endif // ACTIVITE_JOUR_H
