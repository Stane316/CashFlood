// ----------------------------------------------------------------------------
// dialogue_suppression_compte.h
// Role : confirmer la suppression d'un compte EN ANNONCANT ce qu'elle emporte.
// Module : M2 (comptes), etape U3 — ferme le defaut M2-9 (suppression silencieuse).
// Auteur  : Stane            Date : 02/12/2026
// Date : 02/12/2026
// ----------------------------------------------------------------------------
#ifndef DIALOGUE_SUPPRESSION_COMPTE_H
#define DIALOGUE_SUPPRESSION_COMPTE_H

#include <QDialog>

#include "core/modele/compte.h"

class ServiceCompte;

namespace Ui { class DialogueSuppressionCompte; }

class DialogueSuppressionCompte : public QDialog
{
    Q_OBJECT

public:
    // S2c : le nombre d'operations vient du service (nombre_transactions), plus du depot.
    DialogueSuppressionCompte(ServiceCompte *service,
                              const Compte &compte,
                              QWidget *parent = nullptr);
    ~DialogueSuppressionCompte() override;

private slots:
    void verifier_saisie();
    void supprimer();

private:
    Ui::DialogueSuppressionCompte *m_ui;
    ServiceCompte *m_service;
    Compte m_compte;
    int m_nombre_transactions = 0;
};

#endif // DIALOGUE_SUPPRESSION_COMPTE_H
