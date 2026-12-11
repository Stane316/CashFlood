// ----------------------------------------------------------------------------
// dialogue_compte.h
// Role : creer ou modifier un compte (nom + solde initial), avec les messages du service.
// ----------------------------------------------------------------------------
#ifndef DIALOGUE_COMPTE_H
#define DIALOGUE_COMPTE_H

#include <QDialog>

#include "core/modele/compte.h"

class ServiceCompte;
class QLabel;
class ChampMontant;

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
    // Afficher chaque erreur sous le champ concerné.
    void montrer_erreur(QLabel *etiquette, const QString &message);
    void effacer_erreurs();

    Ui::DialogueCompte *m_ui;
    ServiceCompte *m_service;
    Compte m_existant;
    QLabel *m_erreur_nom = nullptr;
    QLabel *m_erreur_solde = nullptr;
    // le garant « chiffres seulement » du champ solde.
    ChampMontant *m_saisie_solde = nullptr;
};

#endif // DIALOGUE_COMPTE_H
