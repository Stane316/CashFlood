// ----------------------------------------------------------------------------
// page_reglages.h
// Role : la page « Reglages » : le jour ou commence le mois budgetaire, et l'apercu de la
//        periode que ce reglage fabrique. Etape M5-U-2 de la fiche M5 (lot L9).
// Module : M5 (budgets et reglages), etage U   Auteur : Stane   Date : 05/12/2026
// Remarque : la page ne calcule RIEN non plus : le jour vient de ServiceParametres, la
//            periode de PeriodeBudgetaire::contenant() (RT-01). Elle n'enregistre qu'un
//            reglage, et seulement quand l'utilisateur le demande.
// ----------------------------------------------------------------------------
#ifndef PAGE_REGLAGES_H
#define PAGE_REGLAGES_H

#include <QWidget>

class MessageAction;
class ServiceBudget;
class ServiceDonnees;
class ServiceParametres;

namespace Ui { class PageReglages; }

class PageReglages : public QWidget
{
    Q_OBJECT

public:
    // ServiceParametres : le reglage lui-meme. ServiceBudget : seulement pour savoir si des
    // budgets existent, et donc si changer le jour decalera des plafonds deja poses.
    // ServiceDonnees : la sauvegarde et la remise a zero (lot M7-U) — la page est l'ecran qui
    // les accueille ; le menu Fichier les rappellera avec leurs raccourcis (fiche M8).
    PageReglages(ServiceParametres *service_parametres, ServiceBudget *service_budget,
                 ServiceDonnees *service_donnees, QWidget *parent = nullptr);
    ~PageReglages() override;

public slots:
    // Relit le reglage enregistre et remet la page dans l'etat « rien a enregistrer ».
    void recharger();

    // Contrat clavier (chantier M8-U, lot U-5) : Ctrl+N, Suppr, F5 et Echap arrivent ici par la
    // fenetre. Sur cet ecran, le geste principal est « Enregistrer » ; il n'y a pas de ligne a
    // supprimer ni de filtre a effacer, et les slots correspondants ne font donc rien.
    void action_principale();
    void supprimer_ligne();
    void rafraichir_affichage();
    void effacer_filtres();

protected:
    // Entree : la touche du critere 8 de M8-U. Sur un formulaire, elle veut dire « valide ».
    // La page est un QWidget, pas un QDialog : le mecanisme du bouton par defaut de Qt ne joue
    // donc pas ici. Le filtre pose sur le champ fait le travail, avec la meme regle que Ctrl+N
    // (c'est le bouton qui decide si il y a quelque chose a enregistrer).
    bool eventFilter(QObject *objet, QEvent *evenement) override;

private slots:
    void previsualiser();  // a chaque frappe : montre la periode, sans rien ecrire en base
    void enregistrer();    // le seul endroit qui ecrit le reglage
    void sauvegarder_base();
    void reinitialiser_donnees();

private:
    Ui::PageReglages *m_ui;
    ServiceParametres *m_service_parametres;
    ServiceBudget *m_service_budget;
    ServiceDonnees *m_service_donnees;
    MessageAction *m_message = nullptr;
    int m_jour_enregistre = 1; // ce que la base contient, pour savoir si le champ a bouge
};

#endif // PAGE_REGLAGES_H
