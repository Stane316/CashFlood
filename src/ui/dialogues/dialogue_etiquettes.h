// ----------------------------------------------------------------------------
// dialogue_etiquettes.h
// Rôle : gérer les étiquettes dans une fenêtre accessible depuis la page Catégories.
// Cette organisation réutilise la rangée d'actions existante et évite d'ajouter une carte à la
// page. Elle préserve ainsi l'espace disponible pour le tableau, y compris à 960 × 600.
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
