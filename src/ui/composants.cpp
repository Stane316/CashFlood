// ----------------------------------------------------------------------------
// composants.cpp
// Role : implementation de composants.h.
// Module : M8-U, lots U-2 et U-4   Date : 03/12/2026
// ----------------------------------------------------------------------------
#include "composants.h"

#include <QPushButton>

#include "ui/jetons.h"
#include "ui/theme.h"

void Composants::habiller_bouton(QPushButton *bouton, Variante variante, Icones::Nom icone)
{
    if (bouton == nullptr)
        return;

    // La feuille vient de Theme (les couleurs restent la-bas) ; la variante dit
    // seulement laquelle des trois choisir.
    switch (variante) {
    case Variante::Principal:
        Theme::appliquer_variante(bouton, QStringLiteral("boutonPrincipal"));
        break;
    case Variante::Danger:
        Theme::appliquer_variante(bouton, QStringLiteral("boutonDanger"));
        break;
    case Variante::Secondaire:
        Theme::appliquer_variante(bouton, QStringLiteral("boutonSecondaire"));
        break;
    }

    bouton->setCursor(Qt::PointingHandCursor);
    bouton->setMinimumHeight(Jetons::Espace::xxl + Jetons::Espace::xs);   // 36 px

    if (icone != Icones::Nom::Aucune) {
        // La couleur de l'icone suit la variante : blanche sur un fond plein,
        // celle du texte sur un fond clair.
        const QColor couleur = (variante == Variante::Secondaire)
                                   ? QColor(Theme::textePrincipal())
                                   : QColor(Theme::texteSurFondPlein());
        bouton->setIcon(Icones::deux_etats(icone, Jetons::Icone::petite, couleur, couleur));
        bouton->setIconSize(QSize(Jetons::Icone::petite, Jetons::Icone::petite));
    }
}

QFrame *Composants::carte(QWidget *parent)
{
    auto *carte = new QFrame(parent);
    carte->setObjectName(QStringLiteral("carte"));
    return carte;
}

QPushButton *Composants::bouton_navigation(const QString &texte, Icones::Nom icone, QWidget *parent)
{
    auto *bouton = new QPushButton(texte, parent);
    bouton->setObjectName(QStringLiteral("boutonNavigation"));
    bouton->setCheckable(true);
    bouton->setCursor(Qt::PointingHandCursor);
    // Le focus clavier doit etre possible partout (critere 6) : un bouton de
    // navigation est un bouton comme un autre.
    bouton->setFocusPolicy(Qt::StrongFocus);
    bouton->setIcon(Icones::deux_etats(icone, Jetons::Icone::grande,
                                       QColor(Theme::texteSurLaterale()),
                                       QColor(Theme::texteSurFondPlein())));
    bouton->setIconSize(QSize(Jetons::Icone::grande, Jetons::Icone::grande));
    return bouton;
}
