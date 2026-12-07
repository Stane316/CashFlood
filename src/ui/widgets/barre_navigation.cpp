// ----------------------------------------------------------------------------
// barre_navigation.cpp
// Rôle    : implementation de barre_navigation.h.
// Module  : M8-U (design I, S8a)   Auteur : Stane   Date : 07/12/2026
// ----------------------------------------------------------------------------
#include "barre_navigation.h"

#include <QColor>
#include <QHBoxLayout>

#include "ui/jetons.h"
#include "ui/theme.h"

BarreNavigation::BarreNavigation(QWidget *parent)
    : QWidget(parent)
    , m_dock(new DockNavigation(this))
    , m_destinations()
    , m_page_courante(-1)
{
    setObjectName(QStringLiteral("barreNavigation"));

    auto *disposition = new QHBoxLayout(this);
    disposition->setContentsMargins(0, 0, 0, 0);
    disposition->setSpacing(0);
    disposition->addWidget(m_dock);

    // Les réglages du dock : les mêmes nombres que la maquette, nommés une seule fois.
    m_dock->set_taille_base(BarreNavigationMesures::TAILLE_BASE_PX);
    m_dock->set_grossissement(BarreNavigationMesures::GROSSISSEMENT_PX);
    m_dock->set_hauteur_panneau(BarreNavigationMesures::PANNEAU_PX);
    m_dock->set_ecart(BarreNavigationMesures::ECART_PX);
    m_dock->set_arrondi(0.5);
    m_dock->set_distance(150);
    m_dock->set_rebond(true);
    m_dock->set_couleur_accent(QColor(Theme::accent()));

    setFixedHeight(m_dock->hauteur_totale());

    // Le compteur de la barre suit la page : une seule source de vérité.
    connect(m_dock, &DockNavigation::element_active, this, [this](int index) {
        if (index >= 0 && index < m_destinations.size()) {
            emit destination_demandee(m_destinations.at(index).page);
        }
    });
}

BarreNavigation::~BarreNavigation() = default;

void BarreNavigation::ajouter_destination(const QString &texte, int page, Icones::Nom icone)
{
    Destination destination;
    destination.texte = texte;
    destination.page = page;
    destination.icone = icone;
    m_destinations.append(destination);
    reconstruire();
}

void BarreNavigation::ajouter_action(int page, const QString &libelle,
                                     std::function<void()> geste, bool separateur_avant)
{
    for (Destination &destination : m_destinations) {
        if (destination.page != page) {
            continue;
        }
        if (separateur_avant && !destination.menu.isEmpty()) {
            Dock::LigneMenu trait;
            trait.separateur = true;
            destination.menu.append(trait);
        }
        Dock::LigneMenu ligne;
        ligne.libelle = libelle;
        ligne.geste = geste;
        destination.menu.append(ligne);
    }
    reconstruire();
}

void BarreNavigation::reconstruire()
{
    QVector<Dock::Element> elements;
    for (const Destination &destination : m_destinations) {
        Dock::Element element;
        // L'icone est dessinee a la taille maximale, puis reduite au repos : agrandir une
        // icone de 16 px jusqu'a 24 la rendrait floue, la reduire ne se voit pas.
        element.icone = Icones::deux_etats(destination.icone, BarreNavigationMesures::ICONE_PX,
                                           QColor(Theme::texteSecondaire()),
                                           QColor(Theme::accent()));
        element.libelle = destination.texte;
        element.menu = destination.menu;
        element.actif = (destination.page == m_page_courante);
        elements.append(element);
    }
    m_dock->set_elements(elements);
    m_dock->set_element_actif(index_de_page(m_page_courante));
    updateGeometry();
}

int BarreNavigation::index_de_page(int page) const
{
    for (int i = 0; i < m_destinations.size(); ++i) {
        if (m_destinations.at(i).page == page) {
            return i;
        }
    }
    return -1;
}

void BarreNavigation::set_page_courante(int page)
{
    m_page_courante = page;
    // Le dock ne coche qu'un élément à la fois et redessine le point de l'élément actif :
    // c'est tout ce que « la barre suit la pile » demande.
    m_dock->set_element_actif(index_de_page(page));
}

int BarreNavigation::nombre_destinations() const
{
    return m_destinations.size();
}

DockNavigation *BarreNavigation::dock() const
{
    return m_dock;
}
