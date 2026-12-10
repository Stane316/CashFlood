// ----------------------------------------------------------------------------
// page_reglages.h
// Rôle    : la page « Réglages » : le centre de personnalisation et de gestion de
//           Cash Flood (sprint 05, refonte du 10/12/2026).
// Module  : M5 (budgets et réglages), étage U   Auteur : Stane   Date : 10/12/2026
//
// CE QUI A CHANGÉ, ET POURQUOI
//   La page était une colonne de contrôles posée en haut à gauche : un compteur, un bouton,
//   deux boutons de données, et 300 px de vide en dessous. Rien n'était faux, mais rien ne
//   disait non plus à quoi servait l'écran. Elle est maintenant composée de cinq cartes :
//   Apparence · Période budgétaire · Données · À propos · Zone sensible.
//
// CE QUE LA PAGE NE FAIT TOUJOURS PAS
//   - elle ne calcule rien : le jour vient de ServiceParametres, la période de
//     PeriodeBudgetaire::contenant() (RT-01) ;
//   - elle n'écrit jamais un réglage d'apparence : elle ÉMET `apparence_choisie`, et c'est
//     FenetrePrincipale qui applique ET enregistre (un seul chemin, comme l'interrupteur de
//     l'en-tête du correctif 11) ;
//   - elle ne touche ni au fichier de base ni au menu : `export_demande` déclenche la MÊME
//     commande que le menu Fichier, il n'y a pas deux exports dans le produit.
//
// LE .UI N'EST PAS TOUCHÉ (règle du Lot 1 : les 13 .ui sont interdits). Les widgets du
// .ui sont donc RÉUTILISÉS tels quels (mêmes noms d'objet, même contrat pour les tests) et
// replacés dans les nouvelles cartes. Aucun d'eux n'est recréé sous un autre nom.
// ----------------------------------------------------------------------------
#ifndef PAGE_REGLAGES_H
#define PAGE_REGLAGES_H

#include <QString>
#include <QWidget>

#include "ui/widgets/choix_theme.h"

class ChoixTheme;
class MessageAction;
class QGridLayout;
class QLabel;
class QPushButton;
class QScrollArea;
class QVBoxLayout;
class ServiceBudget;
class ServiceDonnees;
class ServiceParametres;

namespace Ui { class PageReglages; }

class PageReglages : public QWidget
{
    Q_OBJECT

public:
    // ServiceParametres : les réglages eux-mêmes (jour de début, apparence).
    // ServiceBudget : seulement pour savoir si des budgets existent, et donc si changer le
    //   jour décalera des plafonds déjà posés.
    // ServiceDonnees : la sauvegarde, le résumé des données et la remise à zéro.
    PageReglages(ServiceParametres *service_parametres, ServiceBudget *service_budget,
                 ServiceDonnees *service_donnees, QWidget *parent = nullptr);
    ~PageReglages() override;

    // La fenêtre seule connaît la base (RT-13) : elle pousse ici ce que la page a le droit
    // d'AFFICHER (chemin et version de schéma), jamais le gestionnaire.
    void set_informations_base(const QString &chemin, int version_schema);

    // L'état du système d'exploitation, quand il a pu être lu. La page s'en sert pour la
    // seule chose qui la concerne : dire la vérité sur le mode « Suivre le système ».
    void set_etat_systeme(bool detecte, bool sombre);

public slots:
    // Relit le réglage enregistré et remet la page dans l'état « rien à enregistrer ».
    void recharger();

    // Relit la préférence d'apparence et coche la bonne carte. Appelée par la fenêtre
    // quand le thème change ailleurs (interrupteur de l'en-tête, menu, raccourci).
    void rafraichir_apparence();

    // Contrat clavier (chantier M8-U, lot U-5) : Ctrl+N, Suppr, F5 et Échap arrivent ici
    // par la fenêtre. Sur cet écran, le geste principal est « Enregistrer ».
    void action_principale();
    void supprimer_ligne();
    void rafraichir_affichage();
    void effacer_filtres();

signals:
    // L'utilisateur a cliqué une des trois cartes d'apparence. La page dit ce qu'il veut,
    // elle ne l'applique pas.
    void apparence_choisie(Apparence apparence);

