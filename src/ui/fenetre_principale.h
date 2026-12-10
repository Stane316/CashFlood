// ----------------------------------------------------------------------------
// fenetre_principale.h
// Role : la fenetre du logiciel : affiche les pages et transmet les gestes du menu.
// Module : assemblage (M8)   Auteur : Stane   Date : 02/12/2026
//          CORRIGE le 06/12/2026 (sous-sprint S2b) : la fenetre n'ouvre plus la base et ne
//          construit plus aucun service. Elle RECOIT un ContexteApplication rempli par
//          main(). C'est la seule facon de tenir RT-13 : l'interface ne connait plus ni
//          depot ni GestionnaireBase (COUCHE-02 : 14 -> 0).
// Remarque : la fenetre ne possede rien de ce que le contexte lui designe ; elle n'a donc
//            plus de destructeur.
// ----------------------------------------------------------------------------
#ifndef FENETRE_PRINCIPALE_H
#define FENETRE_PRINCIPALE_H

#include <QMainWindow>
#include <QPointer>

#include "core/modele/transaction.h"
#include "core/services/plan_demo.h"
#include "ui/widgets/toast.h"

#include "core/contexte_application.h"
#include "ui/icones.h"
#include "ui/menu.h"
#include "ui/widgets/barre_navigation.h"
#include "ui/widgets/choix_theme.h"

class PaletteCommandes;
class PageBudgets;
class PageComptes;
class PageTransactions;
class PageCategories;
class PageReglages;
class PageTableauDeBord;
class InterrupteurTheme;
class QStackedWidget;
class QLabel;
class QPushButton;
class QCloseEvent;

// Les cinq index de la pile, nommes une seule fois (RT-15). afficher_page(0..4) reste le
// contrat de la fenetre : ces noms ne le remplacent pas, ils evitent le 2 en clair.
namespace PagesFenetre
{
enum : int
{
    Comptes = 0,
    Transactions = 1,
    Budgets = 2,
    Categories = 3,
    Reglages = 4,
    // BO-8 (S9b) : le tableau de bord est la SIXIEME destination. Il recoit l'index 5, donc
    // AUCUNE des cinq pages existantes ne change de numero : la liste « 0 a 4 » est ecrite
    // partout dans le produit (menu, pastilles, recette, pilote), et la deplacer aurait casse
    // ces appelants sans rien apporter. C'est la page AFFICHEE au lancement qui change.
    TableauDeBord = 5
};
}

class DetecteurThemeSysteme;

class FenetrePrincipale : public QMainWindow
{
    Q_OBJECT

public:
    // Le contexte est rempli par main() : la base y est ouverte (ou non), et les six
    // services y sont construits. « est_base_ouverte == false » : la fenetre affiche pourquoi.
    explicit FenetrePrincipale(const ContexteApplication &contexte, QWidget *parent = nullptr);

    // Sprint 07 (N-6) : le point d'entree UNIQUE des notifications ephemeres. Une page ou un
    // dialogue n'a pas a savoir ou se trouve la pile, ni comment elle s'empile. Publique
    // parce que c'est l'API que les pages appellent (page_transactions l'utilise via la pile
    // qu'on lui installe, les autres pages passent par ici).
    void notifier(const QString &texte, Toast::Type type, const QString &action = QString())
    { notifier(texte, type, action, Toast::duree_par_type(type)); }
    void notifier(const QString &texte, Toast::Type type, const QString &action, int duree_en_ms);
    PileToasts *pile_toasts() const { return m_pile_toasts; }
    void demarrer_accueil();

protected:
    // La taille et la position de la fenetre sont memorisees a la fermeture et reprises au
    // lancement suivant (critere 9 du chantier M8-U, lot U-5).
    void closeEvent(QCloseEvent *evenement) override;

    // La geometrie n'est connue qu'une fois la fenetre montree : c'est donc la premiere
    // apparition qui declare l'ordre de tabulation de la page affichee (correctif du 05/12).
    void showEvent(QShowEvent *evenement) override;

    // SPRINT 04 : la barre d'etat est un texte long (chemin de la base) qui n'a pas le droit
    // de se faire couper par le bord de la fenetre. A chaque changement de largeur, on
    // re-coupe le texte AVEC des points de suspension plutot que de le laisser rogner.
    void resizeEvent(QResizeEvent *evenement) override;

private slots:
    // Les gestes du menu et du clavier. Chacun ne fait qu'une chose, et la page decide.
    void nouveau();
    void supprimer_selection();
    void rafraichir_page();
    // Recalcule les pastilles de la barre de navigation (alertes de budget). Appelee apres
    // chaque geste qui peut changer une depense, et a la construction.
    void rafraichir_pastilles();
    void effacer_filtres();
    void sauvegarder_base();
    // BO-2 (S10) : export CSV des operations affichees.
    void exporter_transactions();
    void importer_transactions_csv();
    void generer_rapport_mensuel();
    void restaurer_sauvegarde();
    void reinitialiser_donnees();
    void a_propos();

    // Met la coche et l'icone (soleil / lune) de l'action en accord avec `Theme::mode_courant()`.
    // Appelee a la construction, apres chaque bascule, et a chaque `theme_change()` — donc
    // aussi si un autre ecran change le theme. SLOT : le socle emet par SIGNAL/SLOT.
    void rafraichir_action_theme();
    // Sprint 07 : les alertes de budget au moment de la depense (N-6). Branchee sur
    // ServiceTransaction::transaction_ajoutee, donc jamais sur un simple rechargement.
    void signaler_alertes_budget(const Transaction &transaction);

