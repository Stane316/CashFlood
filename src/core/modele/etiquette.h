// ----------------------------------------------------------------------------
// etiquette.h
// Rôle    : une étiquette libre (maison, remboursable, projet...), second axe de classement
//           des transactions, orthogonal aux catégories.
// Module  : BO-3 (sprint 08)   Auteur : Stane   Date : 13/12/2026
// Remarque: structure PURE, comme categorie.h : aucun SQL, aucune règle métier, aucune
//           dépendance à l'interface. Une étiquette ne porte jamais de transactions :
//           le lien many-to-many vit dans la table transaction_etiquettes.
// ----------------------------------------------------------------------------
#ifndef ETIQUETTE_H
#define ETIQUETTE_H

#include <QString>

// Une étiquette libre. Contrairement à la catégorie, une transaction peut en porter
// PLUSIEURS (relation many-to-many, décision du plan source § BO-3) : « Courses » reste une
// catégorie, « #maison » et « #remboursable » sont deux étiquettes de la même opération.
struct Etiquette
{
    int id = 0;
    QString nom;
    QString couleur;          // #rrggbb, attribuée par le service si l'appelant n'en donne pas
    int ordre = 0;            // rang d'affichage : 1, 2, 3... (jamais 0 en base)
    // Vrai pour une étiquette posée par le produit (aucune aujourd'hui, mais la colonne
    // existe en schéma v4 : elle protège une future étiquette système sans migration).
    bool est_systeme = false;
    // Nombre d'opérations qui la portent. Rempli par la lecture quand l'appelant le
    // demande (ServiceEtiquette::lister_avec_nombres) ; 0 sinon : ce n'est pas une
    // propriété stockée, c'est un compte.
    int utilisations = 0;
};

#endif // ETIQUETTE_H
