// ----------------------------------------------------------------------------
// page_categories.h
// Role : la page « Categories » : lister, ajouter, renommer, supprimer, reordonner.
// Module : M3 (categories), etapes U1 a U6   Auteur : Stane   Date : 03/12/2026
// Remarque : la page n'appelle QUE ServiceCategorie (critere 3.3 de la fiche M3). Elle ne
//            lit jamais la base : les nombres d'operations viennent de nombre_transactions(),
//            l'ordre vient de lister(), les refus viennent des messages du service.
// ----------------------------------------------------------------------------
#ifndef PAGE_CATEGORIES_H
#define PAGE_CATEGORIES_H

#include <QWidget>

class ServiceCategorie;
class ServiceEtiquette;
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

    // Sprint 08 (BO-3) : la gestion des etiquettes s'ouvre depuis cette page (un seul endroit
    // dans le produit, fiche S08 §5). Installee par la fenetre, comme installer_notifications
    // de la page Transactions : une page montee seule (tests) n'a pas de bouton et ne casse
    // rien. Le bouton prend place dans la rangee d'actions EXISTANTE -- aucune hauteur prise,
    // .ui intact.
    void installer_etiquettes(ServiceEtiquette *service);

public:
    bool selection_active() const { return identifiant_selectionne() > 0; }

public slots:
    // Contrat clavier (chantier M8-U, lot U-5) : la fenetre transmet Ctrl+N, Suppr, F5 et Echap
    // a la page AFFICHEE par ces quatre noms, identiques partout. Une page qui n'a rien a faire
    // d'un geste le declare quand meme : son slot ne fait rien, et le menu reste utilisable.
    void action_principale();   // Ctrl+N : le geste principal de l'ecran
    void supprimer_ligne();     // Suppr  : supprime la ligne selectionnee
    void rafraichir_affichage();// F5     : relit les donnees
    void effacer_filtres();     // Echap  : revient a la liste complete

private slots:
    void ajouter();
    void renommer_selection();
    void supprimer_selection();
    void monter();
    void descendre();
    void mise_a_jour_boutons();
    void gerer_etiquettes();

private:
    // La categorie de la ligne selectionnee ; identifiant 0 si aucune ligne.
    int identifiant_selectionne() const;
    int ligne_selectionnee() const;
    void selectionner_id(int id);

    Ui::PageCategories *m_ui;
    ServiceCategorie *m_service;
    // Sprint 08 : nul tant que installer_etiquettes() n'a pas ete appelee.
    ServiceEtiquette *m_etiquettes = nullptr;
    QPushButton *m_bouton_etiquettes = nullptr;
    ModeleCategories *m_modele;
    MessageAction *m_message = nullptr;
};

#endif // PAGE_CATEGORIES_H
