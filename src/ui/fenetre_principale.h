// ----------------------------------------------------------------------------
// fenetre_principale.h
// Role : la fenetre du logiciel : ouvre la base, construit les services, affiche les pages.
// Module : assemblage (M8)   Date : 02/12/2026
// Remarque : c'est le SEUL endroit ou l'application ouvre la base de donnees. Les pages
//            recoivent des services deja construits et n'en savent pas plus (RT-13).
// ----------------------------------------------------------------------------
#ifndef FENETRE_PRINCIPALE_H
#define FENETRE_PRINCIPALE_H

#include <QMainWindow>

#include "core/donnees/gestionnaire_base.h"
#include "ui/icones.h"
#include "ui/menu.h"

class DepotBudget;
class DepotCategorie;
class DepotCompte;
class DepotParametre;
class DepotTransaction;
class ServiceBudget;
class ServiceCompte;
class ServiceCategorie;
class ServiceDonnees;
class ServiceParametres;
class ServiceTransaction;
class PageBudgets;
class PageComptes;
class PageTransactions;
class PageCategories;
class PageReglages;
class QStackedWidget;
class QLabel;
class QPushButton;
class QCloseEvent;

class FenetrePrincipale : public QMainWindow
{
    Q_OBJECT

public:
    // « chemin_base » vide : la base de l'utilisateur, dans son dossier de donnees.
    // Un chemin explicite sert aux essais et aux captures d'ecran.
    explicit FenetrePrincipale(const QString &chemin_base = QString(), QWidget *parent = nullptr);
    ~FenetrePrincipale() override;

protected:
    // La taille et la position de la fenetre sont memorisees a la fermeture et reprises au
    // lancement suivant (critere 9 du chantier M8-U, lot U-5).
    void closeEvent(QCloseEvent *evenement) override;

    // La geometrie n'est connue qu'une fois la fenetre montree : c'est donc la premiere
    // apparition qui declare l'ordre de tabulation de la page affichee (correctif du 05/12).
    void showEvent(QShowEvent *evenement) override;

private slots:
    // Les gestes du menu et du clavier. Chacun ne fait qu'une chose, et la page decide.
    void nouveau();
    void supprimer_selection();
    void rafraichir_page();
    void effacer_filtres();
    void sauvegarder_base();
    void reinitialiser_donnees();
    void a_propos();

private:
    void construire_interface();
    void construire_menu();
    // Donne un geste clavier a la page AFFICHEE. Elle seule sait ce que « nouveau » veut dire
    // chez elle ; la fenetre ne fait que transmettre (le contrat est dans le commentaire de
    // chaque page : action_principale(), supprimer_ligne(), rafraichir_affichage(),
    // effacer_filtres()).
    void transmettre_a_la_page(const char *methode) const;
    void restaurer_geometrie();
    QWidget *construire_barre_laterale();
    QWidget *construire_page_a_venir(const QString &titre, const QString &explication);
    QPushButton *ajouter_navigation(QWidget *parent, const QString &texte, int page,
                                    Icones::Nom icone);

    bool ouvrir_base(const QString &chemin_base);
    void afficher_page(int index);
    void rafraichir_barre_etat();

    // Declare en premier : detruit en dernier (les services et les pages en dependent).
    GestionnaireBase m_gestionnaire;

    DepotCompte *m_depot_comptes = nullptr;
    DepotTransaction *m_depot_transactions = nullptr;
    DepotCategorie *m_depot_categories = nullptr;
    DepotBudget *m_depot_budgets = nullptr;
    DepotParametre *m_depot_parametres = nullptr;
    ServiceCompte *m_service_comptes = nullptr;
    ServiceCategorie *m_service_categories = nullptr;
    ServiceTransaction *m_service_transactions = nullptr;
    ServiceParametres *m_service_parametres = nullptr;
    ServiceBudget *m_service_budgets = nullptr;
    ServiceDonnees *m_service_donnees = nullptr;

    // Les huit actions du menu (composant C9). Detruites par la fenetre, comme leurs menus.
    Menu::Actions m_actions;

    PageComptes *m_page_comptes = nullptr;
    PageTransactions *m_page_transactions = nullptr;
    // M3-U : la page des categories (lot L5).
    PageCategories *m_page_categories = nullptr;
    PageBudgets *m_page_budgets = nullptr;
    // L9 (M5-U-2) : la vraie page des reglages, index 4 de la barre laterale.
    PageReglages *m_page_reglages = nullptr;
    QStackedWidget *m_pages = nullptr;
    QLabel *m_titre_page = nullptr;
    QLabel *m_sous_titre_page = nullptr;
    QLabel *m_etiquette_etat = nullptr;
    QList<QPushButton *> m_boutons_navigation;
    QString m_chemin_base;
};

#endif // FENETRE_PRINCIPALE_H
