// ----------------------------------------------------------------------------
// menu.h
// Rôle : construire la barre de menus et ses raccourcis clavier.
// Les menus couvrent les commandes Fichier, Édition, Affichage et Aide; les raccourcis
// principaux permettent de créer, supprimer, actualiser, sauvegarder et quitter.
// Remarque : ce fichier CONSTruit les actions et ne les branche pas. La fenetre les relie a
//            ses propres slots : un menu ne sait pas ce que fait « Nouveau », et il ne doit
// pas le savoir. Une seule exception, voulue : les boutons sont des
// actions du produit, donc habillees par le composant comme les autres.
// ----------------------------------------------------------------------------
#ifndef MENU_H
#define MENU_H

class QAction;
class QMainWindow;

namespace Menu
{
// Les huit actions du produit. Un seul détenteur : la fenetre, qui les relie puis les oublie.
struct Actions
{
    QAction *commandes = nullptr;      // Ctrl+K : palette de commandes
    QAction *nouveau = nullptr;        // Ctrl+N  : le geste principal de l'ecran affiche
    QAction *supprimer = nullptr;      // Suppr   : supprime la ligne selectionnee
    QAction *rafraichir = nullptr;     // F5      : relit les donnees de l'ecran
    QAction *effacer_filtres = nullptr;// Echap   : revient a la liste complete
    QAction *sauvegarder = nullptr;    // Ctrl+S  : sauvegarde la base
    QAction *reinitialiser = nullptr;  //         : remise a zero, double confirmation
    QAction *exporter = nullptr;       // Ctrl+E : exporte les operations filtrees
    QAction *importer_csv = nullptr;   // importe un fichier CSV de transactions
    QAction *rapport_mensuel = nullptr; // produit le rapport de la période budgétaire
    QAction *quitter = nullptr;        // Ctrl+Q
    QAction *charger_exemple = nullptr; // Aide > Charger un exemple
    QAction *a_propos = nullptr;       //         : Aide > A propos
    QAction *theme_sombre = nullptr;   // Ctrl+Maj+T : bascule clair / sombre
};

// Pose la barre de menus sur la fenetre et renvoie les actions, pretes a etre reliees.
Actions construire(QMainWindow *fenetre);
} // namespace Menu

#endif // MENU_H
