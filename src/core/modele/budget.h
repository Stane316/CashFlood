// ----------------------------------------------------------------------------
// budget.h
// Rôle    : un plafond de depenses sur une ou plusieurs categories (structure pure).
// Module  : M1 (modele)
// Auteur  : Stane            Date : 26/11/2026
// ----------------------------------------------------------------------------
#ifndef BUDGET_H
#define BUDGET_H

#include <QList>
#include <QString>

// Un plafond de depenses sur une ou plusieurs categories.
struct Budget
{
    int id = 0;
    QString nom;
    qint64 plafond = 0;
    QList<int> categories_ids; // une liste, car un budget peut couvrir plusieurs categories
};

#endif // BUDGET_H
