// ----------------------------------------------------------------------------
// page_tableau_de_bord.h
// Rôle    : l'écran d'accueil du produit (BO-8, S9b) : trois chiffres, une progression
//           d'ensemble, les dépassements.
// Module  : BO-8 (tableau de bord)   Exigences : EX-R2 · EX-Q4 ; fiche BO-8, § 10.
// Auteur  : Stane                    Date : 07/12/2026
//
// Ce que cette page ne fait PAS, et c'est volontaire :
//   - aucune requête : les trois agrégats viennent de ServiceBudget (S9a), les progressions
//     aussi. La page ne connaît ni SQL ni dépôt ;
//   - aucun graphique dessine ici : c'est BO-1 (S11a), et il vit sous garde dans
//     src/ui/graphiques/ ; cette page ne fait que demander la vue a Graphiques::creer_vue()
//     et afficher la ligne d'explication quand le module Qt Charts est absent ;
//   - aucun calcul de montant : elle affiche ce que le service lui donne, avec
//     Composants::formater_montant().
//
// Elle se rafraîchit sur SIGNAL, jamais par minuterie : une opération ajoutée, un budget
// modifié, une remise à zéro la mettent à jour. Un tableau de bord qui n'a pas vu la dernière
// dépense est pire qu'aucun tableau de bord.
// ----------------------------------------------------------------------------
#ifndef PAGE_TABLEAU_DE_BORD_H
#define PAGE_TABLEAU_DE_BORD_H

#include <QDate>
#include <QWidget>

class QLabel;
class QListWidget;
class QProgressBar;
class ServiceBudget;

class PageTableauDeBord : public QWidget
{
    Q_OBJECT

public:
    // Les services sont prêtés, jamais possédés : same rule as the other pages.
    explicit PageTableauDeBord(ServiceBudget *service_budget, QWidget *parent = nullptr);

    // Relit les chiffres et redessine les trois blocs. publique pour la fenêtre (après une
    // remise à zéro) et pour la mesure (le banc l'appelle et chronomètre).
    void rafraichir();

private:
    void construire_interface();

    // Un bloc = une carte avec un titre. Le contenu est fourni par l'appelant.
    QWidget *bloc(const QString &titre, QWidget *contenu);

    // Une des trois cartes de chiffres : libellé, valeur, et une précision en dessous.
    QWidget *carte_chiffre(const QString &libelle, QLabel **valeur, QLabel **precision);

    ServiceBudget *m_service_budget;

    QLabel *m_total_depenses = nullptr;
    QLabel *m_precision_total = nullptr;
    QLabel *m_reste_a_depenser = nullptr;
    QLabel *m_precision_reste = nullptr;
    QLabel *m_categorie_dominante = nullptr;
    QLabel *m_precision_categorie = nullptr;

    QProgressBar *m_progression = nullptr;
    QLabel *m_texte_progression = nullptr;

    QListWidget *m_alertes = nullptr;
    QLabel *m_texte_alertes = nullptr;

    // BO-1 (S11a) : la ligne qui remplace les graphiques quand Qt Charts est absent.
    // nullptr dans l'autre configuration, ou l'onglet existe.
    QLabel *m_texte_sans_graphiques = nullptr;

    // BO-1 : la vue des graphiques, quand elle existe. Gardee pour la rafraichir en meme
    // temps que la page (Graphiques::rafraichir).
    QWidget *m_vue_graphiques = nullptr;

    Q_DISABLE_COPY(PageTableauDeBord)
};

#endif // PAGE_TABLEAU_DE_BORD_H
