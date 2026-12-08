// ----------------------------------------------------------------------------
// page_transactions.h
// Role : la page « Transactions » : la liste des operations, ses filtres, et les trois
//        gestes (ajouter, modifier, supprimer).
// Module : M4 (transactions), fiche etapes U1 a U6   Auteur : Stane   Date : 03/12/2026
// Remarque : depuis le lot L3, la page suit la fiche M4 (§2.4) : un MODELE et un PROXY,
//            plus une QTableView. Le tri est numerique (Qt::UserRole) et la ligne se lit
//            toujours par mapToSource. Le composant C8 (QTableWidget) reste disponible
//            pour les pages qui n'ont pas besoin de trier.
// ----------------------------------------------------------------------------
#ifndef PAGE_TRANSACTIONS_H
#define PAGE_TRANSACTIONS_H

#include <QWidget>

#include "core/modele/filtre_transactions.h"
#include "core/modele/transaction.h"

class ServiceTransaction;
class ServiceCompte;
class ServiceCategorie;
class ModeleTransactions;
class ProxyTransactions;
class BarreFiltres;
class QTableView;
class QLabel;
class QPushButton;
class EtatVide;

class PageTransactions : public QWidget
{
    Q_OBJECT

public:
    // S2c : trois services, aucun depot. Les listes deroulantes des filtres et les deux
    // dialogues se remplissent par serviceComptes->lister() et serviceCategories->lister().
    PageTransactions(ServiceTransaction *service,
                     ServiceCompte *serviceComptes,
                     ServiceCategorie *serviceCategories,
                     QWidget *parent = nullptr);
    ~PageTransactions() override;

    // Relit tout et redessine : au depart, apres chaque operation, et quand un service
    // signale un changement (trois signaux, fiche M4 etape U6).
    void rafraichir();

    // BO-2 (S10) : les operations TELLES QU'AFFICHEES, filtres et tri compris, dans l'ordre des
    // lignes. C'est la liste que l'export ecrit : « ce que je vois est ce qui sort ». Une
    // methode sur la page plutot qu'une requete dans la fenetre : la page est la seule a
    // connaitre le filtre courant, et aucune requete SQL ne remonte dans l'interface.
    QList<Transaction> transactions_affichees() const;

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
    void modifier_selection();
    void supprimer_selection();
    void mise_a_jour_boutons();
    // La barre de filtres a change : on ne relit pas la base pour le texte seul.
    void appliquer_filtres();

private:
    QWidget *creer_bloc_resume(const QString &legende, QLabel *&valeur);
    void remplir_modeles();
    void mise_a_jour_resume();
    void mise_a_jour_etat_vide();
    // La ligne affichee -> la ligne du modele. Sans mapToSource, on modifierait la
    // mauvaise operation des que le tableau est trie (piege 2 de la fiche M4).
    int ligne_source_selectionnee() const;

    ServiceTransaction *m_service = nullptr;
    ServiceCompte *m_service_comptes = nullptr;
    ServiceCategorie *m_service_categories = nullptr;

    // Le filtre est CONSERVE par la page (fiche M4, etape U6) : chaque rechargement
    // appelle rechercher(m_filtre_courant), donc les filtres survivent aux ajouts.
    // Depuis le lot L7 (M6-U2) il porte aussi le TEXTE cherche : le service l'applique.
    FiltreTransactions m_filtre_courant;

    // Combien d'operations existent, filtre mis a part : c'est le « sur 46 » du resume.
    // Sans filtre, c'est le nombre de lignes du modele ; avec un filtre, la page doit le
    // demander au service, puisque le modele ne porte plus que les lignes retenues.
    int m_total_base = 0;

    ModeleTransactions *m_modele = nullptr;
    ProxyTransactions *m_proxy = nullptr;
    QTableView *m_vue = nullptr;
    BarreFiltres *m_barre_filtres = nullptr;

    QPushButton *m_bouton_ajouter = nullptr;
    QPushButton *m_bouton_modifier = nullptr;
    QPushButton *m_bouton_supprimer = nullptr;

    QWidget *m_etat_vide = nullptr;
    QWidget *m_etat_filtre = nullptr;

    QLabel *m_nombre = nullptr;

    // « 25 opération(s) affichée(s) sur 25 » : affiche a droite des boutons depuis S8b.
    QLabel *m_resume = nullptr;
    QLabel *m_revenus = nullptr;
    QLabel *m_depenses = nullptr;
    QLabel *m_solde = nullptr;
};

#endif // PAGE_TRANSACTIONS_H
