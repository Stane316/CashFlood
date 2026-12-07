// ----------------------------------------------------------------------------
// barre_navigation.h
// Rôle    : la barre de navigation en bas de la fenêtre (composant C11 du chantier
//           M8-U). Cinq destinations, une seule active, un menu par destination.
// Module  : M8-U (design I, S8a)   Auteur : Stane   Date : 07/12/2026
// Remarque : ce composant ne connaît AUCUNE page : il annonce « on a demandé la destination 3 »
//            et la fenêtre décide. C'est ce qui permet de remplacer le contenant sans toucher
//            aux cinq afficher_page(0..4).
//
//            Depuis la révision du 07/12 (dock), l'aspect est confié au composant Dock, qui est
//            le portage Qt du <Dock /> de React Bits : grossissement sous le pointeur, ressort
//            par élément, tuiles, étiquettes, point de l'élément actif, menu contextuel.
//            Cette classe reste l'ADAPTATEUR : elle ne sait que des pages et des icônes.
// ----------------------------------------------------------------------------
#ifndef BARRE_NAVIGATION_H
#define BARRE_NAVIGATION_H

#include <QString>
#include <QVector>
#include <QWidget>

#include <functional>

#include "ui/icones.h"
#include "ui/widgets/dock.h"

// Taille de dessin des icônes de la barre, en pixels. Nommée (RT-15) : c'est aussi la taille
// maximale atteinte au grossissement, pour que rien ne soit agrandi à partir d'une image
// trop petite.
namespace BarreNavigationMesures {
const int ICONE_PX = 24;
const int TAILLE_BASE_PX = 36;
const int GROSSISSEMENT_PX = 50;
const int PANNEAU_PX = 48;
const int ECART_PX = 10;
}  // namespace BarreNavigationMesures

class BarreNavigation : public QWidget
{
    Q_OBJECT

public:
    explicit BarreNavigation(QWidget *parent = nullptr);
    ~BarreNavigation() override;

    // Ajoute une destination. L'ordre des appels est celui de l'écran : la première
    // destination ajoutée est celle de gauche.
    void ajouter_destination(const QString &texte, int page, Icones::Nom icone);

    // Ajoute une ligne au menu contextuel d'une destination (clic droit, ou touche Menu).
    // Le geste est joué tel quel : c'est la fenêtre qui décide ce qu'il fait.
    void ajouter_action(int page, const QString &libelle, std::function<void()> geste,
                        bool separateur_avant = false);

    // Marque la destination courante, sans annoncer quoi que ce soit : c'est un affichage.
    // Appelée par afficher_page(), pour que la barre et la pile ne puissent pas diverger.
    void set_page_courante(int page);

    int nombre_destinations() const;

    // Le dock, exposé pour la mesure et les tests : c'est lui qui connaît la taille courante
    // de chaque élément (taille_element()), donc la seule façon de prouver le grossissement.
    DockNavigation *dock() const;

signals:
    // Émis quand l'utilisateur clique une destination. La page n'est pas changée ici.
    void destination_demandee(int page);

private:
    struct Destination
    {
        QString texte;
        int page = 0;
        Icones::Nom icone = Icones::Nom::Aucune;
        QVector<Dock::LigneMenu> menu;
    };

    void reconstruire();
    int index_de_page(int page) const;

    DockNavigation *m_dock;
    QVector<Destination> m_destinations;
    int m_page_courante;
};

#endif // BARRE_NAVIGATION_H
