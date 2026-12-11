// ----------------------------------------------------------------------------
// page_categories.h
// Role : la page « Categories » : lister, ajouter, renommer, supprimer, reordonner.
// Remarque : la page passe par ServiceCategorie pour toute opération de catégorie. Elle ne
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

    // Ouvrir la gestion des étiquettes depuis cette page. La fenêtre installe le service;
    // lorsqu'une page est créée seule sans ce service, le bouton n'est pas affiché.
    void installer_etiquettes(ServiceEtiquette *service);

public:
    bool selection_active() const { return identifiant_selectionne() > 0; }

public slots:
    // Raccourcis clavier : la fenêtre transmet Ctrl+N, Suppr, F5 et Échap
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
    // nul tant que installer_etiquettes n'a pas ete appelee.
    ServiceEtiquette *m_etiquettes = nullptr;
    QPushButton *m_bouton_etiquettes = nullptr;
    ModeleCategories *m_modele;
    MessageAction *m_message = nullptr;
};

#endif // PAGE_CATEGORIES_H
