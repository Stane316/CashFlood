// ----------------------------------------------------------------------------
// icones.cpp
// Role : implementation de icones.h (tracés QPainter, grille 24 x 24).
// Module : M8-U, lot U-3   Auteur : Stane   Date : 03/12/2026
// ----------------------------------------------------------------------------
#include "icones.h"

#include <QPainter>
#include <QPainterPath>
#include <QtMath>

namespace
{
// Toutes les icones sont dessinees dans un carre de 24 unitees, puis mises a
// l'echelle. Une seule epaisseur de trait (1.6 unitee) : c'est ce qui donne la
// meme « famille » visuelle a l'ensemble, quelle que soit la taille finale.
const qreal GRILLE = 24.0;
const qreal TRAIT = 1.6;

void dessiner(QPainter &peintre, Icones::Nom nom)
{
    // Le stylo (couleur et epaisseur) est pose par l'appelant : cette fonction ne
    // connait que la GEOMETRIE du trace, jamais une couleur.
    switch (nom) {
    case Icones::Nom::Comptes:
        // Carte a puce : contour + bande magnetique.
        peintre.drawRoundedRect(QRectF(2.5, 5.5, 19.0, 13.0), 2.5, 2.5);
        peintre.drawLine(QPointF(2.5, 10.0), QPointF(21.5, 10.0));
        peintre.drawLine(QPointF(6.5, 14.5), QPointF(11.0, 14.5));
        break;

    case Icones::Nom::Transactions: {
        // Deux fleches opposees : une entree, une sortie.
        peintre.drawLine(QPointF(7.0, 4.5), QPointF(7.0, 19.5));
        peintre.drawLine(QPointF(7.0, 19.5), QPointF(4.0, 16.5));
        peintre.drawLine(QPointF(7.0, 19.5), QPointF(10.0, 16.5));
        peintre.drawLine(QPointF(17.0, 19.5), QPointF(17.0, 4.5));
        peintre.drawLine(QPointF(17.0, 4.5), QPointF(14.0, 7.5));
        peintre.drawLine(QPointF(17.0, 4.5), QPointF(20.0, 7.5));
        break;
    }

    case Icones::Nom::Budgets:
        peintre.drawEllipse(QPointF(12.0, 12.0), 8.5, 8.5);
        peintre.drawEllipse(QPointF(12.0, 12.0), 4.0, 4.0);
        peintre.drawLine(QPointF(12.0, 12.0), QPointF(18.0, 6.0));
        break;

    case Icones::Nom::Categories: {
        // Etiquette a coin coupe.
        QPainterPath chemin;
        chemin.moveTo(3.0, 11.5);
        chemin.lineTo(11.5, 3.0);
        chemin.lineTo(20.5, 3.0);
        chemin.lineTo(20.5, 12.0);
        chemin.lineTo(12.0, 20.5);
        chemin.closeSubpath();
        peintre.drawPath(chemin);
        peintre.drawEllipse(QPointF(16.0, 7.5), 1.6, 1.6);
        break;
    }

    case Icones::Nom::Reglages:
        // Roue crantee simplifiee : cercle + huit rayons.
        peintre.drawEllipse(QPointF(12.0, 12.0), 6.0, 6.0);
        peintre.drawEllipse(QPointF(12.0, 12.0), 2.2, 2.2);
        for (int i = 0; i < 8; ++i) {
            const qreal angle = (3.14159265 / 4.0) * i;
            const qreal x1 = 12.0 + 6.8 * qCos(angle);
            const qreal y1 = 12.0 + 6.8 * qSin(angle);
            const qreal x2 = 12.0 + 9.4 * qCos(angle);
            const qreal y2 = 12.0 + 9.4 * qSin(angle);
            peintre.drawLine(QPointF(x1, y1), QPointF(x2, y2));
        }
        break;

    case Icones::Nom::TableauDeBord:
        // Trois barres de hauteurs differentes, posees sur une ligne : l'image d'un tableau de
        // bord, et rien d'autre. Un premier essai en demi-cercle + aiguille (le 07/12) ne se
        // lisait pas a 36 px : on aurait dit un appareil photo. Trois barres se reconnaissent
        // a toutes les tailles, et c'est la meme famille de trait que les autres icones.
        peintre.drawLine(QPointF(5.0, 18.5), QPointF(5.0, 12.0));
        peintre.drawLine(QPointF(12.0, 18.5), QPointF(12.0, 6.5));
        peintre.drawLine(QPointF(19.0, 18.5), QPointF(19.0, 9.5));
        peintre.drawLine(QPointF(3.5, 21.0), QPointF(20.5, 21.0));
        break;

    case Icones::Nom::Ajouter:
        peintre.drawLine(QPointF(12.0, 5.0), QPointF(12.0, 19.0));
        peintre.drawLine(QPointF(5.0, 12.0), QPointF(19.0, 12.0));
        break;

    case Icones::Nom::Modifier:
        // Crayon incline.
        peintre.drawLine(QPointF(5.0, 19.0), QPointF(8.0, 18.2));
        peintre.drawLine(QPointF(5.0, 19.0), QPointF(5.8, 16.0));
        peintre.drawLine(QPointF(5.8, 16.0), QPointF(16.0, 5.8));
        peintre.drawLine(QPointF(16.0, 5.8), QPointF(18.8, 8.6));
        peintre.drawLine(QPointF(18.8, 8.6), QPointF(8.6, 18.8));
        peintre.drawLine(QPointF(8.6, 18.8), QPointF(5.0, 19.0));
        break;

    case Icones::Nom::Supprimer:
        peintre.drawLine(QPointF(4.5, 7.0), QPointF(19.5, 7.0));
        peintre.drawLine(QPointF(9.5, 7.0), QPointF(9.5, 4.5));
        peintre.drawLine(QPointF(9.5, 4.5), QPointF(14.5, 4.5));
        peintre.drawLine(QPointF(14.5, 4.5), QPointF(14.5, 7.0));
        peintre.drawLine(QPointF(6.5, 7.0), QPointF(7.6, 20.0));
        peintre.drawLine(QPointF(7.6, 20.0), QPointF(16.4, 20.0));
        peintre.drawLine(QPointF(16.4, 20.0), QPointF(17.5, 7.0));
        peintre.drawLine(QPointF(10.5, 10.5), QPointF(10.8, 16.5));
        peintre.drawLine(QPointF(13.5, 10.5), QPointF(13.2, 16.5));
        break;

    case Icones::Nom::Monter:
        peintre.drawLine(QPointF(6.0, 15.0), QPointF(12.0, 9.0));
        peintre.drawLine(QPointF(12.0, 9.0), QPointF(18.0, 15.0));
        break;

    case Icones::Nom::Descendre:
        peintre.drawLine(QPointF(6.0, 9.0), QPointF(12.0, 15.0));
        peintre.drawLine(QPointF(12.0, 15.0), QPointF(18.0, 9.0));
        break;

    case Icones::Nom::Rechercher:
        peintre.drawEllipse(QPointF(10.5, 10.5), 6.0, 6.0);
        peintre.drawLine(QPointF(15.0, 15.0), QPointF(20.0, 20.0));
        break;

    case Icones::Nom::Succes:
        peintre.drawEllipse(QPointF(12.0, 12.0), 8.5, 8.5);
        peintre.drawLine(QPointF(7.8, 12.2), QPointF(10.8, 15.2));
        peintre.drawLine(QPointF(10.8, 15.2), QPointF(16.4, 9.2));
        break;

    case Icones::Nom::Attention:
        peintre.drawLine(QPointF(12.0, 4.0), QPointF(21.0, 19.5));
        peintre.drawLine(QPointF(21.0, 19.5), QPointF(3.0, 19.5));
        peintre.drawLine(QPointF(3.0, 19.5), QPointF(12.0, 4.0));
        peintre.drawLine(QPointF(12.0, 9.5), QPointF(12.0, 14.0));
        peintre.drawPoint(QPointF(12.0, 16.6));
        break;

    case Icones::Nom::Erreur:
        peintre.drawEllipse(QPointF(12.0, 12.0), 8.5, 8.5);
        peintre.drawLine(QPointF(9.0, 9.0), QPointF(15.0, 15.0));
        peintre.drawLine(QPointF(15.0, 9.0), QPointF(9.0, 15.0));
        break;

    case Icones::Nom::Vide:
        // Boite ouverte : le geste d'accueil d'un etat vide.
        peintre.drawLine(QPointF(3.5, 13.0), QPointF(7.5, 13.0));
        peintre.drawLine(QPointF(7.5, 13.0), QPointF(9.0, 16.0));
        peintre.drawLine(QPointF(9.0, 16.0), QPointF(15.0, 16.0));
        peintre.drawLine(QPointF(15.0, 16.0), QPointF(16.5, 13.0));
        peintre.drawLine(QPointF(16.5, 13.0), QPointF(20.5, 13.0));
        peintre.drawLine(QPointF(20.5, 13.0), QPointF(20.5, 20.0));
        peintre.drawLine(QPointF(20.5, 20.0), QPointF(3.5, 20.0));
        peintre.drawLine(QPointF(3.5, 20.0), QPointF(3.5, 13.0));
        peintre.drawLine(QPointF(12.0, 3.5), QPointF(12.0, 10.5));
        peintre.drawLine(QPointF(12.0, 10.5), QPointF(9.5, 8.0));
        peintre.drawLine(QPointF(12.0, 10.5), QPointF(14.5, 8.0));
        break;

    case Icones::Nom::Aucune:
        break;
    }
}
}

