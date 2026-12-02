// ----------------------------------------------------------------------------
// page_comptes.h
// Role : la page « Mes comptes » : lister, ajouter, modifier, supprimer, deplacer.
// Module : M2 (comptes), etape U3 — branchee sur ServiceCompte, jamais sur le depot.
// Date : 02/12/2026
// Remarque : la page ne contient aucune regle metier : elle affiche ce que le service
//            renvoie et montre ses messages d'erreur tels quels (RM-C1 a RM-C3).
// ----------------------------------------------------------------------------
#ifndef PAGE_COMPTES_H
#define PAGE_COMPTES_H

#include <QWidget>

#include "core/modele/compte.h"

class ServiceCompte;
class DepotTransaction;
class QListWidget;
class QLabel;
class QPushButton;

namespace Ui { class PageComptes; }

class PageComptes : public QWidget
{
    Q_OBJECT

public:
    PageComptes(ServiceCompte *service, DepotTransaction *transactions, QWidget *parent = nullptr);
    ~PageComptes() override;

    // Relit tout et redessine la liste : appele apres chaque operation reussie.
    void rafraichir();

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
    DepotTransaction *m_transactions;
};

#endif // PAGE_COMPTES_H
