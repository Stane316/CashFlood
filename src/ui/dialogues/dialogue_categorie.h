// ----------------------------------------------------------------------------
// dialogue_categorie.h
// Role: creer ou renommer une categorie (etape de la règle des catégories).
// Remarque : accept() est redefini : la fenetre ne se ferme QUE si le service a accepte.
//            C'est la meme regle que DialogueCompte et DialogueTransaction — un nom refuse
//            laisse la fenetre ouverte, avec le message du service sous le champ.
// ----------------------------------------------------------------------------
#ifndef DIALOGUE_CATEGORIE_H
#define DIALOGUE_CATEGORIE_H

#include <QDialog>

#include "core/modele/categorie.h"

class ServiceCategorie;
class QButtonGroup;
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
    // La page utilise le nom retourné pour afficher un message de confirmation fidèle à la
    // catégorie créée ou renommée.
    QString nom_enregistre() const { return m_nom_enregistre; }

    // la couleur choisie, « » pour « aucune couleur ». C'est cette valeur que
    // valider() transmet au service : le dialogue ne decide pas du format, il ne fait que
    // rapporter un choix pris dans la palette du noyau.
    QString couleur_choisie() const { return m_couleur_choisie; }

    // Le nombre de choix offerts : huit teintes + « aucune ». Public parce que le test UI le
    // compte, et parce qu'une palette qui grandirait sans que la rangee suive se verrait.
    int nombre_choix_couleur() const;

private slots:
    void valider();

private:
    // un message d'erreur sous le champ concerne, jamais une boite modale.
    void montrer_erreur(const QString &message);

    Ui::DialogueCategorie *m_ui;
    ServiceCategorie *m_service;
    Categorie m_existante;
    QString m_nom_enregistre;
    // La rangee des pastilles est construite en code : le nombre de teintes appartient a la
    // palette du noyau, une ligne de .ui par couleur obligerait a toucher l'interface chaque
    // fois que la palette change.
    void construire_rangee_couleurs();

    QLabel *m_erreur_nom = nullptr;
    QButtonGroup *m_boutons_couleur = nullptr;
    QString m_couleur_choisie;
};

#endif // DIALOGUE_CATEGORIE_H
