// ----------------------------------------------------------------------------
// page_reglages.h
// Role : la page « Reglages » : le jour ou commence le mois budgetaire, et l'apercu de la
//        periode que ce reglage fabrique. Etape M5-U-2 de la fiche M5 (lot L9).
// Module : M5 (budgets et reglages), etage U   Date : 05/12/2026
// Remarque : la page ne calcule RIEN non plus : le jour vient de ServiceParametres, la
//            periode de PeriodeBudgetaire::contenant() (RT-01). Elle n'enregistre qu'un
//            reglage, et seulement quand l'utilisateur le demande.
// ----------------------------------------------------------------------------
#ifndef PAGE_REGLAGES_H
#define PAGE_REGLAGES_H

#include <QWidget>

class MessageAction;
class ServiceBudget;
class ServiceParametres;

namespace Ui { class PageReglages; }

class PageReglages : public QWidget
{
    Q_OBJECT

public:
    // ServiceParametres : le reglage lui-meme. ServiceBudget : seulement pour savoir si des
    // budgets existent, et donc si changer le jour decalera des plafonds deja poses.
    PageReglages(ServiceParametres *service_parametres, ServiceBudget *service_budget,
                 QWidget *parent = nullptr);
    ~PageReglages() override;

public slots:
    // Relit le reglage enregistre et remet la page dans l'etat « rien a enregistrer ».
    void recharger();

private slots:
    void previsualiser();  // a chaque frappe : montre la periode, sans rien ecrire en base
    void enregistrer();    // le seul endroit qui ecrit

private:
    Ui::PageReglages *m_ui;
    ServiceParametres *m_service_parametres;
    ServiceBudget *m_service_budget;
    MessageAction *m_message = nullptr;
    int m_jour_enregistre = 1; // ce que la base contient, pour savoir si le champ a bouge
};

#endif // PAGE_REGLAGES_H
