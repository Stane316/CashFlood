// ----------------------------------------------------------------------------
// page_budgets.h
// Role : la page « Budgets » : le suivi de chaque budget sur la periode en cours, avec les
//        boutons Nouveau / Modifier / Supprimer et l'acces aux reglages. Etape U4 de la fiche
//        M5, abonnements de l'etape U6.
// Module : M5 (budgets et reglages), etage U   Auteur : Stane   Date : 03/12/2026
// Remarque : la page ne calcule RIEN. Elle affiche ce que ServiceBudget::progressions()
//            fournit (RT-01) ; l'arrondi, le reste et le depassement viennent du modele.
// ----------------------------------------------------------------------------
#ifndef PAGE_BUDGETS_H
#define PAGE_BUDGETS_H

#include <QWidget>

class MessageAction;
class ServiceBudget;
class ServiceCategorie;
class ServiceCompte;
class ServiceDonnees;
class ServiceParametres;
class ServiceTransaction;
class ServiceEpargne;
class ServiceRecurrence;
class QTabWidget;
class QTableWidget;
class QLabel;
class QPushButton;
class QVBoxLayout;
class QWidget;
class QLabel;

namespace Ui { class PageBudgets; }

class PageBudgets : public QWidget
{
    Q_OBJECT

public:
    // Les six services de l'etape U6 : budgets et categories pour l'affichage, reglages pour le
    // jour de debut, et les trois autres pour que la page dise la verite quand une depense, un
    // compte ou une remise a zero change les chiffres.
    PageBudgets(ServiceBudget *service_budget, ServiceCategorie *service_categorie,
                ServiceParametres *service_parametres, ServiceTransaction *service_transaction,
                ServiceCompte *service_compte, ServiceDonnees *service_donnees,
                ServiceEpargne *service_epargne = nullptr, QWidget *parent = nullptr);
    ~PageBudgets() override;
    void installer_recurrences(ServiceRecurrence *service);

public:
    bool selection_active() const { return id_selectionne() > 0; }

public slots:
    // Reconstruit tout l'affichage depuis les services (RT-14 : jamais de mise a jour
    // partielle). Appelee par les signaux, jamais par les boutons de la page.
    void recharger();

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
    void modifier();
    void supprimer();
    void ouvrir_reglages();
    void mettre_a_jour_boutons();
    void ajouter_objectif();
    void recharger_objectifs();

private:
    void modifier_objectif(int id);
    void ajouter_versement_objectif(int id);
    void basculer_cloture_objectif(int id);
    void supprimer_objectif(int id);
    void recharger_recurrences();
    void creer_recurrence();
    void modifier_recurrence();
    void basculer_recurrence();
    void supprimer_recurrence();
    void generer_recurrences();

private:
    int id_selectionne() const; // 0 si aucune ligne n'est selectionnee
    QString nom_de_la_ligne(int ligne) const;

    Ui::PageBudgets *m_ui;
    ServiceBudget *m_service_budget;
    ServiceCategorie *m_service_categorie;
    ServiceParametres *m_service_parametres;
    ServiceTransaction *m_service_transaction;
    ServiceCompte *m_service_compte;
    ServiceDonnees *m_service_donnees;
    ServiceEpargne *m_service_epargne;
    QVBoxLayout *m_layout_budgets = nullptr;
    QVBoxLayout *m_liste_objectifs = nullptr;
    QWidget *m_tab_objectifs = nullptr;
    QLabel *m_etat_vide_objectifs = nullptr;
    ServiceRecurrence *m_service_recurrence = nullptr;
    QTableWidget *m_tableau_recurrences = nullptr;
    QLabel *m_etat_vide_recurrences = nullptr;
    QWidget *m_tab_recurrences = nullptr;
    QTabWidget *m_onglets = nullptr;
    MessageAction *m_message = nullptr;
};

#endif // PAGE_BUDGETS_H
