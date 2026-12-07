// ----------------------------------------------------------------------------
// barre_navigation.cpp
// Rôle    : implementation de barre_navigation.h.
// Module  : M8-U (design I, sous-sprint S8a)   Auteur : Stane   Date : 07/12/2026
// ----------------------------------------------------------------------------
#include "barre_navigation.h"

#include <QButtonGroup>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QToolButton>

#include "ui/jetons.h"
#include "ui/theme.h"

BarreNavigation::BarreNavigation(QWidget *parent)
    : QFrame(parent)
    , m_disposition(new QHBoxLayout(this))
    , m_groupe(new QButtonGroup(this))
    , m_page_courante(-1)
{
    setObjectName(QStringLiteral("barreNavigation"));
    setFixedHeight(BarreNavigationMesures::HAUTEUR_PX);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    m_disposition->setContentsMargins(Jetons::Espace::l, 0, Jetons::Espace::l, 0);
    m_disposition->setSpacing(Jetons::Espace::s);

    // Un groupe exclusif : deux destinations ne peuvent pas etre actives a la fois, et
    // cliquer sur celle qui l'est deja ne la decoche pas (contrairement a un bouton seul).
    m_groupe->setExclusive(true);
}

BarreNavigation::~BarreNavigation() = default;

void BarreNavigation::ajouter_destination(const QString &texte, int page, Icones::Nom icone)
{
    auto *bouton = new QToolButton(this);
    bouton->setObjectName(QStringLiteral("boutonDestination"));
    bouton->setText(texte);
    bouton->setCheckable(true);
    bouton->setCursor(Qt::PointingHandCursor);
    // Le clavier passe par les cinq destinations (critere 6 du chantier) : un QToolButton
    // n'est pas dans la chaine de tabulation par defaut, on le declare explicitement.
    bouton->setFocusPolicy(Qt::StrongFocus);
    bouton->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    bouton->setIcon(Icones::deux_etats(icone, BarreNavigationMesures::ICONE_PX,
                                      QColor(Theme::texteSecondaire()),
                                      QColor(Theme::accent())));
    bouton->setIconSize(QSize(BarreNavigationMesures::ICONE_PX,
                              BarreNavigationMesures::ICONE_PX));
    bouton->setAccessibleName(texte);
    bouton->setToolTip(texte);
    bouton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    bouton->setMinimumWidth(96);

    m_groupe->addButton(bouton, page);
    m_boutons.append(bouton);
    m_disposition->addWidget(bouton, 1);

    connect(bouton, &QToolButton::clicked, this, [this, page]() {
        // On ne change rien ici : la fenetre est seule a savoir changer de page.
        emit destination_demandee(page);
    });
}

void BarreNavigation::set_page_courante(int page)
{
    m_page_courante = page;
    for (int i = 0; i < m_boutons.size(); ++i) {
        const int identifiant = m_groupe->id(m_boutons.at(i));
        m_boutons.at(i)->setChecked(identifiant == page);
    }
}

void BarreNavigation::keyPressEvent(QKeyEvent *evenement)
{
    const int nombre = m_boutons.size();
    if (nombre == 0)
    {
        QFrame::keyPressEvent(evenement);
        return;
    }

    int courante = -1;
    for (int i = 0; i < nombre; ++i)
    {
        if (m_boutons.at(i)->hasFocus())
        {
            courante = i;
        }
    }

    int cible = -1;
    switch (evenement->key())
    {
    case Qt::Key_Left:
    case Qt::Key_Up:
        cible = (courante <= 0) ? nombre - 1 : courante - 1;
        break;
    case Qt::Key_Right:
    case Qt::Key_Down:
        cible = (courante < 0 || courante == nombre - 1) ? 0 : courante + 1;
        break;
    case Qt::Key_Home:
        cible = 0;
        break;
    case Qt::Key_End:
        cible = nombre - 1;
        break;
    default:
        // Tout le reste (Tab, Entree, Espace, raccourcis) garde son comportement normal.
        QFrame::keyPressEvent(evenement);
        return;
    }

    // On deplace le focus, on n'active pas : c'est Entree ou Espace qui ouvre la page.
    // Deplacer ET activer ferait defiler les cinq pages en maintenant la fleche.
    m_boutons.at(cible)->setFocus(Qt::ShortcutFocusReason);
    evenement->accept();
}

int BarreNavigation::nombre_destinations() const
{
    return m_boutons.size();
}
