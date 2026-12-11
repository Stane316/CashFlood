// ----------------------------------------------------------------------------
// plan_demo.h — plan de données déterministe, sans accès à la base.
// ----------------------------------------------------------------------------
#ifndef PLAN_DEMO_H
#define PLAN_DEMO_H

#include <QDate>
#include <QList>
#include <QString>
#include <QtGlobal>
#include "core/modele/recurrence.h"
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

    struct Versement {
        qint64 montant = 0;
        QDate date;
        QString note;
    };

    struct Objectif {
        QString nom;
        qint64 montant_cible = 0;
        QDate date_creation;
        QList<Versement> versements;
    };

    struct ModeleRecurrence {
        QString nom;
        TypeTransaction type = TypeTransaction::depense;
        qint64 montant = 0;
        int compte = 0;
        int categorie = 0;
        PeriodeRecurrence periode = PeriodeRecurrence::Mensuelle;
        int jour_du_mois = 1;
        int jour_de_semaine = 1;
        QDate date_debut;
        QString note;
    };

    struct Jeu {
        QList<Operation> operations;
        QList<Objectif> objectifs;
        QList<ModeleRecurrence> recurrences;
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
