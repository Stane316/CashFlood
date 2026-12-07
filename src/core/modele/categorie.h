// ----------------------------------------------------------------------------
// categorie.h
// Rôle    : une categorie de transactions (Alimentation, Transport...), ordre d'affichage compris.
// Module  : M1 (modele)
// Auteur  : Stane            Date : 26/11/2026
// ----------------------------------------------------------------------------
#ifndef CATEGORIE_H
#define CATEGORIE_H

#include <QString>

// Une categorie de transactions (Alimentation, Transport...).
// Depuis le schema v3, l'ordre d'affichage est enregistre : l'utilisateur peut reorganiser
// ses categories, et cet ordre survit au redemarrage.
struct Categorie
{
    int id = 0;
    QString nom;
    bool est_systeme = false; // vrai pour "Divers" : ni supprimable ni renommable
    QString couleur;          // reservee au bonus de personnalisation : peut rester vide
    // Schema v3 (lot L5) : rang d'affichage, 1, 2, 3... « Divers » porte un rang tres grand
    // et reste donc la derniere de la liste sans qu'on ait a la deplacer (voir DepotCategorie).
    int ordre = 0;
};

#endif // CATEGORIE_H
