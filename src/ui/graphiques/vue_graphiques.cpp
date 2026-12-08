// ----------------------------------------------------------------------------
// vue_graphiques.cpp
// Rôle    : implementation de vue_graphiques.h (BO-1, S11a).
// Module  : BO-1 (graphiques sous garde)   Auteur : Stane   Date : 08/12/2026
//
// S11a ne dessine encore rien : ce fichier pose la vue et son etat. Il existe pour
// que le drapeau CASHFLOOD_AVEC_GRAPHIQUES ait un effet VISIBLE et mesurable — un
// onglet qui apparait avec le module et disparait sans lui — au lieu d'un #ifdef
// qui ne changerait que le contenu d'un binaire.
// ----------------------------------------------------------------------------
#ifdef CASHFLOOD_AVEC_GRAPHIQUES

#include "ui/graphiques/vue_graphiques.h"

#include <QLabel>
#include <QVBoxLayout>

#include "ui/jetons.h"
#include "ui/theme.h"

VueGraphiques::VueGraphiques(ServiceBudget *service, QWidget *parent)
    : QWidget(parent)
    , m_service(service)
{
    // Le nom d'objet sert au pilote de recette et aux tests d'interface : c'est lui
    // qui prouve que l'onglet existe quand le module est la, et qu'il n'existe pas
    // sinon.
    setObjectName(QStringLiteral("vue_graphiques"));
    construire_interface();
    rafraichir();
}

void VueGraphiques::construire_interface()
{
    QVBoxLayout *colonne = new QVBoxLayout(this);
    colonne->setContentsMargins(Jetons::Espace::l, Jetons::Espace::l, Jetons::Espace::l,
                                Jetons::Espace::l);
    colonne->setSpacing(Jetons::Espace::s);

    m_texte_etat = new QLabel(this);
    m_texte_etat->setObjectName(QStringLiteral("etat_graphiques"));
    Theme::appliquer_variante(m_texte_etat, QStringLiteral("etiquetteSecondaire"));
    m_texte_etat->setWordWrap(true);
    colonne->addWidget(m_texte_etat);
    colonne->addStretch(1);
}

void VueGraphiques::rafraichir()
{
    if (m_texte_etat == nullptr) {
        return;
    }

    if (m_service == nullptr) {
        m_texte_etat->setText(tr("Aucune donnée : la base n'a pas pu être ouverte."));
        return;
    }

    // S11a : la place est posee, les deux series arrivent avec S11b. La phrase dit ce
    // qui viendra, sans promettre de chiffres qu'aucune serie ne dessine encore.
    m_texte_etat->setText(tr("Les deux graphiques se dessineront ici : les dépenses par "
                             "catégorie, puis les revenus et les dépenses par mois."));
}

#endif // CASHFLOOD_AVEC_GRAPHIQUES