    // « Exporter les opérations » : la fenêtre exécute sa commande d'export CSV, celle du
    // menu Fichier. Aucun second moteur d'export n'existe.
    void export_demande();
    void import_demande();
    void restauration_demande();

protected:
    // Entrée dans le champ du jour veut dire « Enregistrer » (critère 8).
    bool eventFilter(QObject *objet, QEvent *evenement) override;

    // Le passage d'une à deux colonnes : voir ajuster_colonnes().
    void resizeEvent(QResizeEvent *evenement) override;
    void showEvent(QShowEvent *evenement) override;

private slots:
    void previsualiser();  // à chaque frappe : montre la période, sans rien écrire en base
    void enregistrer();    // le seul endroit qui écrit le réglage du jour
    void sauvegarder_base();
    void reinitialiser_donnees();
    void choisir_apparence();
    void ajuster_colonnes();
    void actualiser_resume();

private:
    // Une carte du produit avec son titre et son sous-titre. `contenu` reçoit la disposition
    // de la carte, que l'appelant remplit.
    QWidget *creer_carte(const QString &titre, const QString &sous_titre,
                         QVBoxLayout **contenu);
    // Une ligne « libellé : valeur » de la carte À propos. Rend l'étiquette de la valeur,
    // pour qu'un appelant puisse la mettre à jour plus tard.
    QLabel *ligne_information(QVBoxLayout *contenu, const QString &libelle,
                              const QString &valeur);

    Ui::PageReglages *m_ui;
    ServiceParametres *m_service_parametres;
    ServiceBudget *m_service_budget;
    ServiceDonnees *m_service_donnees;
    MessageAction *m_message = nullptr;

    // --- structure -------------------------------------------------------
    QWidget *m_contenu = nullptr;
    QGridLayout *m_grille = nullptr;
    // Les trois choix d'apparence, replacés en ligne ou en colonne selon la largeur.
    QGridLayout *m_rangee_choix = nullptr;
    // Les deux rangées de boutons, mêmes raisons : elles se replient en colonne étroite.
    QGridLayout *m_ligne_periode = nullptr;
    QGridLayout *m_ligne_donnees = nullptr;
    // Etat courant (false = une colonne) et « deja posee » : les deux sont necessaires,
    // sinon la premiere revue croit la disposition bonne et ne pose jamais les etirements.
    // Nombre de colonnes réellement posé (0 = aucune disposition posée pour l'instant).
    int m_colonnes = 0;
    bool m_disposition_posee = false;

    // Les cinq cartes, dans l'ordre de lecture. Gardées pour le passage une / deux colonnes.
    QWidget *m_carte_apparence = nullptr;
    QWidget *m_carte_periode = nullptr;
    QWidget *m_carte_donnees = nullptr;
    QWidget *m_carte_propos = nullptr;
    QWidget *m_carte_sensible = nullptr;

    // --- apparence -------------------------------------------------------
    ChoixTheme *m_choix_systeme = nullptr;
    ChoixTheme *m_choix_clair = nullptr;
    ChoixTheme *m_choix_sombre = nullptr;
    QLabel *m_etat_apparence = nullptr;
    bool m_systeme_detecte = false;
    bool m_systeme_sombre = false;

    // --- données ---------------------------------------------------------
    QLabel *m_resume_base = nullptr;
    QLabel *m_chemin_base = nullptr;
    QLabel *m_version_schema = nullptr;
    QPushButton *m_bouton_exporter = nullptr;
    QPushButton *m_bouton_importer = nullptr;
    QPushButton *m_bouton_restaurer = nullptr;
    QString m_chemin_base_texte;
    int m_version_schema_valeur = 0;

    int m_jour_enregistre = 1; // ce que la base contient, pour savoir si le champ a bougé
};

#endif // PAGE_REGLAGES_H
