// ----------------------------------------------------------------------------
// dialogue_budget.h
// Role : creer un budget, ou modifier celui qui existe. Etape U3 de la fiche M5.
// Module : M5 (budgets et reglages), etage U   Auteur : Stane   Date : 03/12/2026
// Remarque : le dialogue appelle le service lui-meme (RT-01) ; la page n'a rien a relayer, et
//            le rechargement vient du signal budgets_modifies() (RT-17). Un refus du service
//            laisse la fenetre ouverte avec son message : la saisie n'est jamais perdue.
// ----------------------------------------------------------------------------
#ifndef DIALOGUE_BUDGET_H
#define DIALOGUE_BUDGET_H

#include <QDialog>

#include "core/modele/budget.h"
#include "core/modele/resultat.h"

class ServiceBudget;
class ChampMontant;
class ServiceCategorie;

namespace Ui { class DialogueBudget; }

class DialogueBudget : public QDialog
{
    Q_OBJECT

public:
    // Sans budget fourni : creation. Avec un budget : modification de celui-ci.
    DialogueBudget(ServiceBudget *service_budget, ServiceCategorie *service_categorie,
                   QWidget *parent = nullptr);
    DialogueBudget(ServiceBudget *service_budget, ServiceCategorie *service_categorie,
                   const Budget &budget, QWidget *parent = nullptr);
    ~DialogueBudget() override;

    // Bouton « Enregistrer » : lit la saisie, appelle le service, et ne ferme la fenetre que
    // si le service a accepte.
    void accept() override;

    // Le nom tel qu'il a ete enregistre (espaces retires par le service), vide si le dialogue
    // a ete annule : la page s'en sert pour son message de confirmation.
    QString nom_enregistre() const { return m_nom_enregistre; }

private:
    void preparer(const QList<int> &cochees);
    void montrer_erreur(const QString &message);
    Resultat enregistrer(qint64 plafond, const QList<int> &categories_ids);

    Ui::DialogueBudget *m_ui;
    // C14 : le garant « chiffres seulement » du plafond.
    ChampMontant *m_saisie_plafond = nullptr;
    ServiceBudget *m_service_budget;
    ServiceCategorie *m_service_categorie;
    int m_budget_id; // 0 = creation
    QString m_nom_enregistre;
};

#endif // DIALOGUE_BUDGET_H
