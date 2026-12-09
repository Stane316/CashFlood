// ----------------------------------------------------------------------------
// dialogue_etiquette.h
// Role : creer ou modifier UNE etiquette : son nom et sa couleur.
// Module : BO-3 (sprint 08)   Auteur : Stane   Date : 13/12/2026
// Remarque : construit AU CODE, sans fichier .ui -- comme les deux etiquettes du solde en
//            C13 et le bouton « Filtres » du sprint 03. Le critere de sortie du sprint est
//            « aucun .ui modifie » ; un nouveau .ui aurait ete permis, mais un dialogue de
//            trois champs ne justifie pas un fichier de plus a tenir a jour.
//            Le dialogue n'applique AUCUNE regle : il lit les champs, appelle le service,
//            affiche son message. Un nom en double, un nom vide, une couleur invalide sont
//            refuses par le service, avec SA phrase.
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
