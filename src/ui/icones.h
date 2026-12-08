// ----------------------------------------------------------------------------
// icones.h
// Role : les pictogrammes de l'application, dessines au trait (lot U-3).
// Module : M8-U, lot U-3   Auteur : Stane   Date : 03/12/2026
// Remarque : aucune image externe, aucun fichier .qrc, aucune dependance QtSvg.
//            Chaque icone est un trace QPainter dans une grille de 24 x 24,
//            mis a l'echelle demandee. Meme famille, meme epaisseur de trait :
//            c'est ce qui rend l'ensemble homogene (critere de sortie 9).
//            La couleur est TOUJOURS passee par l'appelant, qui la prend dans
//            Theme : aucune couleur n'est ecrite ici (critere de sortie 1).
// ----------------------------------------------------------------------------
#ifndef ICONES_H
#define ICONES_H

#include <QColor>
#include <QIcon>
#include <QPixmap>

namespace Icones
{
enum class Nom
{
    Aucune,
    Comptes,        // carte a puce : la section des comptes
    Transactions,   // deux fleches : entree / sortie
    Budgets,        // cible : un plafond a tenir
    Categories,     // etiquette
    Reglages,       // roue crantee
    Ajouter,        // plus
    Modifier,       // crayon
    Supprimer,      // corbeille
    Monter,         // chevron haut
    Descendre,      // chevron bas
    Rechercher,     // loupe (prepare M6)
    Succes,         // cercle coche
    Attention,      // triangle
    Erreur,         // cercle croix
    Vide,           // boite ouverte : etat vide
    TableauDeBord   // cadran a trois aiguilles : le tableau de bord (BO-8)
};

// Une icone d'une seule couleur, a la taille demandee (16 ou 20 px).
QPixmap pixmap(Nom nom, int taille, const QColor &couleur);

// Une icone qui change de couleur quand le bouton est coche (navigation) :
// couleur « au repos » pour l'etat normal, « active » pour l'etat selectionne.
QIcon deux_etats(Nom nom, int taille, const QColor &au_repos, const QColor &actif);
}

#endif // ICONES_H
