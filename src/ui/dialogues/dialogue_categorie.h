// ----------------------------------------------------------------------------
// dialogue_categorie.h
// Role : creer ou renommer une categorie (etape U2 de la fiche M3).
// Module : M3 (categories), etage U   Auteur : Stane   Date : 03/12/2026
// Remarque : accept() est redefini : la fenetre ne se ferme QUE si le service a accepte.
//            C'est la meme regle que DialogueCompte et DialogueTransaction — un nom refuse
//            laisse la fenetre ouverte, avec le message du service sous le champ.
// ----------------------------------------------------------------------------
#ifndef DIALOGUE_CATEGORIE_H
#define DIALOGUE_CATEGORIE_H

#include <QDialog>

#include "core/modele/categorie.h"

class ServiceCategorie;
class QLabel;

namespace Ui { class DialogueCategorie; }

class DialogueCategorie : public QDialog
{
    Q_OBJECT

public:
    // « existante » d'identifiant 0 = creation ; sinon renommage de cette categorie.
    DialogueCategorie(ServiceCategorie *service, const Categorie &existante,
                      QWidget *parent = nullptr);
    ~DialogueCategorie() override;

    // Le nom tel qu'il a ete ENREGISTRE (espaces retires), vide si le dialogue a ete annule.
    // La page s'en sert pour son message de confirmation : deduire le nom de « la derniere de
    // la liste » etait faux, « Divers » fermant desormais la marche (constate a la capture du
    // 03/12 : le message annoncait « Divers » pour une categorie nommee « Abonnements »).
    QString nom_enregistre() const { return m_nom_enregistre; }

private slots:
    void valider();

private:
    // C3 : un message d'erreur sous le champ concerne, jamais une boite modale.
    void montrer_erreur(const QString &message);

    Ui::DialogueCategorie *m_ui;
    ServiceCategorie *m_service;
    Categorie m_existante;
    QString m_nom_enregistre;
    QLabel *m_erreur_nom = nullptr;
};

#endif // DIALOGUE_CATEGORIE_H
