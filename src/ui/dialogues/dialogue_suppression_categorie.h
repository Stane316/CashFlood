// ----------------------------------------------------------------------------
// dialogue_suppression_categorie.h
// Rôle : confirmer la suppression d'une catégorie et expliquer ses conséquences.
// Remarque : le dialogue ne supprime rien. Il pose la question, annonce le nombre
//            d'operations deplacees, et la page appelle le service si l'utilisateur
//            confirme. Separer les deux rend le refus du service affichable ici meme,
//            sans fermer la fenetre.
// ----------------------------------------------------------------------------
#ifndef DIALOGUE_SUPPRESSION_CATEGORIE_H
#define DIALOGUE_SUPPRESSION_CATEGORIE_H

#include <QDialog>

#include "core/modele/categorie.h"

class ServiceCategorie;

namespace Ui { class DialogueSuppressionCategorie; }

class DialogueSuppressionCategorie : public QDialog
{
    Q_OBJECT

public:
    // « nombre_transactions » vient du service (nombre_transactions()), jamais d'un compte
    // fait par l'interface : c'est la meme valeur que celle affichee dans le tableau.
    DialogueSuppressionCategorie(ServiceCategorie *service, const Categorie &categorie,
                                 int nombre_transactions, QWidget *parent = nullptr);
    ~DialogueSuppressionCategorie() override;

private slots:
    void supprimer();

private:
    Ui::DialogueSuppressionCategorie *m_ui;
    ServiceCategorie *m_service;
    Categorie m_categorie;
};

#endif // DIALOGUE_SUPPRESSION_CATEGORIE_H
