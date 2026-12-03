// ----------------------------------------------------------------------------
// composants.h
// Role : les briques d'interface communes (lots U-2 et U-4 du chantier M8-U).
//        C1 Carte · C2 Bouton · C6 EtatVide · C5 MessageAction.
// Module : M8-U, lots U-2 et U-4   Date : 03/12/2026
// Remarque : un ecran ne compose plus son style a la main : il demande un
//            composant. Les jetons viennent de jetons.h, les couleurs de
//            theme.h — jamais l'inverse.
// ----------------------------------------------------------------------------
#ifndef COMPOSANTS_H
#define COMPOSANTS_H

#include <QFrame>
#include <QString>
#include <QStringList>

#include "ui/icones.h"

class QPushButton;
class QVBoxLayout;
class QLabel;
class QTableWidget;
class QTableWidgetItem;

namespace Composants
{
// C2 : les trois variantes de bouton du produit. Il n'y en a pas d'autre.
enum class Variante
{
    Principal,
    Secondaire,
    Danger
};

// C2 : donne a un bouton existant sa variante, son icone et sa hauteur.
//       On habille le bouton de la maquette au lieu de le remplacer : aucune
//       ligne de .ui n'est perdue, et le nom d'objet reste celui que le code
//       connait deja.
void habiller_bouton(QPushButton *bouton, Variante variante, Icones::Nom icone = Icones::Nom::Aucune);

// C1 : une carte (surface, bordure, rayon, marge interne standard).
QFrame *carte(QWidget *parent = nullptr);

// C2 bis : bouton de navigation de la barre laterale (icone + texte, etat coche).
QPushButton *bouton_navigation(const QString &texte, Icones::Nom icone, QWidget *parent = nullptr);

// C8 : le tableau du produit (lot L1 / M4-U2). En-tetes, selection par ligne, pas de
// grille, colonnes numeriques alignees a droite, aucune retouche possible au clavier.
// « Chiffres tabulaires » : Qt 5.12 n'expose pas les options de police OpenType
// (QFont::setFeature date de Qt 6) ; on obtient l'alignement des colonnes par la
// largeur fixe des colonnes numeriques et l'alignement a droite. Voir lot U-6.
QTableWidget *tableau(const QStringList &entetes, QWidget *parent = nullptr);

// Une cellule de texte, alignee verticalement au centre.
QTableWidgetItem *cellule(const QString &texte, Qt::Alignment alignement = Qt::AlignLeft | Qt::AlignVCenter);

// Une cellule de montant : alignee a droite, en vert si positif, en rouge si negatif.
QTableWidgetItem *cellule_montant(const QString &texte, bool negatif);
}

#endif // COMPOSANTS_H
