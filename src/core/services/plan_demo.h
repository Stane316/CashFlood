// ----------------------------------------------------------------------------
// plan_demo.h
// Rôle : implémentation et vérification du sprint S09.
// Module : S09   Auteur : équipe Ca$hfl00d
// ----------------------------------------------------------------------------
// ----------------------------------------------------------------------------
// plan_demo.h — préparation déterministe, sans accès à la base, du sprint S09.
// Les identifiants sont des indices du futur jeu, pas des identifiants SQLite.
// ----------------------------------------------------------------------------
#ifndef PLAN_DEMO_H
#define PLAN_DEMO_H

#include <QDate>
#include <QList>
#include <QString>
#include <QtGlobal>
#include "core/modele/type_transaction.h"

class PlanDemo
{
public:
    enum class Profil { Equilibre, Depensier, Epargnant, EpargneIntensive };
    struct Operation {
        int compte = 0;
        int categorie = 0; // 0 alimentation, 1 transport, 2 loisirs, 3 revenu
        TypeTransaction type = TypeTransaction::depense;
        qint64 montant = 0;
        QDate date;
        QString description;
        int etiquette = 0;
    };
    struct Jeu {
        QList<Operation> operations;
        qint64 revenus_mensuels = 0;
        qint64 depenses_mensuelles = 0;
    };

    // Date et graine explicites : reproductible même à une autre date ou sous un autre OS.
    // Une date ou un profil invalide rend un jeu vide, jamais une donnée partielle.
    static Jeu creer(Profil profil, const QDate &date_reference, quint32 graine,
                     int jour_debut = 1);
    static quint32 graine_par_defaut(Profil profil);
};
#endif
