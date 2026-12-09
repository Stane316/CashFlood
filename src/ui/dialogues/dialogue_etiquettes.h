// ----------------------------------------------------------------------------
// dialogue_etiquettes.h
// Role : la gestion des etiquettes -- UN SEUL endroit dans le produit (fiche S08, §5).
// Module : BO-3 (sprint 08)   Auteur : Stane   Date : 13/12/2026
// Remarque : la fiche laissait le choix entre « la page Categories » et « une carte de la
//            page Reglages ». C'est la page Categories, mais derriere un bouton qui ouvre
//            cette fenetre, et non une carte de plus dans la page : a 960 x 600 la page
//            Categories tient deja exactement dans la fenetre (mesure du sprint 04, trois
//            lignes de tableau garanties), et une carte de plus lui aurait repris la hauteur
//            qui lui reste. Le bouton est dans la rangee d'actions existante : zero pixel
//            de hauteur pris, et le .ui n'est pas modifie.
// ----------------------------------------------------------------------------
#ifndef DIALOGUE_ETIQUETTES_H
#define DIALOGUE_ETIQUETTES_H

#include <QDialog>

class ServiceEtiquette;
class QLabel;
class QListWidget;
class QPushButton;

// La gestion des etiquettes, ouvert depuis la page Categories : lister, creer, renommer,
// supprimer, et dire combien d'operations chaque etiquette porte.
class DialogueEtiquettes : public QDialog
{
    Q_OBJECT

public:
    explicit DialogueEtiquettes(ServiceEtiquette *service, QWidget *parent = nullptr);

    // Relit tout et redessine. Appelee au depart et apres chaque geste reussi.
    void rafraichir();

    // Nombre d'etiquettes listees (pour la recette et les tests).
    int nombre_affiche() const;

private slots:
    void creer();
    void renommer_selection();
    void supprimer_selection();
    void mise_a_jour_boutons();

private:
    int identifiant_selectionne() const;

    ServiceEtiquette *m_service;
    QListWidget *m_liste = nullptr;
    QLabel *m_resume = nullptr;
    QLabel *m_vide = nullptr;
    QPushButton *m_bouton_renommer = nullptr;
    QPushButton *m_bouton_supprimer = nullptr;
};

#endif // DIALOGUE_ETIQUETTES_H
