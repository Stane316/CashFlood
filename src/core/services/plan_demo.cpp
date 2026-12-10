// ----------------------------------------------------------------------------
// plan_demo.cpp
// Rôle : implémentation et vérification du sprint S09.
// Module : S09   Auteur : équipe Ca$hfl00d
// ----------------------------------------------------------------------------
// ----------------------------------------------------------------------------
// plan_demo.cpp — plan de données S09 ; ne lit ni n'écrit aucune base.
// ----------------------------------------------------------------------------
#include "plan_demo.h"

namespace {
// Algorithme entier défini ici, indépendant des implémentations de Qt et std::random.
quint32 suivant(quint32 &etat)
{
    etat = etat * quint32(1664525) + quint32(1013904223);
    return etat ^ (etat >> 16);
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
    if (!date_reference.isValid() || jour_debut < 1 || jour_debut > 28) {
        return jeu;
    }
    switch (profil) {
    case Profil::Equilibre: jeu.revenus_mensuels = 250000; jeu.depenses_mensuelles = 235000; break;
    case Profil::Depensier: jeu.revenus_mensuels = 180000; jeu.depenses_mensuelles = 265000; break;
    case Profil::Epargnant: jeu.revenus_mensuels = 400000; jeu.depenses_mensuelles = 210000; break;
    case Profil::EpargneIntensive: jeu.revenus_mensuels = 400000; jeu.depenses_mensuelles = 80000; break;
    default: return Jeu();
    }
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
    }
    return jeu;
}