QPixmap Icones::pixmap(Nom nom, int taille, const QColor &couleur)
{
    // Deux fois la resolution demandee : l'icone reste nette sur un ecran
    // a densite elevee, sans fichier supplementaire.
    const qreal rapport = 2.0;
    QPixmap image(int(taille * rapport), int(taille * rapport));
    image.setDevicePixelRatio(rapport);
    image.fill(Qt::transparent);

    if (nom == Nom::Aucune) {
        return image;
    }

    QPainter peintre(&image);
    peintre.setRenderHint(QPainter::Antialiasing, true);
    peintre.scale(taille / GRILLE, taille / GRILLE);

    QPen stylo(couleur, TRAIT);
    stylo.setCapStyle(Qt::RoundCap);
    stylo.setJoinStyle(Qt::RoundJoin);
    peintre.setPen(stylo);
    peintre.setBrush(Qt::NoBrush);
    dessiner(peintre, nom);
    peintre.end();
    return image;
}

QIcon Icones::deux_etats(Nom nom, int taille, const QColor &au_repos, const QColor &actif)
{
    QIcon icone;
    icone.addPixmap(pixmap(nom, taille, au_repos), QIcon::Normal, QIcon::Off);
    icone.addPixmap(pixmap(nom, taille, actif), QIcon::Normal, QIcon::On);
    icone.addPixmap(pixmap(nom, taille, actif), QIcon::Active, QIcon::Off);
    return icone;
}
