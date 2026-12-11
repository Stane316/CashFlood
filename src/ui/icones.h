// ----------------------------------------------------------------------------
// icones.h
// Rôle : déclarer les pictogrammes vectoriels de l'application.
// Les fichiers SVG sont embarqués par icones.qrc et recolorés à la demande : le module
// remplace `currentColor` par la teinte transmise par l'appelant depuis Theme.
// Si Qt Svg n'est pas disponible, les tracés QPainter de icones.cpp assurent le repli;
// ils conservent la même épaisseur de trait et l'API historique reste utilisable.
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
    // --- Les Seize du lot (aucune n'est retiree) ----------------------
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
    Rechercher,     // loupe pour la recherche textuelle
    Succes,         // cercle coche
    Attention,      // triangle
    Erreur,         // cercle croix
    Vide,           // boite ouverte : etat vide
    TableauDeBord,  // cadran : le tableau de bord

    // --- Les Dix-Huit --------------------------------
    Exporter,       // fleche vers le bas : sortir des donnees (CSV)
    Importer,       // fleche vers le haut : faire entrer un fichier
    Filtres,        // entonnoir : la barre de filtres
    Fermer,         // croix : fermer une fenetre, vider un champ
    Calendrier,     // calendrier : les periodes
    Graphiques,     // barres : la page des graphiques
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

    // --- Les Deux / (10/12) ---------------------------------
    // Le soleil et la lune : la bascule clair / sombre du menu Affichage. Une icone
    // par etat, pour que le pictogramme dise ce que le clic VA faire.
    Soleil,         // soleil : on est en clair, le clic passe en sombre
    Lune            // lune : on est en sombre, le clic revient au clair
};

// Une icone d'une seule couleur, a la taille demandee (16 ou 20 px).
// Meme signature qu'avant le : les appelants ne changent pas.
QPixmap pixmap(Nom nom, int taille, const QColor &couleur);

// Une icone qui change de couleur quand le bouton est coche (navigation) :
// couleur « au repos » pour l'etat normal, « active » pour l'etat selectionne.
QIcon deux_etats(Nom nom, int taille, const QColor &au_repos, const QColor &actif);

// NOUVEAU : une icone de bouton qui sait se peindre DESACTIVEE.
// `normale` sert aux etats Normal / Active / On, `desactivee` a l'etat Disabled.
// C'est ce qui manquait : jusqu'ici un bouton desactive gardait son icone
// normale, blanche sur un fond clair, donc invisible (composants.cpp:89).
QIcon icone_bouton(Nom nom, int taille, const QColor &normale, const QColor &desactivee);

// Les noms qui ont un fichier (36 depuis le 10/12 : les 34 + soleil et lune), pour les tests
// (« aucune icone manquante pour les 34 noms ») et pour la revue.
QVector<Nom> toutes();

// Le nom lisible d'une icone (« supprimer »), et son fichier dans la ressource
// (":/icones/supprimer.svg"). `fichier()` rend une chaine vide pour Aucune.
QString nom(Nom icone);
QString fichier(Nom icone);
}

#endif // ICONES_H
