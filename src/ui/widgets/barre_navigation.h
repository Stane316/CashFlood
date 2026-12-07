// ----------------------------------------------------------------------------
// barre_navigation.h
// Rôle    : la barre de navigation en bas de la fenêtre (composant C11 du chantier
//           M8-U). Cinq destinations, icône au-dessus du mot, une seule active.
// Module  : M8-U (design I, sous-sprint S8a)   Auteur : Stane   Date : 07/12/2026
// Remarque : ce composant remplace la barre latérale de 232 px. Il ne connaît AUCUNE page :
//            il annonce « on a demandé la destination 3 » et la fenêtre décide. C'est ce qui
//            permet de remplacer le contenant sans toucher aux cinq afficher_page(0..4).
// ----------------------------------------------------------------------------
#ifndef BARRE_NAVIGATION_H
#define BARRE_NAVIGATION_H

#include <QFrame>
#include <QVector>

#include "ui/icones.h"

class QButtonGroup;
class QKeyEvent;
class QHBoxLayout;
class QToolButton;

// Hauteur de la barre, en pixels. Nommée (RT-15) : la même valeur sert au test de mesure
// et au calcul de la place laissée aux pages — jamais un 62 en clair.
namespace BarreNavigationMesures {
const int HAUTEUR_PX = 62;
const int ICONE_PX = 22;
}  // namespace BarreNavigationMesures

class BarreNavigation : public QFrame
{
    Q_OBJECT

public:
    explicit BarreNavigation(QWidget *parent = nullptr);
    ~BarreNavigation() override;

    // Ajoute une destination. L'ordre des appels est celui de l'écran : la première
    // destination ajoutée est celle de gauche.
    void ajouter_destination(const QString &texte, int page, Icones::Nom icone);

    // Marque la destination courante, sans annoncer quoi que ce soit : c'est un affichage.
    // Appelée par afficher_page(), pour que la barre et la pile ne puissent pas diverger.
    void set_page_courante(int page);

    // Nombre de destinations déclarées (5 dans l'application) : la fenêtre s'en sert pour
    // vérifier qu'elle en a bien ajouté une par page.
    int nombre_destinations() const;

protected:
    // Les fleches gauche/droite et Home/Fin deplacent le focus d'une destination a l'autre.
    // Tab suffit, mais sur une barre horizontale les fleches sont le geste attendu : Qt ne
    // les gere pas pour un QToolButton, donc la barre s'en charge et laisse passer le reste.
    void keyPressEvent(QKeyEvent *evenement) override;

signals:
    // Émis quand l'utilisateur clique une destination. La page n'est pas changée ici.
    void destination_demandee(int page);

private:
    QHBoxLayout *m_disposition;
    QButtonGroup *m_groupe;
    QVector<QToolButton *> m_boutons;
    int m_page_courante;
};

#endif // BARRE_NAVIGATION_H
