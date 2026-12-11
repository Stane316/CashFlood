// ----------------------------------------------------------------------------
// compte.h
// Rôle    : un espace financier (mobile money, epargne, portefeuille...). Structure pure.
//
// ----------------------------------------------------------------------------
#ifndef COMPTE_H
#define COMPTE_H

#include <QString>

// Un espace financier (Mobile money, Epargne, Portefeuille...).
// Simple valeur partagee: aucune regle metier ici, elles sont dans ServiceCompte (comptes).
struct Compte
{
    int id = 0;               // 0 = "pas encore enregistre" ; l'id reel vient de la base
    QString nom;
    qint64 solde_initial = 0; // en FCFA entier (jamais de double pour l'argent)
    int ordre = 0;            // position d'affichage, persistante
};

#endif // COMPTE_H
