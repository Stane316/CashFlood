// ----------------------------------------------------------------------------
// icones.h
// Role : les pictogrammes de l'application, dessines au trait.
// Module : M8-U lot U-3, refonte au Lot 1 sprint 02 (icones Lucide en SVG)
// Auteur : Stane   Date : 03/12/2026, refonte le 09/12/2026
// Remarque : depuis le sprint 02 du Lot 1, les icones sont des fichiers SVG Lucide
//            (licence ISC, voir icones/LICENCE_LUCIDE.txt) embarques par
//            icones.qrc et recolorés a la demande : le SVG porte `currentColor`,
//            le module le remplace par la couleur demandee avant de le rendre.
//            Aucune couleur n'est ecrite ici : elle est TOUJOURS passee par
//            l'appelant, qui la prend dans Theme.
//            Les tracés QPainter d'origine (lot U-3) restent dans icones.cpp :
//            ils servent de REPLI si l'installation Qt n'a pas le module Svg
//            (qtHaveModule(svg) teste dans ui.pri), et ils restent la reference
//            de l'epaisseur de trait du produit (1,6 unite sur une grille de 24).
//            L'API d'origine ne change pas : les appelants existants compilent
//            tels quels (pixmap, deux_etats) ; le sprint AJOUTE deux fonctions.
// ----------------------------------------------------------------------------
#ifndef ICONES_H
#define ICONES_H

#include <QColor>
#include <QIcon>
#include <QPixmap>
#include <QString>
#include <QVector>

namespace Icones
{
enum class Nom
{
    // --- Les Seize du lot U-3 (aucune n'est retiree) ----------------------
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
    TableauDeBord,  // cadran : le tableau de bord (BO-8)

    // --- Les Dix-Huit du sprint 02 (Lot 1) --------------------------------
    Exporter,       // fleche vers le bas : sortir des donnees (CSV)
    Importer,       // fleche vers le haut : faire entrer un fichier
    Filtres,        // entonnoir : la barre de filtres (sprint 03)
    Fermer,         // croix : fermer une fenetre, vider un champ
    Calendrier,     // calendrier : les periodes
    Graphiques,     // barres : la page des graphiques (BO-1)
    Argent,         // portefeuille : les soldes
    Reinitialiser,  // fleche circulaire : remettre a zero (bouton des filtres)
    Aide,           // point d'interrogation : l'aide
    Info,           // i : une information neutre
    FlecheGauche,   // fleche : revenir en arriere
    FlecheDroite,   // fleche : avancer
    ChevronGauche,  // chevron : deplier vers la gauche
    ChevronDroite,  // chevron : deplier vers la droite
    Liste,          // lignes : une liste, un tableau
    Enregistrer,    // disquette : enregistrer un fichier
    Afficher,       // oeil : montrer un mot de passe, voir un detail
    Ouvrir,         // dossier ouvert : ouvrir un fichier ou un dossier

    // --- Les Deux du Lot 2 / BO-4 (10/12) ---------------------------------
    // Le soleil et la lune : la bascule clair / sombre du menu Affichage. Une icone
    // par etat, pour que le pictogramme dise ce que le clic VA faire.
    Soleil,         // soleil : on est en clair, le clic passe en sombre
    Lune            // lune : on est en sombre, le clic revient au clair
};

// Une icone d'une seule couleur, a la taille demandee (16 ou 20 px).
// Meme signature qu'avant le sprint 02 : les appelants ne changent pas.
QPixmap pixmap(Nom nom, int taille, const QColor &couleur);

// Une icone qui change de couleur quand le bouton est coche (navigation) :
// couleur « au repos » pour l'etat normal, « active » pour l'etat selectionne.
QIcon deux_etats(Nom nom, int taille, const QColor &au_repos, const QColor &actif);

// NOUVEAU (sprint 02) : une icone de bouton qui sait se peindre DESACTIVEE.
// `normale` sert aux etats Normal / Active / On, `desactivee` a l'etat Disabled.
// C'est ce qui manquait : jusqu'ici un bouton desactive gardait son icone
// normale, blanche sur un fond clair, donc invisible (composants.cpp:89).
QIcon icone_bouton(Nom nom, int taille, const QColor &normale, const QColor &desactivee);

// Les noms qui ont un fichier (36 depuis le 10/12 : les 34 du sprint 02 + soleil et lune), pour les tests
// (« aucune icone manquante pour les 34 noms ») et pour la revue.
QVector<Nom> toutes();

// Le nom lisible d'une icone (« supprimer »), et son fichier dans la ressource
// (":/icones/supprimer.svg"). `fichier()` rend une chaine vide pour Aucune.
QString nom(Nom icone);
QString fichier(Nom icone);
}

#endif // ICONES_H
