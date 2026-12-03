// ----------------------------------------------------------------------------
// page_transactions.h
// Role : la page « Transactions » : montrer les operations du fiche M4, etape U1-U2.
// Module : M4 (transactions), etage U, lots U1 (page) et U2 (tableau)
// Date : 03/12/2026        Base : socle visuel M8-U (jetons, composants, retours)
// Remarque : la page ne contient AUCUNE regle metier. Elle demande la liste au
//            service et affiche ce qu'il renvoie ; le tri (date decroissante puis
//            identifiant decroissant) est celui du service, pas celui de la page.
// ----------------------------------------------------------------------------
#ifndef PAGE_TRANSACTIONS_H
#define PAGE_TRANSACTIONS_H

#include <QWidget>

class QResizeEvent;

#include "core/modele/transaction.h"

class ServiceTransaction;
class ServiceCompte;
class DepotCompte;
class DepotCategorie;
class QTableWidget;
class QLabel;
class QPushButton;

class PageTransactions : public QWidget
{
    Q_OBJECT

public:
    PageTransactions(ServiceTransaction *service,
                     ServiceCompte *serviceComptes,
                     DepotCompte *comptes,
                     DepotCategorie *categories,
                     QWidget *parent = nullptr);
    ~PageTransactions() override;

    // Relit tout et redessine : appele au depart, apres chaque operation, et quand
    // le service signale un changement.
    void rafraichir();

protected:
    // La fenetre peut descendre a 880 px : les six colonnes n'y tiennent pas. On masque
    // alors la colonne « Type » (le signe et la couleur du montant la disent deja).
    void resizeEvent(QResizeEvent *evenement) override;

private slots:
    void ajouter();
    void modifier_selection();
    void supprimer_selection();
    void mise_a_jour_boutons();

private:
    // La ligne affichee ne porte aucun identifiant visible : l'identifiant de l'operation
    // est range dans Qt::UserRole de la case de la date. On ne relit jamais le texte.
    int identifiant_ligne(int ligne) const;
    int ligne_selectionnee() const;
    void remplir_tableau(const QList<Transaction> &transactions);
    void mise_a_jour_resume(const QList<Transaction> &transactions);
    void mise_a_jour_etat_vide(int nombre);
    void ajuster_colonnes();
    QWidget *creer_bloc_resume(const QString &legende, QLabel *&valeur, QWidget *parent);

    // Nom lisible d'un compte ou d'une categorie. Un identifiant inconnu ne doit jamais
    // produire une case vide : on l'ecrit, sinon l'utilisateur croit a une donnee perdue.
    QString nom_compte(int identifiant) const;
    QString nom_categorie(int identifiant) const;

    ServiceTransaction *m_service = nullptr;
    ServiceCompte *m_service_comptes = nullptr;
    DepotCompte *m_comptes = nullptr;
    DepotCategorie *m_categories = nullptr;

    QTableWidget *m_tableau = nullptr;
    QPushButton *m_bouton_ajouter = nullptr;
    QPushButton *m_bouton_modifier = nullptr;
    QPushButton *m_bouton_supprimer = nullptr;
    QWidget *m_etat_vide = nullptr;
    QLabel *m_nombre = nullptr;
    QLabel *m_revenus = nullptr;
    QLabel *m_depenses = nullptr;
    QLabel *m_solde = nullptr;
};

#endif // PAGE_TRANSACTIONS_H
