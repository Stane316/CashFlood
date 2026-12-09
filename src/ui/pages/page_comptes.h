// ----------------------------------------------------------------------------
// page_comptes.h
// Role : la page « Mes comptes » : lister, ajouter, modifier, supprimer, deplacer.
// Module : M2 (comptes), etape U3 — branchee sur ServiceCompte, jamais sur le depot.
// Auteur  : Stane            Date : 02/12/2026
// Date : 02/12/2026
// Remarque : la page ne contient aucune regle metier : elle affiche ce que le service
//            renvoie et montre ses messages d'erreur tels quels (RM-C1 a RM-C3).
// ----------------------------------------------------------------------------
#ifndef PAGE_COMPTES_H
#define PAGE_COMPTES_H

#include <QWidget>

#include "core/modele/compte.h"

class ServiceCompte;
class MessageAction;
class EtatVide;
class QStackedWidget;
class QListWidget;
class QLabel;
class QPushButton;

namespace Ui { class PageComptes; }

class PageComptes : public QWidget
{
    Q_OBJECT

public:
    // S2c : un seul service. La page demande le solde courant et le nombre d'operations au
    // service des comptes, qui tient deja le depot des operations ; elle ne voit plus aucun
    // depot (RT-13).
    explicit PageComptes(ServiceCompte *service, QWidget *parent = nullptr);
    ~PageComptes() override;

    // Relit tout et redessine la liste : appele apres chaque operation reussie.
    void rafraichir();

public:
    bool selection_active() const { return compte_selectionne().id > 0; }

public slots:
    // Contrat clavier (chantier M8-U, lot U-5) : la fenetre transmet Ctrl+N, Suppr, F5 et Echap
    // a la page AFFICHEE par ces quatre noms, identiques partout. Une page qui n'a rien a faire
    // d'un geste le declare quand meme : son slot ne fait rien, et le menu reste utilisable.
    void action_principale();   // Ctrl+N : le geste principal de l'ecran
    void supprimer_ligne();     // Suppr  : supprime la ligne selectionnee
    void rafraichir_affichage();// F5     : relit les donnees
    void effacer_filtres();     // Echap  : revient a la liste complete

private slots:
    void ajouter();
    void modifier();
    void supprimer();
    void monter();
    void descendre();

private:
    // Compte correspondant a la ligne selectionnee ; id 0 si aucune.
    Compte compte_selectionne() const;
    void mettre_a_jour_boutons();

    Ui::PageComptes *m_ui;
    ServiceCompte *m_service;
    // C5 (lot U-4) : la bande de confirmation des actions.
    MessageAction *m_message = nullptr;
    // C6 (lot U-4) : l'invitation affichee quand il n'y a aucun compte.
    EtatVide *m_etat_vide = nullptr;
};

#endif // PAGE_COMPTES_H
