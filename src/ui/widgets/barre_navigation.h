// ----------------------------------------------------------------------------
// barre_navigation.h
// Rôle    : la barre de navigation en bas de la fenêtre (composant C11 du chantier
//           M8-U). Cinq destinations, un séparateur, une seule destination active, un menu
//           par destination et une pastille d'alerte.
// Module  : M8-U (design I, S8a)   Auteur : Stane   Date : 07/12/2026
// Remarque : ce composant ne connaît AUCUNE page : il annonce « on a demandé la destination 3 »
//            et la fenêtre décide. C'est ce qui permet de remplacer le contenant sans toucher
//            aux cinq afficher_page(0..4).
//
//            L'aspect est confié au composant Dock, portage Qt du <Dock /> de React Bits :
//            grossissement sous le pointeur, ressort par élément, tuiles, étiquettes, point de
//            la page courante, pastilles, menu contextuel. Cette classe reste l'ADAPTATEUR :
//            elle ne sait que des pages, des icônes et des pastilles.
// ----------------------------------------------------------------------------
#ifndef BARRE_NAVIGATION_H
#define BARRE_NAVIGATION_H

#include <QString>
#include <QVector>
#include <QWidget>

#include <functional>

#include "ui/icones.h"
#include "ui/widgets/dock.h"

class DockNavigation;

// Les mesures de la barre, nommées une seule fois (RT-15). Elles viennent de la lecture de la
// référence React Bits (tuile 46, grossissement 1,35, panneau 60, écart 16) et de deux constats
// du 07/12 : les tuiles étaient trop petites et trop serrées.
namespace BarreNavigationMesures {
const int ICONE_PX = 36;          // icône dessinée à la taille maximale, puis réduite
const int TAILLE_BASE_PX = 56;    // tuile au repos (référence : 72 à l'échelle d'un écran 1100)
const int GROSSISSEMENT_PX = 76;  // tuile sous le pointeur (56 x 1,36)
const int PANNEAU_PX = 74;        // épaisseur du panneau
const int ECART_PX = 18;          // espace entre deux tuiles
const int MARGE_BAS_PX = 16;      // le dock ne touche pas le bas de la fenêtre
const double MARGE_INTERNE_PX = 16.0;  // air entre le bord du panneau et la première tuile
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

    // Ajoute un trait de séparation. Il ne mène nulle part : il sépare deux groupes, comme
    // la référence le fait entre les applications et la corbeille.
    void ajouter_separateur();

    // Ajoute une ligne au menu contextuel d'une destination (clic droit, ou touche Menu).
    // Le geste est joué tel quel : c'est la fenêtre qui décide ce qu'il fait.
    void ajouter_action(int page, const QString &libelle, std::function<void()> geste,
                        bool separateur_avant = false);

    // Pose une pastille sur une destination. `texte` vide la retire ; `point` dessine un
    // simple point rouge au lieu d'un nombre (le cas « attention, sans chiffre »).
    // C'est la fenêtre qui décide quand, et pourquoi : la barre ne connaît pas les budgets.
    void set_pastille(int page, const QString &texte, bool point = false);

    // Ce que porte la pastille d'une destination ("" si rien). Lecture seule, pour la mesure.

    // Marque la destination courante, sans annoncer quoi que ce soit : c'est un affichage.
    // Appelée par afficher_page(), pour que la barre et la pile ne puissent pas diverger.
    void set_page_courante(int page);

public slots:
    // BO-4 (10/12) : les icônes du dock portent des couleurs lues à la construction
    // (texte secondaire / accent). Sans ce slot, un passage en sombre laissait des
    // pictogrammes sombres sur un panneau sombre. Il reconstruit les éléments ET redemande
    // au dock de relire ses deux teintes cachées.
    void rafraichir_theme();

public:
    int nombre_destinations() const;

    QString pastille(int page) const;

    // Le dock, exposé pour la mesure et les tests : c'est lui qui connaît la taille courante
    // de chaque élément (taille_element()), donc la seule façon de prouver le grossissement.
    DockNavigation *dock() const;

signals:
    // Émis quand l'utilisateur clique une destination. La page n'est pas changée ici.
    void destination_demandee(int page);

private:
    struct Entree
    {
        bool separateur = false;
        QString texte;
        int page = -1;
        Icones::Nom icone = Icones::Nom::Aucune;
        QVector<Dock::LigneMenu> menu;
        QString pastille;
        bool pastille_point = false;
    };

    void reconstruire();
    int element_de_page(int page) const;

    DockNavigation *m_dock;
    QVector<Entree> m_entrees;
    int m_page_courante;
};

#endif // BARRE_NAVIGATION_H
