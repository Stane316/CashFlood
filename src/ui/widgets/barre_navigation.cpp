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
    , m_entrees()
    , m_page_courante(-1)
{
    setObjectName(QStringLiteral("barreNavigation"));

    auto *disposition = new QHBoxLayout(this);
    disposition->setContentsMargins(0, 0, 0, 0);
    disposition->setSpacing(0);
    disposition->addWidget(m_dock);

    // Les réglages du dock : les mêmes nombres que la référence, nommés une seule fois.
    m_dock->set_taille_base(BarreNavigationMesures::TAILLE_BASE_PX);
    m_dock->set_grossissement(BarreNavigationMesures::GROSSISSEMENT_PX);
    m_dock->set_hauteur_panneau(BarreNavigationMesures::PANNEAU_PX);
    m_dock->set_ecart(BarreNavigationMesures::ECART_PX);
    m_dock->set_marge_bas(BarreNavigationMesures::MARGE_BAS_PX);
    m_dock->set_marge_interne(BarreNavigationMesures::MARGE_INTERNE_PX);
    m_dock->set_arrondi(0.42);
    m_dock->set_distance(170);
    m_dock->set_rebond(true);
    m_dock->set_couleur_accent(QColor(Theme::accent()));

    setFixedHeight(m_dock->hauteur_totale());

    // BO-4 : le signal du socle, avec un objet de contexte (la barre elle-même).
    connect(Theme::notificateur(), &NotificateurTheme::theme_change, this,
            &BarreNavigation::rafraichir_theme);

    // Le compteur de la barre suit la page : une seule source de vérité.
    connect(m_dock, &DockNavigation::element_active, this, [this](int index) {
        if (index >= 0 && index < m_entrees.size() && !m_entrees.at(index).separateur) {
            emit destination_demandee(m_entrees.at(index).page);
        }
    });
}

BarreNavigation::~BarreNavigation() = default;

void BarreNavigation::ajouter_destination(const QString &texte, int page, Icones::Nom icone)
{
    Entree entree;
    entree.texte = texte;
    entree.page = page;
    entree.icone = icone;
    m_entrees.append(entree);
    reconstruire();
}

void BarreNavigation::ajouter_separateur()
{
    Entree entree;
    entree.separateur = true;
    m_entrees.append(entree);
    reconstruire();
}

void BarreNavigation::ajouter_action(int page, const QString &libelle,
                                     std::function<void()> geste, bool separateur_avant)
{
    for (Entree &entree : m_entrees) {
        if (entree.separateur || entree.page != page) {
            continue;
        }
        if (separateur_avant && !entree.menu.isEmpty()) {
            Dock::LigneMenu trait;
            trait.separateur = true;
            entree.menu.append(trait);
        }
        Dock::LigneMenu ligne;
        ligne.libelle = libelle;
        ligne.geste = geste;
        entree.menu.append(ligne);
    }
    reconstruire();
}

void BarreNavigation::set_pastille(int page, const QString &texte, bool point)
{
    bool change = false;
    for (Entree &entree : m_entrees) {
        if (!entree.separateur && entree.page == page) {
            if (entree.pastille != texte || entree.pastille_point != point) {
                change = true;
            }
            entree.pastille = texte;
            entree.pastille_point = point;
        }
    }
    // Rien n'a change : on ne reconstruit pas. Reconstruire detruit et recree les zones de
    // clic, ce qui coute un survol, un focus et une animation a chaque signal — et le 09/12
    // ce chemin a suffi a rendre le dock muet (voir DockNavigation::reconstruire_zones).
    if (change) {
        reconstruire();
    }
}

void BarreNavigation::rafraichir_theme()
{
    // Les icônes sont refaites avec les teintes du nouveau mode. `reconstruire()` repose les
    // éléments du dock : le survol et l'animation en cours sont perdus, ce qui est le prix
    // d'un changement de thème (geste rare) et vaut mieux que des icônes invisibles.
    reconstruire();
    m_dock->rafraichir_theme();
    update();
}

void BarreNavigation::reconstruire()
{
    QVector<Dock::Element> elements;
    for (const Entree &entree : m_entrees) {
        Dock::Element element;
        if (entree.separateur) {
            element.separateur = true;
            elements.append(element);
            continue;
        }
        // L'icône est dessinée à la taille maximale, puis réduite au repos : agrandir une
        // icône de 16 px jusqu'à 28 la rendrait floue, la réduire ne se voit pas.
        element.icone = Icones::deux_etats(entree.icone, BarreNavigationMesures::ICONE_PX,
                                           QColor(Theme::texteSecondaire()),
                                           QColor(Theme::accent()));
        element.libelle = entree.texte;
        element.menu = entree.menu;
        // Un point sans texte est une pastille quand meme : le Dock dessine a partir de
        // `pastille` non vide. On pose donc un caractere invisible, et seul le point sort.
        element.pastille = (entree.pastille.isEmpty() && entree.pastille_point)
                               ? QStringLiteral("!")
                               : entree.pastille;
        element.pastille_point = entree.pastille_point;
        // CORRECTIF 11 (10/12) : on ne pose plus l'etat actif ici. La barre etait
        // reconstruite sur un changement de theme avec l'etat de l'instant, et cet etat
        // restait ensuite fige dans l'element — le dock affichait alors deux sections
        // lumineuses des qu'on changeait de page. L'etat actif n'a qu'un proprietaire :
        // set_element_actif(), appele juste apres, et a chaque changement de page.
        elements.append(element);
    }
    m_dock->set_elements(elements);
    m_dock->set_element_actif(element_de_page(m_page_courante));
    updateGeometry();
}

int BarreNavigation::element_de_page(int page) const
{
    for (int i = 0; i < m_entrees.size(); ++i) {
        if (!m_entrees.at(i).separateur && m_entrees.at(i).page == page) {
            return i;
        }
    }
    return -1;
}

void BarreNavigation::set_page_courante(int page)
{
    m_page_courante = page;
    // Le dock ne coche qu'un élément à la fois et redessine le point de l'élément actif :
    // c'est tout ce que « la barre suit la pile » demande. Depuis le correctif 11, c'est le
    // SEUL chemin qui pose l'état actif — reconstruire() ne le fait plus.
    m_dock->set_element_actif(element_de_page(page));
}

int BarreNavigation::nombre_destinations() const
{
    int nombre = 0;
    for (const Entree &entree : m_entrees) {
        if (!entree.separateur) {
            ++nombre;
        }
    }
    return nombre;
}

QString BarreNavigation::pastille(int page) const
{
    for (const Entree &entree : m_entrees) {
        if (!entree.separateur && entree.page == page) {
            return entree.pastille;
        }
    }
    return QString();
}

DockNavigation *BarreNavigation::dock() const
{
    return m_dock;
}
