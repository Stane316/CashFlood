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

class FenetrePrincipale : public QMainWindow
{
    Q_OBJECT

public:
    // « chemin_base » vide : la base de l'utilisateur, dans son dossier de donnees.
    // Un chemin explicite sert aux essais et aux captures d'ecran.
    explicit FenetrePrincipale(const QString &chemin_base = QString(), QWidget *parent = nullptr);
    ~FenetrePrincipale() override;

private:
    void construire_interface();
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
