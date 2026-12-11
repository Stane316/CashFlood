// ----------------------------------------------------------------------------
// plan_demo.cpp — plan déterministe; ne lit ni n'écrit aucune base.
// ----------------------------------------------------------------------------
#include "plan_demo.h"

namespace {
// Algorithme entier défini ici, indépendant des implémentations de Qt et std::random.
quint32 suivant(quint32 &etat)
{
    etat = etat * quint32(1664525) + quint32(1013904223);
    return etat ^ (etat >> 16);
}

int index_profil(PlanDemo::Profil profil)
{
    switch (profil) {
    case PlanDemo::Profil::Equilibre: return 0;
    case PlanDemo::Profil::Depensier: return 1;
    case PlanDemo::Profil::Epargnant: return 2;
    case PlanDemo::Profil::EpargneIntensive: return 3;
    }
    return -1;
}
}

quint32 PlanDemo::graine_par_defaut(Profil profil)
{
    switch (profil) {
    case Profil::Equilibre: return 0xA1;
    case Profil::Depensier: return 0xB2;
    case Profil::Epargnant: return 0xC3;
    case Profil::EpargneIntensive: return 0xD4;
    }
    return 0;
}

PlanDemo::Jeu PlanDemo::creer(Profil profil, const QDate &date_reference, quint32 graine,
                              int jour_debut)
{
    Jeu jeu;
    const int profil_index = index_profil(profil);
    if (profil_index < 0 || !date_reference.isValid() || jour_debut < 1 || jour_debut > 28) {
        return jeu;
    }

    const qint64 revenus[] = {250000, 180000, 400000, 400000};
    const qint64 depenses[] = {235000, 265000, 210000, 80000};
    const qint64 cibles[] = {150000, 300000, 600000, 1200000};
    const qint64 versements[] = {5000, 2000, 50000, 120000};
    const qint64 charges_hebdomadaires[] = {3000, 20000, 12000, 5000};
    const int categories_charges[] = {1, 2, 0, 1};
    const QString noms_objectifs[] = {
        QStringLiteral("Exemple — Projet équilibré"),
        QStringLiteral("Exemple — Projet malgré un budget serré"),
        QStringLiteral("Exemple — Projet à moyen terme"),
        QStringLiteral("Exemple — Projet prioritaire")
    };
    const QString noms_charges[] = {
        QStringLiteral("Exemple — Charge courante équilibrée"),
        QStringLiteral("Exemple — Dépense courante élevée"),
        QStringLiteral("Exemple — Charge courante régulière"),
        QStringLiteral("Exemple — Charge courante réduite")
    };

    jeu.revenus_mensuels = revenus[profil_index];
    jeu.depenses_mensuelles = depenses[profil_index];

    quint32 etat = graine;
    const QString descriptions[3][3] = {
        {QStringLiteral("Marché de quartier"), QStringLiteral("Courses alimentaires"),
         QStringLiteral("Repas du midi")},
        {QStringLiteral("Transport quotidien"), QStringLiteral("Carburant"),
         QStringLiteral("Taxi et déplacements")},
        {QStringLiteral("Loisirs en famille"), QStringLiteral("Cinéma"),
         QStringLiteral("Abonnement musique")}
    };

    // Trois périodes budgétaires selon le jour choisi ; aucune opération future.
    QDate debut_courant(date_reference.year(), date_reference.month(), jour_debut);
    if (debut_courant > date_reference) {
        debut_courant = debut_courant.addMonths(-1);
    }
    for (int mois = -2; mois <= 0; ++mois) {
        const QDate premier = debut_courant.addMonths(mois);
        const QDate fin = mois == 0 ? date_reference : premier.addMonths(1).addDays(-1);
        const int dernier = premier.daysTo(fin) + 1;

        Operation salaire;
        salaire.compte = 0;
        salaire.categorie = 3;
        salaire.type = TypeTransaction::revenu;
        salaire.montant = jeu.revenus_mensuels;
        salaire.date = premier;
        salaire.description = QStringLiteral("Revenu mensuel");
        salaire.etiquette = 0;
        jeu.operations.append(salaire);

        // 29 dépenses/mois ; trois enveloppes 40 %, 30 %, 30 %. Le dernier paiement
        // absorbe le reliquat pour que les totaux soient exacts, quelle que soit la graine.
        const qint64 enveloppes[] = {jeu.depenses_mensuelles * 40 / 100,
                                    jeu.depenses_mensuelles * 30 / 100,
                                    jeu.depenses_mensuelles - jeu.depenses_mensuelles * 70 / 100};
        const int nombres[] = {10, 10, 9};
        for (int categorie = 0; categorie < 3; ++categorie) {
            qint64 restant = enveloppes[categorie];
            for (int i = 0; i < nombres[categorie]; ++i) {
                const int reste_nombre = nombres[categorie] - i;
                qint64 montant = restant;
                if (reste_nombre > 1) {
                    const qint64 moyenne = restant / reste_nombre;
                    montant = moyenne * (80 + int(suivant(etat) % 41)) / 100;
                }
                restant -= montant;
                Operation op;
                op.compte = int(suivant(etat) % 2);
                op.categorie = categorie;
                op.montant = montant;
                op.date = premier.addDays(int(suivant(etat) % quint32(dernier)));
                op.description = descriptions[categorie][i % 3];
                op.etiquette = int(suivant(etat) % 4);
                jeu.operations.append(op);
            }
        }

        Versement versement;
        versement.montant = versements[profil_index];
        versement.date = premier.addDays(14);
        if (mois == 0 && versement.date > date_reference) {
            versement.date = date_reference;
        }
        versement.note = QStringLiteral("Versement explicite de démonstration");
        if (!versement.date.isValid() || versement.date > date_reference) {
            return Jeu();
        }
        if (mois == -2) {
            Objectif objectif;
            objectif.nom = noms_objectifs[profil_index];
            objectif.montant_cible = cibles[profil_index];
            objectif.date_creation = date_reference;
            objectif.versements.append(versement);
            jeu.objectifs.append(objectif);
        } else {
            jeu.objectifs[0].versements.append(versement);
        }
    }

    const QDate debut_recurrences = date_reference.addDays(1);
    if (!debut_recurrences.isValid()) {
        return Jeu();
    }

    ModeleRecurrence revenu;
    revenu.nom = QStringLiteral("Exemple — Revenu mensuel");
    revenu.type = TypeTransaction::revenu;
    revenu.montant = revenus[profil_index];
    revenu.compte = 0;
    revenu.categorie = 3;
    revenu.periode = PeriodeRecurrence::Mensuelle;
    revenu.jour_du_mois = 1;
    revenu.date_debut = debut_recurrences;
    revenu.note = QStringLiteral("Modèle de démonstration; aucune occurrence générée");
    jeu.recurrences.append(revenu);

    ModeleRecurrence charge;
    charge.nom = noms_charges[profil_index];
    charge.type = TypeTransaction::depense;
    charge.montant = charges_hebdomadaires[profil_index];
    charge.compte = 1;
    charge.categorie = categories_charges[profil_index];
    charge.periode = PeriodeRecurrence::Hebdomadaire;
    charge.jour_de_semaine = debut_recurrences.dayOfWeek();
    charge.date_debut = debut_recurrences;
    charge.note = QStringLiteral("Modèle de démonstration; aucune occurrence générée");
    jeu.recurrences.append(charge);

    return jeu;
}
