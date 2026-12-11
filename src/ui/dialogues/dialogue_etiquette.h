// ----------------------------------------------------------------------------
// dialogue_etiquette.h
// Rôle : créer ou modifier une étiquette, avec son nom et sa couleur.
// Le dialogue est construit en C++ et délègue toute validation au service; il affiche
// ensuite le résultat fourni par celui-ci.
// ----------------------------------------------------------------------------
#ifndef DIALOGUE_ETIQUETTE_H
#define DIALOGUE_ETIQUETTE_H

#include <QDialog>

#include "core/modele/etiquette.h"

class ServiceEtiquette;
class QLabel;
class QLineEdit;
class QToolButton;
class QButtonGroup;

// Creer ou modifier UNE etiquette. Aucune regle ici : le service refuse, le dialogue
// affiche. Le .ui du produit n'est pas modifie : la fenetre est ecrite au code.
class DialogueEtiquette : public QDialog
{
    Q_OBJECT

public:
    // « existante » avec id == 0 : creation. Sinon modification de cette etiquette.
    DialogueEtiquette(ServiceEtiquette *service, const Etiquette &existante,
                      QWidget *parent = nullptr);

    // Le nom enregistre (vide si la fenetre a ete annulee).
    QString nom_enregistre() const { return m_nom_enregistre; }

    // La couleur choisie, « » pour « aucune » (c'est le service qui en attribue une).
    QString couleur_choisie() const;

    // Les douze teintes + « aucune » = treize choix. Public parce que la recette et le test
    // d'interface le verifient (meme choix que DialogueCategorie).
    int nombre_choix_couleur() const;

public slots:
    void accept() override;

private:
    void construire();
    void choisir_couleur(int index);
    void montrer_erreur(const QString &message);

    ServiceEtiquette *m_service;
    Etiquette m_existante;
    QString m_nom_enregistre;

    QLineEdit *m_champ_nom = nullptr;
    QLabel *m_erreur = nullptr;
    QButtonGroup *m_boutons_couleur = nullptr;
    QLabel *m_apercu = nullptr;
};

#endif // DIALOGUE_ETIQUETTE_H
