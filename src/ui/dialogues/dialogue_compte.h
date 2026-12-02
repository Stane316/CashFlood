// ----------------------------------------------------------------------------
// dialogue_compte.h
// Role : creer ou modifier un compte (nom + solde initial), avec les messages du service.
// Module : M2 (comptes), etape U3   Date : 02/12/2026
// ----------------------------------------------------------------------------
#ifndef DIALOGUE_COMPTE_H
#define DIALOGUE_COMPTE_H

#include <QDialog>

#include "core/modele/compte.h"

class ServiceCompte;

namespace Ui { class DialogueCompte; }

class DialogueCompte : public QDialog
{
    Q_OBJECT

public:
    // « existant » vide (id == 0) = creation ; sinon modification du compte indique.
    DialogueCompte(ServiceCompte *service, const Compte &existant, QWidget *parent = nullptr);
    ~DialogueCompte() override;

private slots:
    void valider();

private:
    Ui::DialogueCompte *m_ui;
    ServiceCompte *m_service;
    Compte m_existant;
};

#endif // DIALOGUE_COMPTE_H
