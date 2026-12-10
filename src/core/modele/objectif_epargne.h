// Modèle pur d'un objectif d'épargne (S13, N-8).
#ifndef OBJECTIF_EPARGNE_H
#define OBJECTIF_EPARGNE_H

#include <QDate>
#include <QString>

struct ObjectifEpargne
{
    int id = 0;
    QString nom;
    qint64 montant_cible_cents = 0;
    // Cache vérifié et mis à jour dans la même transaction que chaque versement.
    // La source métier reste la somme de versements_epargne, jamais un solde de compte.
    qint64 montant_epargne_cents = 0;
    QDate date_echeance; // invalide = pas d'échéance
    QDate date_creation;
    bool cloture = false;
    QString note;

    int progression_pourcent() const
    {
        if (montant_cible_cents <= 0 || montant_epargne_cents <= 0) {
            return 0;
        }
        if (montant_epargne_cents >= montant_cible_cents) {
            return 100;
        }
        const long double ratio = (static_cast<long double>(montant_epargne_cents) * 100.0L)
                                  / static_cast<long double>(montant_cible_cents);
        return static_cast<int>(ratio + 0.5L);
    }

    bool est_atteint() const
    {
        return montant_cible_cents > 0 && montant_epargne_cents >= montant_cible_cents;
    }
};

#endif // OBJECTIF_EPARGNE_H
