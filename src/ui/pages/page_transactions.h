// ----------------------------------------------------------------------------
// page_transactions.h
// Role : la page « Transactions » : la liste des operations, ses filtres, et les trois
//        gestes (ajouter, modifier, supprimer).
// La page affiche les opérations dans une QTableView alimentée par un modèle et un proxy.
// Le tri est numérique via Qt::UserRole et les lignes sélectionnées sont converties avec
// mapToSource. QTableWidget reste adapté aux vues qui ne nécessitent pas de tri.
// ----------------------------------------------------------------------------
#ifndef PAGE_TRANSACTIONS_H
#define PAGE_TRANSACTIONS_H

#include <QWidget>
#include <QPointer>

// la page a besoin du type Toast (variantes) et de PileToasts. C'est une
// dependance d'interface a interface, dans la meme couche : le socle visuel ne remonte
// jamais vers les pages.
#include <functional>

#include "ui/widgets/toast.h"

#include "core/modele/filtre_transactions.h"
#include "core/modele/transaction.h"

struct SaisieAnalysee;
class ServiceTransaction;
class ServiceCompte;
class ServiceCategorie;
class ServiceEtiquette;
class ServiceRecurrence;
class ModeleTransactions;
class ProxyTransactions;
class BarreFiltres;
class QTableView;
class QLabel;
class QPushButton;
class EtatVide;
class PileToasts;

class PageTransactions : public QWidget
{
    Q_OBJECT

public:
    // trois services, aucun depot. Les listes deroulantes des filtres et les deux
    // dialogues se remplissent par serviceComptes->lister() et serviceCategories->lister().
    // le service des etiquettes arrive en DERNIER, apres le parent, pour
    // que les appelants existants (fenetre, tests de mise en page) compilent sans changer une
    // ligne. Nul = la page est celle d'avant : pas de colonne remplie, pas de champ dans le
    // dialogue. C'est la meme convention que installer_notifications.
    PageTransactions(ServiceTransaction *service,
                     ServiceCompte *serviceComptes,
                     ServiceCategorie *serviceCategories,
                     QWidget *parent = nullptr,
                     ServiceEtiquette *serviceEtiquettes = nullptr);
    ~PageTransactions() override;

    // Relire et redessiner les données au démarrage, après une opération et lorsqu'un service
    // signale un changement.
    void rafraichir();
    void filtrer_sur_jour(const QDate &date);

    // la page recoit la pile de notifications de la fenetre. Si elle n'est
    // pas installee (tests, page montee seule), la page se comporte EXACTEMENT comme avant :
    // aucune notification, aucun changement de parcours. C'est ce qui permet d'ajouter les
    // toasts sans toucher un seul cas de test existant.
    void installer_notifications(PileToasts *pile);
    void installer_recurrences(ServiceRecurrence *service);

    // les operations TELLES QU'AFFICHEES, filtres et tri compris, dans l'ordre des
    // lignes. C'est la liste que l'export ecrit : « ce que je vois est ce qui sort ». Une
    // methode sur la page plutot qu'une requete dans la fenetre : la page est la seule a
    // connaitre le filtre courant, et aucune requete SQL ne remonte dans l'interface.
    QList<Transaction> transactions_affichees() const;

public slots:
    // La fenêtre transmet Ctrl+N, Suppr, F5 et Échap à la page affichée via ces slots. Une page
    // qui ne prend pas en charge un raccourci peut laisser son slot vide sans désactiver le menu.
    void action_principale();   // Ctrl+N : le geste principal de l'ecran
    bool transaction_selectionnee() const { return ligne_source_selectionnee() >= 0; }
    void supprimer_ligne();     // Suppr  : supprime la ligne selectionnee
    void rafraichir_affichage();// F5     : relit les donnees
    void effacer_filtres();     // Echap  : revient a la liste complete

private slots:
    void ajouter();
    void saisie_rapide();
    void modifier_selection();
    void supprimer_selection();
    void mise_a_jour_boutons();
    // La barre de filtres a change : on ne relit pas la base pour le texte seul.
    void appliquer_filtres();

private:
    void ouvrir_ajout(const SaisieAnalysee *saisie);
    QWidget *creer_bloc_resume(const QString &legende, QLabel *&valeur);
    void remplir_modeles();
    void mise_a_jour_resume();
    void mise_a_jour_etat_vide();

    // les deux aides qui parlent a l'utilisateur quand une notification est
    // installee. Elles ne font rien sans pile.
    void confirmer_par_toast(const QString &texte, const QString &action, int duree_en_ms,
                             const std::function<void()> &annulation, bool est_suppression = false);
    void annoncer_toast(const QString &texte, Toast::Type type);
    // Afficher le toast de suppression et gérer son annulation dans une méthode dédiée afin
    // que supprimer_selection() reste facile à lire.
    void proposer_annulation_suppression();
    // Convertir la ligne affichée en ligne du modèle; sans mapToSource, le tri pourrait faire
    // modifier ou supprimer une opération différente de celle qui est sélectionnée.
    int ligne_source_selectionnee() const;

    ServiceTransaction *m_service = nullptr;
    ServiceCompte *m_service_comptes = nullptr;
    ServiceCategorie *m_service_categories = nullptr;
    // nul quand la page est montee sans etiquettes (tests existants).
    ServiceEtiquette *m_service_etiquettes = nullptr;
    ServiceRecurrence *m_service_recurrence = nullptr;
    QLabel *m_etiquette_echeances = nullptr;

    // Conserver le filtre courant lors des rechargements pour qu'il reste actif après un ajout.
    // Il inclut aussi le texte recherché, que le service applique aux opérations.
    FiltreTransactions m_filtre_courant;

    // Combien d'operations existent, filtre mis a part : c'est le « sur 46 » du resume.
    // Sans filtre, c'est le nombre de lignes du modele ; avec un filtre, la page doit le
    // demander au service, puisque le modele ne porte plus que les lignes retenues.
    int m_total_base = 0;

    ModeleTransactions *m_modele = nullptr;
    ProxyTransactions *m_proxy = nullptr;

    // la pile de notifications de la fenetre, ou nullptr quand la page est
    // montee seule (tests). Rien ne casse sans elle : c'est la condition de non-regression.
    PileToasts *m_toasts = nullptr;
    QPointer<Toast> m_toast_suppression;
    QTableView *m_vue = nullptr;
    BarreFiltres *m_barre_filtres = nullptr;

    QPushButton *m_bouton_ajouter = nullptr;
    QPushButton *m_bouton_modifier = nullptr;
    QPushButton *m_bouton_supprimer = nullptr;

    QWidget *m_etat_vide = nullptr;
    QWidget *m_etat_filtre = nullptr;

    QLabel *m_nombre = nullptr;

    // « 25 opération(s) affichée(s) sur 25 » : affiche a droite des boutons depuis.
    QLabel *m_resume = nullptr;
    QLabel *m_revenus = nullptr;
    QLabel *m_depenses = nullptr;
    QLabel *m_solde = nullptr;
};

#endif // PAGE_TRANSACTIONS_H
