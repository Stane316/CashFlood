// ----------------------------------------------------------------------------
// composants.h
// Rôle : les composants d'interface réutilisés dans plusieurs pages.
// Carte · Bouton · EtatVide · MessageAction.
// Remarque : un ecran ne compose plus son style a la main : il demande un
//            composant. Les jetons viennent de jetons.h, les couleurs de
//            theme.h — jamais l'inverse.
// ----------------------------------------------------------------------------
#ifndef COMPOSANTS_H
#define COMPOSANTS_H

#include <QFrame>
#include <QPixmap>
#include <QString>
#include <QStringList>

#include <functional>

#include "ui/icones.h"

class QAbstractItemView;
class QFont;
class QPushButton;
class QVBoxLayout;
class QLabel;
class QTableWidget;
class QTableWidgetItem;
class QTableView;

namespace Composants
{
// les trois variantes de bouton du produit. Il n'y en a pas d'autre.
enum class Variante
{
    Principal,
    Secondaire,
    Danger
};

// Appliquer à un bouton existant sa variante visuelle, son icône et sa hauteur sans changer
// son nom d'objet.
void habiller_bouton(QPushButton *bouton, Variante variante,
                     Icones::Nom icone = Icones::Nom::Aucune);

// une carte (surface, bordure, rayon, marge interne standard).
QFrame *carte(QWidget *parent = nullptr);

// bis : bouton de navigation de la barre laterale (icone + texte, etat coche).
QPushButton *bouton_navigation(const QString &texte, Icones::Nom icone, QWidget *parent = nullptr);

// le tableau du produit (transactions). En-tetes, selection par ligne, pas de
// grille, colonnes numeriques alignees a droite, aucune retouche possible au clavier.
// « Chiffres tabulaires » : Qt 5.12 n'expose pas les options de police OpenType
// (QFont::setFeature date de Qt 6) ; on obtient l'alignement des colonnes par la
// largeur fixe des colonnes numeriques et l'alignement a droite.
QTableWidget *tableau(const QStringList &entetes, QWidget *parent = nullptr);

// Une cellule de texte, alignee verticalement au centre.
QTableWidgetItem *cellule(const QString &texte,
                          Qt::Alignment alignement = Qt::AlignLeft | Qt::AlignVCenter);

// Une cellule de montant : alignee a droite, en vert si positif, en rouge si negatif.
QTableWidgetItem *cellule_montant(const QString &texte, bool negatif);

// la meme allure que, mais pour une VUE branchee sur un modele et un proxy
// (règle des transactions, 2.4). C'est ce que demande tout ecran qui doit trier ou filtrer sans
// recharger la base. Les styles sont communs (theme.cpp vise QTableView, donc aussi
// QTableWidget qui en herite).
QTableView *vue_tableau(QWidget *parent = nullptr);

// les deux boites du produit. Les boutons standards de Qt s'affichent en anglais
// tant qu'aucun fichier de traduction n'est charge (« Yes », « No », « OK ») : on nomme
// donc les notres, en francais, et on les habille comme le reste.
// Renvoie vrai si l'utilisateur confirme.
bool confirmer(QWidget *parent, const QString &titre, const QString &texte,
               const QString &verbe, bool danger = false);

// Informe et attend le clic sur « Compris ».
void informer(QWidget *parent, const QString &titre, const QString &texte);

// la pastille d'une categorie -- un disque plein de sa couleur,
// ou CERCLÉ ET VIDE quand la categorie n'a pas de couleur. Jamais un gris plein : il se
// confondrait avec la teinte neutre de « Divers », et l'utilisateur croirait avoir choisi.
// Une seule definition pour tout le produit : la meme image sert de decoration dans les deux
// tableaux et d'icone dans les deux listes deroulantes.
QPixmap pastille_categorie(const QString &couleur, int taille = 12);

// Police des montants : privilégier des chiffres tabulaires pour aligner les valeurs.
// Qt 5.12 n'expose PAS les options OpenType (QFont::setFeature date de Qt 6) : on ne peut pas
// demander « tnum ». On MESURE donc la police : si ses dix chiffres n'ont pas la meme avance,
// on essaie les familles installees sur la machine, dans l'ordre d'une liste courte, et on
// garde la premiere dont les chiffres s'alignent. Si aucune ne convient, on renvoie la police
// d'origine : le produit reste lisible, et c'est la mesure qui le dit, pas une impression.
QFont police_montants();

// Même recherche, avec une liste de familles et une fonction de mesure fournies par l'appelant.
// Cette surcharge permet de tester le repli vers une police de secours indépendamment des
// polices installées sur la machine.
QFont police_montants(const QFont &depart, const QStringList &familles,
                      const std::function<bool(const QFont &)> &mesure);

// Vrai si les dix chiffres de la police ont exactement la meme avance (donc s'alignent
// verticalement d'une ligne a l'autre). Public : le harnais du lot le verifie directement.
bool chiffres_tabulaires(const QFont &police);

// Deselection (correctif du 10/12) : rend une liste « desélectionnable ». Sans cela, une
// ligne cliquee par erreur restait selectionnee : un clic dans la partie vide de la liste ne
// faisait rien, et Echap non plus. Les boutons de la page restaient donc actifs sur une
// categorie qu'on ne voulait plus (mesure du 10/12 sur la page Categories : clic dans le vide
// -> 1 ligne toujours selectionnee).
// Pose un filtre d'evenement sur la vue et sur son viewport ; le filtre appartient a la vue
// et disparait avec elle. Ne prend effet que sur une vue qui a un modele : rend false sinon.
// Idempotent : un second appel ne pose pas un second filtre.
bool permettre_deselection(QAbstractItemView *vue);

// Ordonner la navigation clavier selon la disposition visuelle, de haut en bas puis de gauche
// à droite. À appeler une fois la géométrie connue, lorsque la page et la fenêtre sont affichées.
int declarer_ordre_tabulation(QWidget *conteneur);
}

#endif // COMPOSANTS_H
