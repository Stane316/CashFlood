// ----------------------------------------------------------------------------
// page_categories.h
// Role : la page « Categories » : lister, ajouter, renommer, supprimer, reordonner.
// Module : M3 (categories), etapes U1 a U6   Date : 03/12/2026
// Remarque : la page n'appelle QUE ServiceCategorie (critere 3.3 de la fiche M3). Elle ne
//            lit jamais la base : les nombres d'operations viennent de nombre_transactions(),
//            l'ordre vient de lister(), les refus viennent des messages du service.
// ----------------------------------------------------------------------------
#ifndef PAGE_CATEGORIES_H
#define PAGE_CATEGORIES_H

#include <QWidget>

class ServiceCategorie;
class ModeleCategories;
class MessageAction;
class QLabel;
class QPushButton;

namespace Ui { class PageCategories; }

class PageCategories : public QWidget
{
    Q_OBJECT

public:
    explicit PageCategories(ServiceCategorie *service, QWidget *parent = nullptr);
    ~PageCategories() override;

    // Relit tout et redessine. Appelee au depart, apres chaque geste reussi, et a chaque
    // signal du service (categories_modifiees) : c'est ce qui fait qu'une categorie creee
    // ailleurs apparait ici sans redemarrage.
    void rafraichir();

private slots:
    void ajouter();
    void renommer_selection();
    void supprimer_selection();
    void monter();
    void descendre();
    void mise_a_jour_boutons();

private:
    // La categorie de la ligne selectionnee ; identifiant 0 si aucune ligne.
    int identifiant_selectionne() const;
    int ligne_selectionnee() const;
    void selectionner_id(int id);

    Ui::PageCategories *m_ui;
    ServiceCategorie *m_service;
    ModeleCategories *m_modele;
    MessageAction *m_message = nullptr;
};

#endif // PAGE_CATEGORIES_H