    // Correctif 11 (10/12) : le geste de l'interrupteur de l'en-tete. Il suit EXACTEMENT le
    // meme chemin que l'action du menu (basculer_theme) : un seul endroit applique et
    // enregistre le mode, quel que soit le geste.
    void basculer_theme_depuis_interrupteur(bool sombre);

    // BO-4 (10/12) : la bascule clair / sombre du menu Affichage. `sombre` vient de l'action
    // cochable ; la fenetre applique le mode, l'enregistre, et remet l'icone de l'action a
    // jour. Un seul chemin : l'action est la seule porte d'entree du changement de theme.
    void basculer_theme(bool sombre);

    // --- sprint 05 : l'apparence choisie dans les reglages -----------------
    // La page emet ce que l'utilisateur a clique ; la fenetre applique ET enregistre.
    void choisir_apparence(Apparence apparence);
    // Le systeme a change de camp, et la preference est « suivre le systeme » : on applique
    // le nouveau mode sans toucher a la preference (sinon le suivi mourrait au premier
    // basculement, ce qui est exactement le defaut que la directive interdit).
    void suivre_le_systeme(bool sombre);

private:
    void construire_interface();
    void construire_menu();
    void ouvrir_palette_commandes();
    void executer_commande_palette(const QString &id);
    void charger_exemple_menu();
    bool charger_exemple(PlanDemo::Profil profil, int jour_debut = 0);
    void actualiser_indicateur_demo();
    void signaler_budgets_demo();
    // Donne un geste clavier a la page AFFICHEE. Elle seule sait ce que « nouveau » veut dire
    // chez elle ; la fenetre ne fait que transmettre (le contrat est dans le commentaire de
    // chaque page : action_principale(), supprimer_ligne(), rafraichir_affichage(),
    // effacer_filtres()).
    void transmettre_a_la_page(const char *methode) const;
    void restaurer_geometrie();
    QWidget *construire_page_a_venir(const QString &titre, const QString &explication);
    // S8a : la navigation est un composant a part (C11). La fenetre ne fabrique plus de
    // bouton de navigation elle-meme ; elle declare les cinq destinations et se contente
    // d'ecouter ce que la barre annonce.
    void construire_barre_navigation();

    void afficher_page(int index);
    void generer_recurrences_dues();
    void rafraichir_barre_etat();
    // Sprint 04 : pose dans l'etiquette le texte complet, coupe au milieu si la place
    // manque. Le texte entier reste dans l'infobulle : rien n'est perdu, rien n'est rogne.
    void appliquer_texte_etat();


    // Copie du contexte : des adresses, rien de plus. Les objets designes sont construits
    // par main() et lui survivent, donc ils vivent plus longtemps que cette fenetre (S2b).
    ContexteApplication m_contexte;

    // Les huit actions du menu (composant C9). Detruites par la fenetre, comme leurs menus.
    Menu::Actions m_actions;
    PaletteCommandes *m_palette_commandes = nullptr;
    QPointer<QWidget> m_focus_avant_palette;

    PageComptes *m_page_comptes = nullptr;
    PageTransactions *m_page_transactions = nullptr;
    // M3-U : la page des categories (lot L5).
    PageCategories *m_page_categories = nullptr;
    PageBudgets *m_page_budgets = nullptr;
    // L9 (M5-U-2) : la vraie page des reglages, index 4 de la barre laterale.
    PageReglages *m_page_reglages = nullptr;
    PageTableauDeBord *m_page_tableau_de_bord = nullptr;
    QStackedWidget *m_pages = nullptr;
    QPointer<QWidget> m_accueil_integre;
    QLabel *m_titre_page = nullptr;
    QLabel *m_sous_titre_page = nullptr;
    QLabel *m_etiquette_etat = nullptr;
    // Sprint 04 : le texte COMPLET de la barre d'etat, garde pour pouvoir le recouper quand
    // la fenetre change de largeur sans refaire les comptes de la base.
    QString m_etat_texte;
    // Correctif 11 : l'interrupteur anime clair / sombre, en haut a droite de l'en-tete.
    // C'est l'acces PRINCIPAL au theme ; l'action du menu Affichage reste, en secondaire.
    InterrupteurTheme *m_interrupteur_theme = nullptr;

    // Sprint 07 : la pile de notifications, posee dans la zone des pages — donc au-dessus
    // du dock et de la barre d'etat, qu'elle ne peut pas recouvrir.
    PileToasts *m_pile_toasts = nullptr;

    // Sprint 05 (10/12) : la detection du theme du systeme, pour l'option « Suivre le
    // systeme » de la page Reglages. C'est la FENETRE qui la possede : la page ne fait que
    // demander une apparence, et c'est ici qu'on decide comment l'honorer.
    DetecteurThemeSysteme *m_detecteur_theme = nullptr;
    BarreNavigation *m_barre_navigation = nullptr;
    // La marque etait dans la barre laterale, qui disparait : elle remonte dans l'en-tete,
    // discretement, pour que la fenetre dise encore de quel logiciel il s'agit.

};

#endif // FENETRE_PRINCIPALE_H
