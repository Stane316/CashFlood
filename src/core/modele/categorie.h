#ifndef CATEGORIE_H
#define CATEGORIE_H

#include <QString>

// Une categorie de transactions (Alimentation, Transport...).
struct Categorie
{
    int id = 0;
    QString nom;
    bool est_systeme = false; // vrai pour "Divers" : ni supprimable ni renommable
    QString couleur;          // reservee au bonus de personnalisation : peut rester vide
};

#endif // CATEGORIE_H
