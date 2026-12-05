// ----------------------------------------------------------------------------
// composants.cpp
// Role : implementation de composants.h.
// Module : M8-U, lots U-2 et U-4   Date : 03/12/2026
// ----------------------------------------------------------------------------
#include "composants.h"

#include <QApplication>
#include <QFontDatabase>
#include <QFontMetricsF>
#include <QHeaderView>
#include <QMessageBox>
#include <QPushButton>
#include <QTableView>
#include <QTableWidget>
#include <QTableWidgetItem>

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

QTableWidget *Composants::tableau(const QStringList &entetes, QWidget *parent)
{
    auto *tableau = new QTableWidget(0, entetes.size(), parent);
    tableau->setHorizontalHeaderLabels(entetes);

    // Le tableau du produit : pas de grille, une ligne sur deux teintee, selection par
    // ligne entiere, aucune case modifiable a la main.
    tableau->setShowGrid(false);
    tableau->setAlternatingRowColors(true);
    tableau->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableau->setSelectionMode(QAbstractItemView::SingleSelection);
    tableau->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableau->setWordWrap(false);
    tableau->verticalHeader()->setVisible(false);
    tableau->verticalHeader()->setDefaultSectionSize(Jetons::Espace::xxl + Jetons::Espace::l); // 48 px
    tableau->horizontalHeader()->setHighlightSections(false);
    tableau->horizontalHeader()->setSectionsClickable(false);
    tableau->setFrameShape(QFrame::NoFrame);
    tableau->setFocusPolicy(Qt::StrongFocus);
    return tableau;
}

QTableWidgetItem *Composants::cellule(const QString &texte, Qt::Alignment alignement)
{
    auto *element = new QTableWidgetItem(texte);
    element->setTextAlignment(alignement);
    element->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
    return element;
}

QTableWidgetItem *Composants::cellule_montant(const QString &texte, bool negatif)
{
    // Chiffres tabulaires (lot U-6) : c'est ici, et pas dans chaque page, que les montants
    // prennent la police qui aligne les colonnes verticalement.
    auto *element = cellule(texte, Qt::AlignRight | Qt::AlignVCenter);
    // La couleur vient du theme, jamais d'une valeur ecrite ici (critere 1 de M8-U).
    element->setForeground(QColor(negatif ? Theme::negatif() : Theme::positif()));
    QFont police = Composants::police_montants();
    police.setWeight(QFont::DemiBold);
    element->setFont(police);
    return element;
}

bool Composants::confirmer(QWidget *parent, const QString &titre, const QString &texte,
                           const QString &verbe, bool danger)
{
    QMessageBox boite(parent);
    boite.setWindowTitle(titre);
    boite.setText(texte);
    boite.setIcon(danger ? QMessageBox::Warning : QMessageBox::Question);

    QPushButton *valider = boite.addButton(verbe,
                                           danger ? QMessageBox::DestructiveRole
                                                  : QMessageBox::AcceptRole);
    QPushButton *annuler = boite.addButton(QObject::tr("Annuler"), QMessageBox::RejectRole);
    habiller_bouton(valider, danger ? Variante::Danger : Variante::Principal);
    habiller_bouton(annuler, Variante::Secondaire);
    // Le bouton sur se choisit par defaut : une touche Entree par megarde ne detruit rien.
    boite.setDefaultButton(annuler);
    boite.exec();
    return boite.clickedButton() == valider;
}

void Composants::informer(QWidget *parent, const QString &titre, const QString &texte)
{
    QMessageBox boite(parent);
    boite.setWindowTitle(titre);
    boite.setText(texte);
    boite.setIcon(QMessageBox::Information);
    QPushButton *compris = boite.addButton(QObject::tr("Compris"), QMessageBox::AcceptRole);
    habiller_bouton(compris, Variante::Principal);
    boite.setDefaultButton(compris);
    boite.exec();
}

QTableView *Composants::vue_tableau(QWidget *parent)
{
    auto *vue = new QTableView(parent);
    vue->setShowGrid(false);
    vue->setAlternatingRowColors(true);
    vue->setSelectionBehavior(QAbstractItemView::SelectRows);
    vue->setSelectionMode(QAbstractItemView::SingleSelection);
    vue->setEditTriggers(QAbstractItemView::NoEditTriggers);
    vue->setWordWrap(false);
    vue->verticalHeader()->setVisible(false);
    vue->verticalHeader()->setDefaultSectionSize(Jetons::Espace::xxl + Jetons::Espace::l); // 48 px
    vue->horizontalHeader()->setHighlightSections(false);
    // Les en-tetes sont cliquables : c'est le tri de la fiche M4 (R7).
    vue->horizontalHeader()->setSectionsClickable(true);
    vue->horizontalHeader()->setSortIndicatorShown(true);
    vue->setFrameShape(QFrame::NoFrame);
    vue->setFocusPolicy(Qt::StrongFocus);
    // Tri par la valeur (Qt::UserRole) : c'est le proxy qui la declare, la vue s'y range.
    vue->setSortingEnabled(false);
    return vue;
}

// ------------------------------------------------------------------------------------------
// Police des montants (lot U-6). Mesure, pas espoir : on compare l'avance des dix chiffres.
// ------------------------------------------------------------------------------------------
namespace
{
// Les familles essayees, dans l'ordre. Toutes sont presentes sur Windows (kit du professeur)
// ou sur une installation Linux standard ; aucune dependance n'est ajoutee au projet.
const char *const FAMILLES_A_CHIFFRES_TABULAIRES[] = {
    "Segoe UI", "DejaVu Sans", "Liberation Sans", "Verdana", "Tahoma", "Noto Sans"
};
}

bool Composants::chiffres_tabulaires(const QFont &police)
{
    const QFontMetricsF mesures(police);
    const qreal reference = mesures.horizontalAdvance(QLatin1Char('0'));
    for (char chiffre = '1'; chiffre <= '9'; ++chiffre) {
        if (!qFuzzyCompare(mesures.horizontalAdvance(QLatin1Char(chiffre)), reference))
            return false;
    }
    return true;
}

QFont Composants::police_montants()
{
    // 1. La police du produit convient-elle deja ? C'est le cas le plus frequent : on ne
    //    change alors RIEN a l'apparence, on le constate.
    QFont candidate = QApplication::font();
    if (chiffres_tabulaires(candidate))
        return candidate;

    // 2. Sinon, on essaie les familles installees, en gardant le corps et la graisse du produit.
    const QStringList disponibles = QFontDatabase().families();
    for (const char *famille : FAMILLES_A_CHIFFRES_TABULAIRES) {
        const QString nom = QString::fromLatin1(famille);
        if (!disponibles.contains(nom, Qt::CaseInsensitive))
            continue;
        candidate = QApplication::font();
        candidate.setFamily(nom);
        if (chiffres_tabulaires(candidate))
            return candidate;
    }

    // 3. Aucune : on renvoie la police d'origine plutot qu'une police au hasard.
    return QApplication::font();
}
