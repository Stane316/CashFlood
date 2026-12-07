// ----------------------------------------------------------------------------
// dialogue_parametres.h
// Role : le seul reglage de l'application pour l'instant : le jour ou commence chaque periode
//        de budget (1 a 28). Etape U2 de la fiche M5.
// Module : M5 (budgets et reglages), etage U   Auteur : Stane   Date : 03/12/2026
// Remarque : accept() est redefini : la fenetre ne se ferme QUE si le service a accepte. Un
//            refus laisse la fenetre ouverte, avec le message du service : l'utilisateur ne
//            perd pas sa saisie. Meme regle que DialogueCategorie et DialogueCompte.
// ----------------------------------------------------------------------------
#ifndef DIALOGUE_PARAMETRES_H
#define DIALOGUE_PARAMETRES_H

#include <QDialog>

class ServiceParametres;

namespace Ui { class DialogueParametres; }

class DialogueParametres : public QDialog
{
    Q_OBJECT

public:
    explicit DialogueParametres(ServiceParametres *service, QWidget *parent = nullptr);
    ~DialogueParametres() override;

    // Bouton « Enregistrer ». Si le service refuse, la fenetre reste ouverte et affiche la
    // raison (aucun QDialog::accept() n'est appele).
    void accept() override;

private:
    Ui::DialogueParametres *m_ui;
    ServiceParametres *m_service;
};

#endif // DIALOGUE_PARAMETRES_H
