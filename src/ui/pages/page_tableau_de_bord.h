// ----------------------------------------------------------------------------
// page_tableau_de_bord.h
// Rôle    : l'écran d'accueil du produit (BO-8 + sprint 06 du 10/12/2026) : quatre
//           indicateurs financiers, les dépassements, et les graphiques sous garde.
// Module  : BO-8 (tableau de bord) · sprint 06   Auteur : Stane   Date : 10/12/2026
//
// CE QUI A CHANGÉ AU SPRINT 06, ET CE QUI N'A PAS CHANGÉ
//   Trois chiffres sont devenus quatre indicateurs, et surtout ils ont changé de NATURE :
//   « Total dépensé », « Reste à dépenser » et « Catégorie la plus consommée » décrivaient
//   les BUDGETS. Un tableau de bord financier doit d'abord dire l'argent qui entre et qui
//   sort : Revenus, Dépenses, Flux net, puis le budget. La catégorie dominante n'a pas
//   disparu — elle est dans l'onglet Graphiques (« Dépenses par catégorie »), où elle se lit
//   mieux qu'en un mot.
//
//   Ce qui n'a pas changé : la page ne calcule RIEN (tout vient de ServiceBudget), elle
//   n'écrit aucun SQL, elle se rafraîchit sur SIGNAL et jamais par minuterie, et les
//   graphiques restent sous garde (sans Qt Charts, aucun onglet, une ligne qui explique).
//
// CE QUE LA PAGE REFUSE D'INVENTER (directive §7.4 et §8)
//   - pas d'épargne : le modèle n'a aucune notion d'épargne (un compte peut s'APPELER
//     « Épargne », il n'en est pas une). Un solde d'épargne calculé au jugé serait faux ;
//   - pas de pourcentage de variation quand la période précédente est vide ou nulle : on
//     écrit alors la valeur de la période précédente, ou rien du tout ;
//   - pas de flèche sans mot : la variation est écrite (« 12 % de plus »), la couleur ne
//     porte jamais l'information seule (WCAG 1.4.1).
// ----------------------------------------------------------------------------
#ifndef PAGE_TABLEAU_DE_BORD_H
#define PAGE_TABLEAU_DE_BORD_H

#include <QDate>
#include <QWidget>

class QGridLayout;
class QLabel;
class QListWidget;
class QProgressBar;
class QPushButton;
class QResizeEvent;
class ServiceBudget;
class ServiceTransaction;
class ServiceCategorie;
class ServiceEpargne;
class ServiceRecurrence;
class PageAnalyses;

class PageTableauDeBord : public QWidget
{
    Q_OBJECT

public:
    explicit PageTableauDeBord(ServiceBudget *service_budget, QWidget *parent = nullptr);

    // Relit les chiffres et redessine les blocs. Publique pour la fenêtre (après une remise
    // à zéro) et pour la mesure.
    void rafraichir();
    void installer_analyses(ServiceTransaction *transactions, ServiceCategorie *categories);
    void installer_epargne(ServiceEpargne *epargne);
    void installer_recurrences(ServiceRecurrence *recurrences);
    void invalider_analyses();

signals:
    // « Je n'ai rien à montrer, et voilà par quoi commencer » : la page ne navigue pas
    // elle-même (elle ne connaît pas le dock). La fenêtre décide où aller.
    void aller_aux_comptes();
    void jour_choisi(const QDate &date);
    void rapport_mensuel_demande();

protected:
    void resizeEvent(QResizeEvent *evenement) override;

private slots:
    void ajuster_rangee();

private:
    void construire_interface();
    void rafraichir_objectif_epargne();

    // Un bloc = une carte avec un titre. Le contenu est fourni par l'appelant.
    QWidget *bloc(const QString &titre, QWidget *contenu);

    // Une carte d'indicateur : libellé, valeur, précision, ligne de variation.
    QWidget *carte_indicateur(const QString &libelle, const QString &nom_objet,
                              QLabel **valeur, QLabel **precision, QLabel **variation);

    ServiceBudget *m_service_budget;
    ServiceEpargne *m_service_epargne = nullptr;
    ServiceRecurrence *m_service_recurrence = nullptr;
    QLabel *m_ligne_recurrences = nullptr;
    PageAnalyses *m_analyses = nullptr;
    QLabel *m_ligne_epargne = nullptr;

    // --- les quatre indicateurs (sprint 06) ------------------------------
    QWidget *m_rangee_kpi = nullptr;
    QGridLayout *m_grille_kpi = nullptr;
    // L'etat COURANT de la rangee (false = quatre en ligne, true = deux par deux) et un
    // drapeau qui dit si la rangee a deja ete posee au moins une fois. Les deux sont
    // necessaires : sans le second, la premiere revue croyait la disposition deja bonne et
    // ne faisait rien — mesure du 10/12, deux fois : quatre cartes de largeurs inegales, puis
    // quatre montants rognes (« 350 000 FCF. ») dans une fenetre de 960 px.
    bool m_deux_par_deux = false;
    bool m_rangee_posee = false;
    // Vrai quand la page est repliée (fenêtre étroite) : la liste détaillée des alertes
    // s'efface alors, seul le compte reste.
    bool m_rangee_compacte = false;

    QWidget *m_carte_revenus = nullptr;
    QWidget *m_carte_depenses = nullptr;
    QWidget *m_carte_flux = nullptr;
    QWidget *m_carte_budget = nullptr;

    QLabel *m_revenus = nullptr;
    QLabel *m_precision_revenus = nullptr;
    QLabel *m_variation_revenus = nullptr;

    QLabel *m_depenses = nullptr;
    QLabel *m_precision_depenses = nullptr;
    QLabel *m_variation_depenses = nullptr;

    QLabel *m_flux_net = nullptr;
    QLabel *m_precision_flux = nullptr;
    QLabel *m_variation_flux = nullptr;

    QLabel *m_budget_restant = nullptr;
    QLabel *m_precision_budget = nullptr;
    QProgressBar *m_progression = nullptr;

    // --- état vide -------------------------------------------------------
    // La carte qui remplace les indicateurs quand il n'y a rien à montrer. Jamais un
    // « 0 F » suivi d'un graphique vide : un écran vide qui s'explique vaut mieux qu'un
    // écran faux.
    QWidget *m_bloc_vide = nullptr;
    QPushButton *m_bouton_commencer = nullptr;

    // --- alertes et suivi des budgets ------------------------------------
    QWidget *m_bloc_alerte = nullptr;
    QLabel *m_texte_alertes = nullptr;
    QListWidget *m_alertes = nullptr;

    // Sprint 06 : le suivi budget par budget, à côté des alertes. Les deux blocs sont des
    // listes, donc les deux peuvent grandir honnêtement — c'est le principe retenu au
    // sprint 04 (le vide tombe dans une carte qui sert à quelque chose). Sans lui, la moitié
    // basse du tableau de bord était un cadre vide de 500 px.
    QWidget *m_bloc_budgets = nullptr;
    QListWidget *m_suivi_budgets = nullptr;

    // BO-1 (S11a) : la ligne qui remplace les graphiques quand Qt Charts est absent.
    QLabel *m_texte_sans_graphiques = nullptr;
    QWidget *m_vue_graphiques = nullptr;

    Q_DISABLE_COPY(PageTableauDeBord)
};

#endif // PAGE_TABLEAU_DE_BORD_H
