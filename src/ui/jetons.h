// ----------------------------------------------------------------------------
// jetons.h
// Role : les jetons de design (espacements, rayons, tailles de texte, focus,
//        mouvement). Une seule echelle pour toute l'application.
// Module : M8-U, lot U-1   Auteur : Stane   Date : 03/12/2026
// Remarque : AUCUNE couleur ici : les couleurs vivent uniquement dans theme.cpp
//            (critere de sortie 1 du chantier M8-U). Ce fichier ne contient que
//            des nombres, pour que l'inventaire des marges et des tailles se
//            verifie en une seule lecture.
// ----------------------------------------------------------------------------
#ifndef JETONS_H
#define JETONS_H

#include <QString>

namespace Jetons
{
// --- Espacement : grille de 4 px (critere de sortie 4) ----------------------
namespace Espace
{
enum : int {
    xs  = 4,     // ecart entre un libelle et son champ
    s   = 8,     // ecart entre deux boutons
    m   = 12,    // marge interne d'un champ
    l   = 16,    // marge interne d'une carte
    xl  = 24,    // ecart entre deux blocs
    xxl = 32     // marge de page
};
}

// --- Rayons ----------------------------------------------------------------
namespace Rayon
{
enum : int {
    bouton = 8,
    champ  = 8,
    carte  = 12
};
}

// --- Typographie : six tailles nommees, pas une de plus (critere 3) --------
namespace Typo
{
enum : int {
    micro       = 11,   // pied de barre laterale, lettres espacees
    petit       = 13,   // sous-titre de page, aide, message d'erreur
    base        = 14,   // texte courant, boutons, navigation
    sous_titre  = 15,   // nom de compte, valeur d'une carte
    titre       = 24,   // titre de page
    grand_titre = 32    // chiffre mis en avant (solde total)
};

enum Graisse
{
    normale  = 400,
    moyen    = 600,
    fort     = 700
};
}

// --- Focus : anneau visible au clavier (critere 6) -------------------------
namespace Focus
{
enum : int {
    anneau   = 2,   // epaisseur du trait de focus
    decalage = 2    // espace entre le widget et l'anneau
};
}

// --- Mouvement : deux durees, pas davantage -------------------------------
namespace Mouvement
{
enum : int {
    rapide = 120,   // apparition d'un message
    normal = 180,   // disparition
    maintien = 3000 // duree d'affichage d'un message d'action
};
}

// --- Icones : deux tailles, une seule epaisseur de trait (critere 9) ------
namespace Icone
{
enum : int {
    petite = 16,    // dans un bouton
    grande = 20     // barre laterale, etat vide
};
enum : int { trait = 1 };   // 1.6 px reel : voir icones.cpp (pen 1.6)
}

// Ecrit un nombre de jetons en pixels pour les feuilles de style.
inline QString px(int valeur)
{
    return QString::number(valeur) + QStringLiteral("px");
}
}

#endif // JETONS_H
