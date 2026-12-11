// ----------------------------------------------------------------------------
// fenetre_principale.cpp
// Role : implementation de fenetre_principale.h.
// Module : assemblage (M8)   Auteur : Stane   Date : 02/12/2026
// ----------------------------------------------------------------------------
#include "fenetre_principale.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QDate>
#include <QDesktopServices>
#include <QDialog>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QInputDialog>
#include <QMessageBox>
#include <QMenuBar>
#include <QPushButton>
#include <QSettings>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

// S10a : le module d'export est un BONUS, il vit dans src/bonus/export_csv/ (voir
// docs/ARCHITECTURE_ARBORESCENCE.md). Son dossier est dans le chemin de recherche par son .pri.
#include "export_csv.h"
#include "importateur_csv.h"
#include "core/formatage_montant.h"
#include "core/modele/alerte_budget.h"
#include "core/modele/compte.h"
#include "core/modele/categorie.h"
#include "core/modele/palette_categories.h"
#include "core/services/service_budget.h"
#include "core/services/service_budget.h"
#include "core/services/service_categorie.h"
#include "core/services/service_compte.h"
#include "core/services/service_donnees.h"
#include "core/services/service_restauration.h"
#include "core/services/service_demo.h"
#include "core/services/service_etiquette.h"
#include "core/services/service_epargne.h"
#include "core/services/service_recurrence.h"
#include "core/services/service_parametres.h"
#include "core/services/service_rapport.h"
#include "core/services/service_transaction.h"
#include "core/modele/progression_budget.h"
#include "ui/composants.h"
#include "ui/widgets/palette_commandes.h"
#include "ui/dialogues/dialogue_reinitialisation.h"
#include "ui/dialogues/dialogue_import_csv.h"
#include "ui/dialogues/dialogue_rapport.h"
#include "ui/dialogues/generateur_pdf.h"
#include "ui/dialogues/dialogue_restauration.h"
#include "ui/dialogues/dialogue_accueil.h"
#include "ui/dialogues/sauvegarde_base.h"
#include "ui/icones.h"
#include "ui/graphiques/graphiques.h"
#include "ui/jetons.h"
#include "ui/menu.h"
#include "ui/pages/page_budgets.h"
#include "ui/pages/page_categories.h"
#include "ui/pages/page_comptes.h"
#include "ui/pages/page_reglages.h"
#include "ui/pages/page_tableau_de_bord.h"
#include "ui/pages/page_transactions.h"
#include "ui/theme.h"
#include "ui/widgets/detecteur_theme_systeme.h"
#include "ui/widgets/interrupteur_theme.h"

namespace {
// Protection conservatrice de metadonnees sans comptes : comparer avec les categories
// creees par GestionnaireBase. Un ecart, meme cosmetique, est traite comme personnel.
bool metadonnees_personnelles(const ContexteApplication &c)
{
    if (!c.categories || !c.etiquettes) return true; // incertitude : ne pas supposer vide
    if (!c.etiquettes->lister().isEmpty()) return true;
    const QStringList noms = QStringList() << QStringLiteral("Alimentation") << QStringLiteral("Transport")
        << QStringLiteral("Logement") << QStringLiteral("Santé") << QStringLiteral("Loisirs")
        << QStringLiteral("Éducation") << QStringLiteral("Communication") << QStringLiteral("Revenus")
        << QStringLiteral("Divers");
    const QList<Categorie> cats = c.categories->lister();
    if (cats.size() != noms.size()) return true;
    for (int i = 0; i < noms.size(); ++i) {
        const bool systeme = i == noms.size()-1;
        const QString couleur = systeme ? PaletteCategories::neutre() : PaletteCategories::pour_defaut(i+1);
        bool conforme = false;
        for (const Categorie &cat : cats) {
            if (cat.nom == noms[i] && cat.est_systeme == systeme &&
                cat.ordre == (systeme ? 1000000 : i+1) &&
                cat.couleur.compare(couleur, Qt::CaseInsensitive) == 0) { conforme = true; break; }
        }
        if (!conforme) return true;
    }
    return false;
}
}

FenetrePrincipale::FenetrePrincipale(const ContexteApplication &contexte, QWidget *parent)
    : QMainWindow(parent)
    , m_contexte(contexte)
{
    setWindowTitle(tr("Ca$hfl00d — gestion de budget"));
    // Mesure du 05/12/2026 (lot U-5) : sous 960 px de large, la barre de boutons de la page
    // Comptes ne tient plus — « Supprimer » veut 137 px et n'en recoit que 112, « Descendre »
    // veut 129 px et n'en recoit que 112 : les deux libelles sont coupes en plein mot. A 960 px
    // tout est entier. Comme la taille est desormais MEMORISEE, une fenetre etroite le resterait
    // de session en session : le minimum passe donc de 880x560 a 960x600 (mesure du 05/12,
    // /tmp/harnais_m8u56/largeurs.cpp).
    setMinimumSize(960, 600);
    // Taille et position : celles de la derniere fois, ou 1100 x 700 au premier lancement.
    restaurer_geometrie();

    // S2b : la base a ete ouverte par main(), qui a rempli le contexte. Cette ligne remplace
    // l'ancien ouvrir_base() : la fenetre ne touche plus a la base, elle lit son etat.
    const bool est_base_ouverte = m_contexte.est_base_ouverte;

    construire_interface();
    construire_menu();

    if (est_base_ouverte) {
        // S2c : les pages ne recoivent plus aucun depot, seulement des services. C'est le
        // sous-sprint qui ferme les 8 derniers COUCHE-02 : ce qui etait demande au depot
        // (lister, sommer, compter) est maintenant demande au service, qui tient deja ce
        // depot et ne l'a jamais fait suivre.
        m_page_comptes = new PageComptes(m_contexte.comptes);
        // L9 : les pages ne sont plus posees « a la place » d'une provisoire. La pile est
        // remplie a la fin, dans l'ordre exact de la barre laterale (bloc « L9 » plus bas) :
        // c'est le seul moyen simple de garantir qu'une entree de navigation tombe sur une
        // page et une seule.
        connect(m_contexte.comptes, &ServiceCompte::comptes_modifies,
                this, &FenetrePrincipale::rafraichir_barre_etat);

        // M4-U1 : la page des operations remplace la page provisoire « Module a venir »
        // de l'index 1. Meme precaution que pour les comptes : on INSERE a la place, puis
        // on retire la provisoire, sinon toutes les pages se decalent d'un cran.
        // Sprint 08 : le service des etiquettes arrive en dernier argument (apres le parent,
        // qui vaut nullptr ici) : les etiquettes remplissent la colonne du tableau et le
        // champ du dialogue de saisie.
        m_page_transactions = new PageTransactions(m_contexte.transactions, m_contexte.comptes,
                                                   m_contexte.categories, nullptr,
                                                   m_contexte.etiquettes);
        m_page_transactions->installer_recurrences(m_contexte.recurrences);

        // Un ajout, une modification ou une suppression d'operation change le SOLDE du
        // compte (solde initial + revenus - depenses). La page des comptes doit donc se
        // redessiner : sans cette ligne, la recette R5 de la fiche M4 echoue (le solde
        // reste celui d'avant la suppression jusqu'au redemarrage).
        connect(m_contexte.transactions, &ServiceTransaction::transactions_modifiees,
                m_page_comptes, &PageComptes::rafraichir);

        // M3-U1 a U6 (lot L5) : la page des categories remplace la page provisoire de
        // l'index 3. Meme precaution que pour les deux autres : on insere a la place, puis
        // on retire la provisoire, sinon les pages suivantes se decalent d'un cran.
        m_page_categories = new PageCategories(m_contexte.categories);
        // Sprint 08 (BO-3) : la gestion des etiquettes s'ouvre depuis la page Categories --
        // un seul endroit dans le produit (fiche S08, §5). Le bouton ne coute aucune hauteur.
        m_page_categories->installer_etiquettes(m_contexte.etiquettes);

        // Renommer une categorie change son nom dans la liste des operations (recette R8 de
        // la fiche M3), et supprimer une categorie deplace ses operations vers « Divers » :
        // les deux doivent se voir sans quitter l'ecran. Le troisieme signal de la fiche M4
        // etait deja prevu pour cela.
        connect(m_contexte.categories, &ServiceCategorie::categories_modifiees,
                m_page_transactions, &PageTransactions::rafraichir);

        // DEF-FILTRES-01 (R-17) : la remise a zero avait deux consequences et une seule etait
        // cablee. PageBudgets et PageReglages ecoutaient deja donnees_reinitialisees() ; les
        // trois pages qui montrent des comptes, des operations et des categories, non. Elles
        // gardaient donc a l'ecran — et dans la barre de filtres — des lignes qui n'existent
        // plus. C'est la meme regle pour les trois : aprs un effacement, on relit tout.
        if (m_contexte.donnees != nullptr) {
            connect(m_contexte.donnees, &ServiceDonnees::donnees_reinitialisees,
                    m_page_comptes, &PageComptes::rafraichir);
            connect(m_contexte.donnees, &ServiceDonnees::donnees_reinitialisees,
                    m_page_transactions, &PageTransactions::rafraichir);
            connect(m_contexte.donnees, &ServiceDonnees::donnees_reinitialisees,
                    m_page_categories, &PageCategories::rafraichir);
        }
        // Et la page des comptes ne bouge pas : seuls les soldes y sont, or aucune operation
        // ne change de compte ici. La ligne est volontairement absente, pas oubliee.

        // M5-U4/U6 (lot L8) : la page des budgets remplace la page provisoire de l'index 2.
        // Elle recoit les six services : les trois de son affichage (budgets, categories,
        // reglages) et les trois qui changent ses chiffres (operations, comptes, remise a
        // zero) — c'est l'etape U6 de la fiche M5, faite ici en une seule fois.
        m_page_budgets = new PageBudgets(m_contexte.budgets, m_contexte.categories,
                                         m_contexte.parametres, m_contexte.transactions,
                                         m_contexte.comptes, m_contexte.donnees,
                                         m_contexte.epargne);
        m_page_budgets->installer_recurrences(m_contexte.recurrences);
        // L9 (M5-U-2) : la page des reglages REMPLACE l'entree qui n'existait pas encore.
        // Jusqu'ici la barre laterale annoncait « Reglages » (index 4) alors que la pile ne
        // comptait que quatre pages : cliquer sur l'entree ne faisait rien du tout. C'est le
        // defaut M5-U-2 du registre, corrige ici.
        m_page_reglages = new PageReglages(m_contexte.parametres, m_contexte.budgets,
                                           m_contexte.donnees);

        // Une seule fois, dans l'ordre de la barre laterale. Une page, un index, aucun
        // decalage possible : la lecon du 02/12/2026 est maintenant tenue par la structure.
        m_pages->addWidget(m_page_comptes);      // 0
        m_pages->addWidget(m_page_transactions); // 1
        m_pages->addWidget(m_page_budgets);      // 2
        m_pages->addWidget(m_page_categories);   // 3
        m_pages->addWidget(m_page_reglages);     // 4
        // BO-8 (S9b) : la sixieme destination, AJOUTEE a la fin de la pile. Les cinq premieres
        // gardent leur numero : rien de ce qui les nomme ne change.
        m_page_tableau_de_bord = new PageTableauDeBord(m_contexte.budgets);
        m_page_tableau_de_bord->installer_analyses(m_contexte.transactions, m_contexte.categories);
        m_page_tableau_de_bord->installer_epargne(m_contexte.epargne);
        m_page_tableau_de_bord->installer_recurrences(m_contexte.recurrences);
        connect(m_page_tableau_de_bord, &PageTableauDeBord::rapport_mensuel_demande,
                this, &FenetrePrincipale::generer_rapport_mensuel);
        connect(m_page_tableau_de_bord, &PageTableauDeBord::jour_choisi, this,
                [this](const QDate &date) {
                    if (m_page_transactions) {
                        m_page_transactions->filtrer_sur_jour(date);
                        afficher_page(PagesFenetre::Transactions);
                    }
                });
        if (m_contexte.donnees) {
            connect(m_contexte.donnees, &ServiceDonnees::donnees_reinitialisees,
                    m_page_tableau_de_bord, &PageTableauDeBord::invalider_analyses);
        }
        m_pages->addWidget(m_page_tableau_de_bord); // 5

        // --- sprint 05 / 06 : les deux pages refondues ---------------------------
        // La page Reglages DIT ce que l'utilisateur veut ; la fenetre applique et enregistre.
        // Un seul chemin, comme pour l'interrupteur de l'en-tete (correctif 11).
        connect(m_page_reglages, &PageReglages::apparence_choisie, this,
                &FenetrePrincipale::choisir_apparence);
        // L'export CSV n'existe qu'une fois : la page demande, la fenetre execute sa propre
        // commande (celle du menu Fichier).
        connect(m_page_reglages, &PageReglages::export_demande, this,
                &FenetrePrincipale::exporter_transactions);
        connect(m_page_reglages, &PageReglages::import_demande, this,
                &FenetrePrincipale::importer_transactions_csv);
        connect(m_page_reglages, &PageReglages::restauration_demande, this,
                &FenetrePrincipale::restaurer_sauvegarde);
        // Ces deux informations appartiennent a la fenetre (RT-13) : la page ne fait que
        // les afficher.
        m_page_reglages->set_informations_base(m_contexte.chemin_base,
                                              m_contexte.version_schema);
        m_page_reglages->set_etat_systeme(m_detecteur_theme->disponible(),
                                          m_detecteur_theme->sombre());
        // Le tableau de bord ne navigue pas lui-meme : il demande, la fenetre conduit, et le
        // dock n'est pas touche (il suit deja afficher_page()).
        connect(m_page_tableau_de_bord, &PageTableauDeBord::aller_aux_comptes, this,
                [this]() { afficher_page(PagesFenetre::Comptes); });

        // BO-8 (S9b) : le tableau de bord se rafraichit sur les MEMES signaux que les
        // pastilles. Un chiffre qui date de l'operation precedente est un chiffre faux.
        //
        // CES TROIS CONNEXIONS ETAIENT ECRITES AVANT LA CREATION DE LA PAGE — donc avec un
        // pointeur nul : Qt refusait la connexion (« invalid null parameter ») et le tableau
        // de bord ne se rafraichissait plus jamais tout seul. Mesure du 09/12 : ajouter une
        // operation laissait les trois chiffres de la page a leur valeur precedente jusqu'au
        // redemarrage. Connecter APRES avoir construit, c'est la seule facon de ne pas se
        // tromper ; l'ordre est desormais celui du code, pas celui de l'habitude.
        if (m_contexte.transactions != nullptr) {
            connect(m_contexte.transactions, &ServiceTransaction::transactions_modifiees,
                    m_page_tableau_de_bord, &PageTableauDeBord::rafraichir);
        }
        if (m_contexte.budgets != nullptr) {
            connect(m_contexte.budgets, &ServiceBudget::budgets_modifies,
                    m_page_tableau_de_bord, &PageTableauDeBord::rafraichir);
        }
        if (m_contexte.donnees != nullptr) {
            connect(m_contexte.donnees, &ServiceDonnees::donnees_reinitialisees,
                    m_page_tableau_de_bord, &PageTableauDeBord::rafraichir);
        }
        if (m_contexte.restauration != nullptr) {
            connect(m_contexte.restauration, &ServiceRestauration::donnees_restaurees, this, [this]() {
                m_page_comptes->rafraichir();
                m_page_transactions->rafraichir();
                m_page_budgets->rafraichir_affichage();
                m_page_categories->rafraichir();
                m_page_tableau_de_bord->rafraichir();
                m_page_reglages->set_informations_base(m_contexte.chemin_base, 6);
                m_page_reglages->rafraichir_affichage();
                rafraichir_pastilles();
                actualiser_indicateur_demo();
                rafraichir_barre_etat();
            });
        }
        m_pages->setCurrentIndex(0);
    }
    rafraichir_barre_etat();
    // S9b : le produit s'ouvre sur le tableau de bord. C'est la demande de la fiche BO-8
    // (« ouvert au lancement ») : la premiere chose qu'on voit est l'etat de ses comptes, pas
    // une liste vide. Sans base ouverte, il n'y a rien a montrer : on reste alors sur la page
    // qui explique l'erreur (index 0, « Mes comptes »).
    afficher_page(est_base_ouverte ? PagesFenetre::TableauDeBord : PagesFenetre::Comptes);
    // Le démarrage est différé : fenêtres, pages et signaux sont déjà branchés avant toute écriture.
    if (est_base_ouverte && m_contexte.recurrences != nullptr)
        QTimer::singleShot(0, this, &FenetrePrincipale::generer_recurrences_dues);
    if (m_contexte.comptes) {
        connect(m_contexte.comptes, &ServiceCompte::comptes_modifies, this, &FenetrePrincipale::actualiser_indicateur_demo);
    }
    if (m_contexte.donnees) {
        connect(m_contexte.donnees, &ServiceDonnees::donnees_reinitialisees, this, &FenetrePrincipale::actualiser_indicateur_demo);
        // Le signal est émis depuis le dialogue avant sa fermeture : différer le basculement
        // pour couvrir aussi la réinitialisation lancée depuis Réglages.
        connect(m_contexte.donnees, &ServiceDonnees::donnees_reinitialisees, this, [this]() {
            // Une vraie réinitialisation invalide aussi l'état local de l'ancien accueil.
            // Recréer le dialogue évite qu'une propriété « exemple déjà chargé » de la session
            // précédente ne bloque le choix du nouveau profil.
            if (!m_accueil_integre.isNull()) {
                QWidget *ancien_accueil = m_accueil_integre.data();
                m_pages->removeWidget(ancien_accueil);
                m_accueil_integre.clear();
                ancien_accueil->deleteLater();
            }
            QTimer::singleShot(0, this, &FenetrePrincipale::demarrer_accueil);
        });
    }
    actualiser_indicateur_demo();
}

void FenetrePrincipale::construire_barre_navigation()
{
    // C11 : les cinq destinations, dans l'ordre de l'ecran. C'est le SEUL endroit ou la
    // correspondance « libelle -> index de page » est ecrite ; afficher_page() ne la relit
    // pas, et les cinq afficher_page(0..4) de l'application n'ont pas bouge.
    struct Destination
    {
        const char *texte;
        int page;
        Icones::Nom icone;
    };
    const Destination destinations[] = {
        // S9b : le tableau de bord est en TETE du dock — c'est l'ecran d'accueil, et c'est la
        // place qu'un utilisateur lui cherche. Son index de page reste 5 (voir PagesFenetre).
        { "Tableau de bord", PagesFenetre::TableauDeBord, Icones::Nom::TableauDeBord },
        { "Comptes", 0, Icones::Nom::Comptes },
        { "Transactions", 1, Icones::Nom::Transactions },
        { "Budgets", 2, Icones::Nom::Budgets },
        { "Catégories", 3, Icones::Nom::Categories },
        { "Réglages", 4, Icones::Nom::Reglages },
    };

    m_barre_navigation = new BarreNavigation(this);
    for (const Destination &destination : destinations) {
        // Un trait separe les quatre pages de travail des reglages : c'est la lecture de la
        // reference React Bits, ou la corbeille est separee des applications.
        if (destination.page == PagesFenetre::Reglages) {
            m_barre_navigation->ajouter_separateur();
        }
        m_barre_navigation->ajouter_destination(tr(destination.texte), destination.page,
                                                destination.icone);
    }

    // --- Le menu de chaque destination (clic droit, ou touche Menu du clavier) -------------
    // Ces gestes existent DEJA dans la barre de menu ; les reprendre ici ne cree aucun
    // comportement nouveau, cela evite de remonter a la barre de menu pour un clic droit.
    // Chaque geste commence par afficher sa page : « Nouveau budget » depuis Comptes ouvrirait
    // sinon le dialogue des comptes (les gestes s'appliquent a la page AFFICHEE).
    struct GesteMenu
    {
        int page;
        const char *texte;
        void (FenetrePrincipale::*methode)();
        bool separateur_avant;
    };
    const GesteMenu gestes[] = {
        { 0, QT_TR_NOOP("Nouveau compte"), &FenetrePrincipale::nouveau, false },
        { 0, QT_TR_NOOP("Supprimer le compte sélectionné"), &FenetrePrincipale::supprimer_selection, false },
        { 1, QT_TR_NOOP("Nouvelle opération"), &FenetrePrincipale::nouveau, false },
        { 1, QT_TR_NOOP("Supprimer l'opération sélectionnée"), &FenetrePrincipale::supprimer_selection, false },
        { 1, QT_TR_NOOP("Effacer les filtres"), &FenetrePrincipale::effacer_filtres, true },
        { 2, QT_TR_NOOP("Nouveau budget"), &FenetrePrincipale::nouveau, false },
        { 2, QT_TR_NOOP("Rafraîchir la page"), &FenetrePrincipale::rafraichir_page, true },
        { 3, QT_TR_NOOP("Nouvelle catégorie"), &FenetrePrincipale::nouveau, false },
        { 3, QT_TR_NOOP("Supprimer la catégorie sélectionnée"), &FenetrePrincipale::supprimer_selection, false },
        { 4, QT_TR_NOOP("Sauvegarder la base…"), &FenetrePrincipale::sauvegarder_base, false },
        { 4, QT_TR_NOOP("Réinitialiser les données…"), &FenetrePrincipale::reinitialiser_donnees, true },
    };
    for (const GesteMenu &geste : gestes) {
        const int page = geste.page;
        auto methode = geste.methode;
        m_barre_navigation->ajouter_action(
            page, tr(geste.texte),
            [this, page, methode]() {
                afficher_page(page);
                (this->*methode)();
            },
            geste.separateur_avant);
    }

    // La barre annonce, la fenetre decide : le composant ne connait aucune page.
    connect(m_barre_navigation, &BarreNavigation::destination_demandee, this,
            &FenetrePrincipale::afficher_page);

    // Les pastilles ne sont pas un ornement : elles disent « ton budget deborde ». Elles se
    // recalculent donc a chaque geste qui peut changer une depense — un budget cree ou
    // modifie, une operation ajoutee ou supprimee, un compte supprime (il emporte ses
    // operations), une remise a zero. Aucune minuterie, aucun sondage : des signaux.
    if (m_contexte.budgets != nullptr) {
        connect(m_contexte.budgets, &ServiceBudget::budgets_modifies, this,
                &FenetrePrincipale::rafraichir_pastilles);
    }
    if (m_contexte.transactions != nullptr) {
        connect(m_contexte.transactions, &ServiceTransaction::transactions_modifiees, this,
                &FenetrePrincipale::rafraichir_pastilles);
    }
    if (m_contexte.comptes != nullptr) {
        connect(m_contexte.comptes, &ServiceCompte::comptes_modifies, this,
                &FenetrePrincipale::rafraichir_pastilles);
    }
    if (m_contexte.donnees != nullptr) {
        connect(m_contexte.donnees, &ServiceDonnees::donnees_reinitialisees, this,
                &FenetrePrincipale::rafraichir_pastilles);
    }
    rafraichir_pastilles();
}

QWidget *FenetrePrincipale::construire_page_a_venir(const QString &titre,
                                                    const QString &explication)
{
    auto *page = new QWidget;
    auto *disposition = new QVBoxLayout(page);
    disposition->setContentsMargins(Jetons::Espace::xxl, Jetons::Espace::xxl,
                                    Jetons::Espace::xxl, Jetons::Espace::xxl);
    disposition->setSpacing(Jetons::Espace::m);

    auto *carte = new QFrame;
    carte->setObjectName(QStringLiteral("carte"));
    auto *interieur = new QVBoxLayout(carte);
    interieur->setContentsMargins(Jetons::Espace::xxl, Jetons::Espace::xxl,
                                  Jetons::Espace::xxl, Jetons::Espace::xxl);
    interieur->setSpacing(Jetons::Espace::s);

    auto *titre_label = new QLabel(titre);
    titre_label->setObjectName(QStringLiteral("titrePage"));

    auto *texte = new QLabel(explication);
    texte->setObjectName(QStringLiteral("sousTitrePage"));
    texte->setWordWrap(true);

    interieur->addWidget(titre_label);
    interieur->addWidget(texte);
    interieur->addStretch();

    disposition->addWidget(carte);
    return page;
}

void FenetrePrincipale::construire_interface()
{
    auto *centrale = new QWidget;
    centrale->setObjectName(QStringLiteral("zoneCentrale"));

    // S8a : plus de barre laterale. La fenetre empile, de haut en bas, la colonne de
    // contenu (en-tete + pages) puis la barre de navigation : la zone utile gagne les
    // 232 px que la barre laterale occupait.
    auto *disposition = new QVBoxLayout(centrale);
    disposition->setContentsMargins(0, 0, 0, 0);
    disposition->setSpacing(0);

    // Colonne de contenu : en-tete fixe + pages interchangeables.
    auto *colonne = new QWidget;
    auto *colonne_disposition = new QVBoxLayout(colonne);
    // Grille de 4 px (jeton) : plus aucune marge inventee dans l'ecran.
    // S8b : 24 px en haut et en bas suffisent ; 32 px en largeur, parce que le texte se lit
    // mal colle au bord. La hauteur gagnee va aux pages, donc au tableau des operations.
    colonne_disposition->setContentsMargins(Jetons::Espace::xxl, Jetons::Espace::m,
                                            Jetons::Espace::xxl, Jetons::Espace::m);
    colonne_disposition->setSpacing(Jetons::Espace::m);

    // L'en-tete de page : le titre, le sous-titre, rien d'autre. S8b a retire la ligne de
    // marque « Ca$hfl00d · gestion de budget » qui occupait 33 px en haut de CHAQUE page :
    // elle repetait le titre de la fenetre et la barre d'etat, et le tableau des operations
    // n'avait plus qu'une ligne visible a 720 px. Une information, un endroit.
    m_titre_page = new QLabel(tr("Mes comptes"));
    m_titre_page->setObjectName(QStringLiteral("titrePage"));
    m_sous_titre_page = new QLabel(tr("Suivez le solde de chacun de vos comptes."));
    m_sous_titre_page->setObjectName(QStringLiteral("sousTitrePage"));

    // Correctif 11 (10/12) : la bascule de theme quitte le menu pour l'en-tete. Stane :
    // « on ne peut pas demander a un utilisateur d'aller cliquer sur le menu Affichage ».
    // L'interrupteur est donc en haut a DROITE, a hauteur du titre, visible des l'ouverture
    // dans les deux modes : pastille a gauche et piste bleu nuit en sombre, pastille a
    // droite, piste cyan et soleil en clair. Le menu Affichage garde son entree (et
    // Ctrl+Maj+T) : deux acces, un seul comportement.
    auto *titres = new QVBoxLayout;
    titres->setContentsMargins(0, 0, 0, 0);
    titres->setSpacing(Jetons::Espace::xs);
    titres->addWidget(m_titre_page);
    titres->addWidget(m_sous_titre_page);

    m_interrupteur_theme = new InterrupteurTheme;
    m_interrupteur_theme->setObjectName(QStringLiteral("interrupteurTheme"));
    m_interrupteur_theme->set_sombre(Theme::mode_courant() == Theme::Mode::Sombre);
    connect(m_interrupteur_theme, &InterrupteurTheme::mode_demande, this,
            &FenetrePrincipale::basculer_theme_depuis_interrupteur);

    auto *entete = new QHBoxLayout;
    entete->setContentsMargins(0, 0, 0, 0);
    entete->setSpacing(Jetons::Espace::l);
    entete->addLayout(titres, 1);   // le titre prend la place, l'interrupteur se tient a droite
    entete->addWidget(m_interrupteur_theme, 0, Qt::AlignRight | Qt::AlignVCenter);
    colonne_disposition->addLayout(entete);

    m_pages = new QStackedWidget;

    // Sprint 05 : le detecteur de theme systeme vit aussi longtemps que la fenetre. Il est
    // cree ici, avant les pages, pour que la page Reglages puisse afficher son etat des sa
    // construction (et non deux secondes plus tard, au premier passage du minuteur).
    m_detecteur_theme = new DetecteurThemeSysteme(this);
    connect(m_detecteur_theme, &DetecteurThemeSysteme::mode_systeme_change, this,
            &FenetrePrincipale::suivre_le_systeme);

    if (!m_contexte.est_base_ouverte) {
        // La base n'a pas pu s'ouvrir : on le dit a l'ecran, on ne laisse pas une fenetre vide.
        m_pages->addWidget(construire_page_a_venir(
            tr("La base de données n'a pas pu être ouverte"),
            tr("Chemin essayé : %1\n\n%2\n\nVérifiez que le dossier existe et qu'il est "
               "accessible en écriture, puis relancez l'application.")
                .arg(m_contexte.chemin_base, m_contexte.message_ouverture)));
    }
    // L9 : quand la base est ouverte, la pile reste VIDE ici. Les cinq vraies pages sont
    // ajoutees a la suite, dans l'ordre de la barre laterale. Plus aucune page « Module a
    // venir » ne traine dans le produit (le seul utilisateur de construire_page_a_venir()
    // restant est ce message d'erreur, qui n'est pas une page de module).

    colonne_disposition->addWidget(m_pages, 1);

    // ------------------------------------------------------------------
    // Sprint 07 (N-6) : la pile de notifications.
    // Elle est posee DANS la zone des pages, pas dans la fenetre : le dock de navigation et
    // la barre d'etat sont en dessous dans la meme colonne, donc la pile ne peut
    // structurellement pas les recouvrir, meme a 960 x 600 (critere de sortie).
    // ------------------------------------------------------------------
    m_pile_toasts = new PileToasts(m_pages);
    if (m_page_transactions != nullptr) {
        m_page_transactions->installer_notifications(m_pile_toasts);
    }
    if (m_contexte.transactions != nullptr) {
        // Les alertes de budget se calculent APRES l'enregistrement, et seulement pour une
        // VRAIE nouvelle operation : restaurer une suppression n'est pas une depense.
        connect(m_contexte.transactions, &ServiceTransaction::transaction_ajoutee, this,
                &FenetrePrincipale::signaler_alertes_budget);
    }

    disposition->addWidget(colonne, 1);

    // La navigation ferme la fenetre, en bas : c'est elle qui donne toute sa largeur a la
    // zone de contenu (critere de sortie de S8a).
    construire_barre_navigation();
    disposition->addWidget(m_barre_navigation);

    setCentralWidget(centrale);

    m_etiquette_etat = new QLabel;
    // Sprint 04 : un nom d'objet, pour que la recette et les tests puissent demander
    // « ce texte tient-il ? » sans chercher un QLabel au hasard dans la barre d'etat.
    // Nommee « etiquette_base » et non « etiquette_etat » : la page Reglages a DEJA un
    // enfant de ce nom-la (son propre retour d'enregistrement), et deux widgets du meme nom
    // dans une meme fenetre font que findChild() rend l'un ou l'autre -- mesure du 10/12,
    // le test de la barre d'etat lisait le message de la page Reglages.
    m_etiquette_etat->setObjectName(QStringLiteral("etiquette_base"));
    statusBar()->addPermanentWidget(m_etiquette_etat);
}

void FenetrePrincipale::rafraichir_pastilles()
{
    if (m_barre_navigation == nullptr || m_contexte.budgets == nullptr) {
        return;
    }
    // Le seuil d'approche est une decision de produit, pas un hasard : a 80 % du plafond, il
    // reste un cinquieme du budget, c'est le moment ou l'on peut encore corriger le mois.
    // (Le depassement, lui, est deja calcule par le modele : ProgressionBudget::est_depasse.)
    const int seuil_approche = 80;

    int depasses = 0;
    int approches = 0;
    for (const ProgressionBudget &progression : m_contexte.budgets->progressions(QDate::currentDate())) {
        if (progression.est_depasse()) {
            ++depasses;
        } else if (progression.pourcentage() >= seuil_approche) {
            ++approches;
        }
    }

    if (depasses > 0) {
        // Ce qui est depasse passe AVANT ce qui approche : le chiffre dit combien, et il est
        // rouge. C'est la pastille « 3 » de la reference.
        m_barre_navigation->set_pastille(PagesFenetre::Budgets, QString::number(depasses));
    } else if (approches > 0) {
        // Rien n'est depasse, mais quelque chose approche : un point, sans chiffre. On attire
        // l'oeil sans dramatiser.
        m_barre_navigation->set_pastille(PagesFenetre::Budgets, QString(), true);
    } else {
        m_barre_navigation->set_pastille(PagesFenetre::Budgets, QString());
    }
}

void FenetrePrincipale::afficher_page(int index)
{
    if (m_accueil_integre || index < 0 || index >= m_pages->count()) {
        return;
    }

    const bool ouverture_transactions = index == static_cast<int>(PagesFenetre::Transactions)
        && m_pages->currentIndex() != index;
    m_pages->setCurrentIndex(index);
    if (ouverture_transactions && m_contexte.recurrences != nullptr)
        QTimer::singleShot(0, this, &FenetrePrincipale::generer_recurrences_dues);

    // Critere 8 (correctif du 05/12) : la chaine de tabulation suit l'ordre VISUEL de la page
    // affichee. Fait ici, en un seul endroit, plutot que page par page : une page ajoutee plus
    // tard en herite sans rien ecrire. Mesure avant correctif : la page Transactions envoyait le
    // focus sur « Reinitialiser » en dernier alors qu'il est en haut a droite, et les pages
    // Budgets et Categories ne laissaient jamais atteindre leurs boutons au clavier.
    if (m_pages->currentWidget() != nullptr) {
        if (QLayout *disposition = m_pages->currentWidget()->layout()) {
            disposition->activate();
        }
        Composants::declarer_ordre_tabulation(m_pages->currentWidget());
    }

    // La barre du bas suit la pile : une seule source de verite, et aucun etat coche qui
    // survive a un changement de page.
    if (m_barre_navigation != nullptr) {
        m_barre_navigation->set_page_courante(index);
    }

    // L'en-tete suit la page : un seul titre pour l'ecran, pas un titre par page.
    static const char *const titres[] = {
        QT_TR_NOOP("Mes comptes"), QT_TR_NOOP("Transactions"), QT_TR_NOOP("Budgets"),
        QT_TR_NOOP("Catégories"), QT_TR_NOOP("Réglages"),
        QT_TR_NOOP("Tableau de bord")
    };
    static const char *const sous_titres[] = {
        QT_TR_NOOP("Suivez le solde de chacun de vos comptes."),
        QT_TR_NOOP("Retrouvez, filtrez et recherchez vos opérations."),
        QT_TR_NOOP("Fixez un plafond par catégorie et suivez sa progression."),
        QT_TR_NOOP("Organisez vos dépenses et vos revenus."),
        QT_TR_NOOP("Adaptez le logiciel à votre façon de compter."),
        QT_TR_NOOP("Vos chiffres du mois en un coup d'œil."),
    };

    // Le tableau de bord est le SIXIEME titre, alors qu'il est la PREMIERE destination du dock :
    // ce sont deux ordres differents, et c'est voulu (voir PagesFenetre).
    if (index >= 0 && index <= static_cast<int>(PagesFenetre::TableauDeBord)) {
        m_titre_page->setText(tr(titres[index]));
        m_sous_titre_page->setText(tr(sous_titres[index]));
    }
}

void FenetrePrincipale::generer_recurrences_dues()
{
    ServiceRecurrence *service = m_contexte.recurrences;
    if (service == nullptr || !m_contexte.est_base_ouverte) return;
    const int dues = service->compter_dues(QDate::currentDate());
    if (dues <= 0) return;
    bool confirme = false;
    if (dues > 3) {
        confirme = QMessageBox::question(this, tr("Rattrapage des échéances"),
            tr("%1 échéances sont en attente. Les générer toutes en une fois ?").arg(dues),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
        if (!confirme) return;
    }
    const Resultat resultat = service->generer_echeances(QDate::currentDate(), confirme);
    if (!resultat.est_succes()) {
        if (m_pile_toasts) m_pile_toasts->notifier(resultat.message(), Toast::Type::erreur);
        return;
    }
    if (resultat.id_cree() > 0 && m_pile_toasts) {
        m_pile_toasts->notifier(tr("%1 échéance(s) enregistrée(s).").arg(resultat.id_cree()),
                                Toast::Type::succes);
    }
}

void FenetrePrincipale::rafraichir_barre_etat()
{
    if (!m_etiquette_etat) {
        return;
    }

    if (!m_contexte.est_base_ouverte) {
        m_etat_texte = tr("Base indisponible — %1").arg(m_contexte.chemin_base);
        appliquer_texte_etat();
        return;
    }

    const int comptes = m_contexte.comptes ? m_contexte.comptes->lister().size() : 0;
    m_etat_texte = tr("Base : %1  ·  schéma v%2  ·  %3 compte(s)")
                       .arg(QDir::toNativeSeparators(m_contexte.chemin_base))
                       .arg(m_contexte.version_schema)
                       .arg(comptes);
    appliquer_texte_etat();
}

void FenetrePrincipale::appliquer_texte_etat()
{
    if (m_etiquette_etat == nullptr) {
        return;
    }

    // Sprint 04 : mesure du 10/12 -- avec un chemin de base long (« .../Documents/CashFlood/
    // donnees/ma_base_cashflood.db "), le texte depassait la largeur de la fenetre en
    // 960 x 600 et Qt le coupait net au bord : « ... schema v » et le nombre de comptes
    // disparaissait. Une etiquette ne coupe pas toute seule, elle rogne. On coupe donc
    // nous-memes, au milieu, avec des points de suspension, et le texte entier part dans
    // l'infobulle.
    const int reservee = 220;   // place laissee aux messages temporaires (showMessage)
    const int largeur = qMax(160, statusBar()->width() - reservee);
    m_etiquette_etat->setText(
        m_etiquette_etat->fontMetrics().elidedText(m_etat_texte, Qt::ElideMiddle, largeur));
    m_etiquette_etat->setToolTip(m_etat_texte);
}

void FenetrePrincipale::resizeEvent(QResizeEvent *evenement)
{
    QMainWindow::resizeEvent(evenement);
    appliquer_texte_etat();
}

// ------------------------------------------------------------------------------------------
// Menu, clavier et geometrie (chantier M8-U, lots U-5 et U-6)
// ------------------------------------------------------------------------------------------
void FenetrePrincipale::construire_menu()
{
    m_actions = Menu::construire(this);
    connect(m_actions.commandes, &QAction::triggered, this, &FenetrePrincipale::ouvrir_palette_commandes);

    // Chaque action est reliee a UN slot de la fenetre. Les quatre premiers transmettent a la
    // page affichee : c'est elle qui sait ce que « nouveau » ou « supprimer » veulent dire.
    connect(m_actions.nouveau, &QAction::triggered, this, &FenetrePrincipale::nouveau);
    connect(m_actions.supprimer, &QAction::triggered, this,
            &FenetrePrincipale::supprimer_selection);
    connect(m_actions.rafraichir, &QAction::triggered, this, &FenetrePrincipale::rafraichir_page);
    connect(m_actions.effacer_filtres, &QAction::triggered, this,
            &FenetrePrincipale::effacer_filtres);
    connect(m_actions.sauvegarder, &QAction::triggered, this,
            &FenetrePrincipale::sauvegarder_base);
    connect(m_actions.exporter, &QAction::triggered, this,
            &FenetrePrincipale::exporter_transactions);
    connect(m_actions.importer_csv, &QAction::triggered, this,
            &FenetrePrincipale::importer_transactions_csv);
    connect(m_actions.rapport_mensuel, &QAction::triggered, this,
            &FenetrePrincipale::generer_rapport_mensuel);
    connect(m_actions.reinitialiser, &QAction::triggered, this,
            &FenetrePrincipale::reinitialiser_donnees);
    connect(m_actions.quitter, &QAction::triggered, this, &FenetrePrincipale::close);
    connect(m_actions.a_propos, &QAction::triggered, this, &FenetrePrincipale::a_propos);
    connect(m_actions.charger_exemple, &QAction::triggered, this, &FenetrePrincipale::charger_exemple_menu);
    m_actions.charger_exemple->setEnabled(m_contexte.est_base_ouverte && m_contexte.demo);
    // BO-4 : `triggered` et non `toggled` — `setChecked()` (appele par rafraichir_action_theme)
    // emet `toggled`, et le brancher la-dessus ferait une boucle. `triggered` ne part que
    // d'un vrai geste : le menu, le raccourci, ou action->trigger().
    connect(m_actions.theme_sombre, &QAction::triggered, this, &FenetrePrincipale::basculer_theme);
    // Le signal du socle, avec un objet de contexte : si la fenetre meurt, la connexion tombe.
    connect(Theme::notificateur(), &NotificateurTheme::theme_change, this,
            &FenetrePrincipale::rafraichir_action_theme);
    rafraichir_action_theme();

    // Sans base ouverte, les actions qui ecrivent n'ont pas de sens : on les desactive au lieu
    // de les laisser echouer en silence (meme regle que les boutons des pages).
    const bool base_disponible = m_contexte.donnees != nullptr;
    m_actions.nouveau->setEnabled(base_disponible);
    m_actions.supprimer->setEnabled(base_disponible);
    m_actions.rafraichir->setEnabled(base_disponible);
    m_actions.effacer_filtres->setEnabled(base_disponible);
    m_actions.sauvegarder->setEnabled(base_disponible);
    // L'export depend de la base, pas de la page : construire_menu() s'execute AVANT la
    // creation des pages, et tester m_page_transactions ici desactivait l'action pour toujours
    // (mesure du 07/12 : le menu Fichier > Exporter restait grise). Le slot verifie lui-meme
    // que la page existe ; l'action, elle, obeit a la seule condition qui la concerne.
    if (m_actions.exporter != nullptr) {
        m_actions.exporter->setEnabled(base_disponible);
    }
    if (m_actions.importer_csv != nullptr) {
        m_actions.importer_csv->setEnabled(base_disponible);
    }
    if (m_actions.rapport_mensuel != nullptr) {
        m_actions.rapport_mensuel->setEnabled(base_disponible && m_contexte.rapport != nullptr);
    }
    m_actions.reinitialiser->setEnabled(base_disponible);
}

void FenetrePrincipale::transmettre_a_la_page(const char *methode) const
{
    QWidget *page = m_pages ? m_pages->currentWidget() : nullptr;
    if (page == nullptr) {
        return;
    }

    // Le contrat est declare par chaque page (quatre slots publics, meme nom partout) : on
    // verifie qu'il est la avant d'appeler, pour qu'une page ajoutee plus tard sans le contrat
    // ne fasse pas echouer le clavier — elle l'ignore simplement.
    if (page->metaObject()->indexOfMethod(QByteArray(methode) + "()") >= 0) {
        QMetaObject::invokeMethod(page, methode);
    }
}

void FenetrePrincipale::nouveau()
{
    transmettre_a_la_page("action_principale");
}

void FenetrePrincipale::supprimer_selection()
{
    transmettre_a_la_page("supprimer_ligne");
}

void FenetrePrincipale::rafraichir_page()
{
    transmettre_a_la_page("rafraichir_affichage");
}

void FenetrePrincipale::effacer_filtres()
{
    transmettre_a_la_page("effacer_filtres");
}

void FenetrePrincipale::exporter_transactions()
{
    if (m_page_transactions == nullptr) {
        return;
    }

    // BO-2 (S10) : ce que l'utilisateur VOIT part dans le fichier (filtres et tri compris).
    const QList<Transaction> operations = m_page_transactions->transactions_affichees();
    if (operations.isEmpty()) {
        Composants::informer(this, tr("Rien à exporter"),
                             tr("Il n'y a aucune opération affichée : retirez les filtres, "
                                "puis réessayez."));
        return;
    }

    // Les noms, pas les identifiants : un CSV qui dirait « 3 » au lieu de « Alimentation »
    // obligerait l'utilisateur a faire la correspondance a la main.
    QHash<int, QString> comptes;
    if (m_contexte.comptes != nullptr) {
        const QList<Compte> tous = m_contexte.comptes->lister();
        for (const Compte &compte : tous) {
            comptes.insert(compte.id, compte.nom);
        }
    }
    QHash<int, QString> categories;
    if (m_contexte.categories != nullptr) {
        const QList<Categorie> toutes = m_contexte.categories->lister();
        for (const Categorie &categorie : toutes) {
            categories.insert(categorie.id, categorie.nom);
        }
    }

    // Le selecteur Qt, non natif : meme choix que la sauvegarde de la base (R-09), donc le
    // meme comportement sur tous les postes et une recette qui peut le piloter.
    QString dossier = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (!QDir(dossier).exists()) {
        dossier = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    }
    if (!QDir(dossier).exists()) {
        dossier = QDir::currentPath();
    }
    QFileDialog dialogue(this, tr("Exporter les opérations"), dossier,
                         tr("Fichier CSV (*.csv)"));
    dialogue.setOption(QFileDialog::DontUseNativeDialog, true);
    dialogue.setAcceptMode(QFileDialog::AcceptSave);
    dialogue.setFileMode(QFileDialog::AnyFile);
    dialogue.setDefaultSuffix(QStringLiteral("csv"));
    dialogue.setDirectory(dossier);
    dialogue.selectFile(tr("operations_%1.csv").arg(QDate::currentDate().toString(Qt::ISODate)));
    if (dialogue.exec() != QDialog::Accepted) {
        return; // annulation : aucun message, ce n'est pas une erreur
    }
    const QStringList choisis = dialogue.selectedFiles();
    if (choisis.isEmpty()) {
        return;
    }

    const Resultat resultat = ExportCsv::ecrire(operations, choisis.first(), comptes, categories);
    if (resultat.est_succes()) {
        // Le nombre de lignes ecrites, dans la barre d'etat : la preuve, tout de suite, que
        // l'export a bien pris ce qui etait a l'ecran (et non la base entiere).
        statusBar()->showMessage(
            tr("%1 opération(s) exportée(s) vers %2")
                .arg(resultat.id_cree())
                .arg(QFileInfo(choisis.first()).fileName()),
            6000);
    } else {
        Composants::informer(this, tr("Export impossible"), resultat.message());
    }
}

void FenetrePrincipale::importer_transactions_csv()
{
    if (!m_contexte.est_base_ouverte || m_contexte.transactions == nullptr) {
        return;
    }
    DialogueImportCsv::executer(m_contexte, this);
}

void FenetrePrincipale::generer_rapport_mensuel()
{
    if (!m_contexte.rapport || !m_contexte.budgets) return;
    DialogueRapport dialogue(m_contexte.budgets, this);
    if (dialogue.exec() != QDialog::Accepted) return;

    const QDate reference = dialogue.date_reference();
    DonneesRapport donnees;
    QString erreur;
    if (!m_contexte.rapport->construire(reference, &donnees, &erreur)) {
        QMessageBox::warning(this, tr("Rapport indisponible"), erreur);
        return;
    }

    const QImage graphique = Graphiques::capturer_categories(
        m_contexte.budgets, reference, QSize(1200, 600));
    QString dossier = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (dossier.isEmpty()) dossier = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    const QString nom = QStringLiteral("rapport_CashFlood_%1.%2")
        .arg(donnees.periode.debut().toString(QStringLiteral("yyyy-MM")),
             GenerateurPdf::extension());
    QString chemin = QFileDialog::getSaveFileName(
        this, tr("Enregistrer le rapport (%1)").arg(GenerateurPdf::type_sortie()),
        QDir(dossier).filePath(nom), GenerateurPdf::filtre_fichier());
    if (chemin.isEmpty()) return;

    QFileInfo selection(chemin);
    if (selection.suffix().compare(GenerateurPdf::extension(), Qt::CaseInsensitive) != 0) {
        chemin = selection.dir().filePath(selection.completeBaseName() + QLatin1Char('.')
                                          + GenerateurPdf::extension());
    }
    if (QFileInfo::exists(chemin)
        && QMessageBox::question(this, tr("Remplacer le fichier ?"),
            tr("Le fichier existe déjà :\n%1\n\nLe remplacer ?").arg(chemin),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    if (!GenerateurPdf::generer(donnees, graphique, chemin, &erreur)) {
        QMessageBox::warning(this, tr("Génération impossible"), erreur);
        return;
    }

    const QMessageBox::StandardButton ouvrir = QMessageBox::question(
        this, tr("Rapport créé"),
        tr("Le rapport %1 a été créé.\n\nVoulez-vous l’ouvrir maintenant ?").arg(chemin),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
    if (ouvrir == QMessageBox::Yes && !QDesktopServices::openUrl(QUrl::fromLocalFile(chemin)))
        QMessageBox::information(this, tr("Ouverture impossible"),
            tr("Le fichier a bien été créé, mais aucun lecteur compatible n’a pu l’ouvrir."));
}

void FenetrePrincipale::restaurer_sauvegarde()
{
    if (!m_contexte.est_base_ouverte || m_contexte.restauration == nullptr) {
        return;
    }
    DialogueRestauration::executer(m_contexte.restauration, this);
}

void FenetrePrincipale::sauvegarder_base()
{
    if (m_contexte.donnees == nullptr) {
        return;
    }
    // Les memes deux fonctions que la page Reglages : un seul endroit connait le filtre de
    // fichiers et le dossier de depart (SauvegardeBase, fiche M7 etape U3).
    // Sprint 07 : la sauvegarde garde sa boite de confirmation. Un toast EN PLUS aurait
    // annonce deux fois le meme geste (constat ecrit dans le bilan du sprint) ; c'est la
    // reinitialisation, qui n'avait qu'un message de barre d'etat, qui recoit un toast.
    SauvegardeBase::sauvegarder_avec_dialogue(m_contexte.donnees, this);
}

void FenetrePrincipale::reinitialiser_donnees()
{
    if (m_contexte.donnees == nullptr) {
        return;
    }

    DialogueReinitialisation dialogue(m_contexte.donnees, this);
    if (dialogue.exec() != QDialog::Accepted) {
        return;
    }

    // Les pages se rechargent par le signal donnees_reinitialisees() (RT-17) ; la barre d'etat,
    // elle, se contente de dire ce qui vient de se passer.
    statusBar()->showMessage(tr("Vos données ont été effacées."), 4000);
    if (m_contexte.budgets != nullptr) {
        // Les alertes de 80 % deja emises appartenaient aux donnees effacees.
        m_contexte.budgets->oublier_alertes();
    }
    notifier(tr("Données effacées"), Toast::Type::succes);
    // La préférence a déjà été réinitialisée atomiquement dans vider_donnees().
    demarrer_accueil();
}

void FenetrePrincipale::notifier(const QString &texte, Toast::Type type, const QString &action,
                                 int duree_en_ms)
{
    if (m_pile_toasts == nullptr) {
        return;   // fenetre construite sans interface (tests) : rien a afficher
    }
    m_pile_toasts->notifier(texte, type, action, duree_en_ms);
}

void FenetrePrincipale::signaler_alertes_budget(const Transaction &transaction)
{
    if (m_contexte.budgets == nullptr || m_pile_toasts == nullptr) {
        return;
    }

    const QList<AlerteBudget> alertes = m_contexte.budgets->alertes_de_depense(
        transaction.type, transaction.categorie_id, transaction.montant,
        transaction.date_operation);

    // Un toast par budget franchi : trois visibles au plus, les autres attendent leur tour
    // (c'est la pile qui le decide, pas cette fonction).
    for (const AlerteBudget &alerte : alertes) {
        const QString message =
            alerte.est_depassement()
                ? tr("%1 — plafond dépassé de %2").arg(alerte.nom,
                                                       formater_montant(alerte.depassement))
                : tr("%1 — %2 % du plafond").arg(alerte.nom).arg(alerte.pourcentage);
        notifier(message, Toast::Type::avertissement);
    }
}

void FenetrePrincipale::basculer_theme(bool sombre)
{
    Theme::appliquer(sombre ? Theme::Mode::Sombre : Theme::Mode::Clair);

    // Persistance (BO-4) : le choix survit a la fermeture. Le service est le seul a connaitre
    // la table `parametres` (RT-13) ; sans base ouverte, le theme s'applique quand meme pour
    // la session — on ne refuse pas un changement d'affichage parce que la base est absente.
    //
    // Sprint 05 : un geste EXPLICITE de l'utilisateur (interrupteur de l'en-tete, menu,
    // raccourci) est une preference EXPLICITE. Il enregistre donc clair ou sombre, et cesse
    // de suivre le systeme — c'est ce que l'utilisateur vient de demander. La preference
    // « Suivre le systeme » ne se pose que dans la page Reglages.
    if (m_contexte.parametres != nullptr) {
        m_contexte.parametres->definir_preference_theme(
            sombre ? ServiceParametres::PreferenceTheme::Sombre
                   : ServiceParametres::PreferenceTheme::Clair);
    }
}

void FenetrePrincipale::basculer_theme_depuis_interrupteur(bool sombre)
{
    // Meme chemin que le menu : basculer_theme() applique ET enregistre. L'interrupteur a
    // deja anime son cote ; il ne reste rien a lui dire ici.
    basculer_theme(sombre);
}

void FenetrePrincipale::choisir_apparence(Apparence apparence)
{
    if (m_contexte.parametres == nullptr) {
        return;
    }

    // La traduction widget -> metier se fait ICI, et nulle part ailleurs : la page ne
    // connait pas ServiceParametres (RT-13).
    ServiceParametres::PreferenceTheme preference = ServiceParametres::PreferenceTheme::Clair;
    switch (apparence) {
    case Apparence::Systeme: preference = ServiceParametres::PreferenceTheme::Systeme; break;
    case Apparence::Sombre:  preference = ServiceParametres::PreferenceTheme::Sombre;  break;
    case Apparence::Clair:
    default:                 preference = ServiceParametres::PreferenceTheme::Clair;   break;
    }

    // On applique AVANT d'enregistrer : un clic doit se voir tout de suite, meme si la base
    // refuse l'ecriture (meme regle que basculer_theme()).
    bool sombre = (preference == ServiceParametres::PreferenceTheme::Sombre);
    if (preference == ServiceParametres::PreferenceTheme::Systeme) {
        sombre = m_detecteur_theme != nullptr && m_detecteur_theme->sombre();
    }
    Theme::appliquer(sombre ? Theme::Mode::Sombre : Theme::Mode::Clair);

    const Resultat resultat = m_contexte.parametres->definir_preference_theme(preference);
    if (!resultat.est_succes()) {
        // On le dit dans la barre d'etat : une preference qui ne serait pas conservee doit
        // s'annoncer, sinon l'utilisateur la retrouve fausse au prochain demarrage.
        statusBar()->showMessage(resultat.message(), 5000);
    }

    // La page recalcule son etat par parametres_modifies() ; on force en plus l'etat du
    // systeme, qui ne depend pas de la base.
    if (m_page_reglages != nullptr && m_detecteur_theme != nullptr) {
        m_page_reglages->set_etat_systeme(m_detecteur_theme->disponible(),
                                          m_detecteur_theme->sombre());
    }
}

void FenetrePrincipale::suivre_le_systeme(bool sombre)
{
    // Le systeme a change de camp. On n'applique que si la PREFERENCE est « suivre le
    // systeme » : sinon on ecraserait un choix explicite de l'utilisateur, ce qui serait le
    // comble pour un reglage d'apparence.
    if (m_contexte.parametres == nullptr) {
        return;
    }
    if (m_contexte.parametres->preference_theme()
        != ServiceParametres::PreferenceTheme::Systeme) {
        if (m_page_reglages != nullptr && m_detecteur_theme != nullptr) {
            m_page_reglages->set_etat_systeme(m_detecteur_theme->disponible(), sombre);
        }
        return;
    }

    Theme::appliquer(sombre ? Theme::Mode::Sombre : Theme::Mode::Clair);

    // Le mode APPLIQUE suit, pour qui ne lit que mode_affichage() (une version precedente,
    // un dump de la base). La PREFERENCE, elle, reste « systeme ».
    m_contexte.parametres->definir_mode_affichage(
        sombre ? ServiceParametres::MODE_SOMBRE : ServiceParametres::MODE_CLAIR);

    if (m_page_reglages != nullptr && m_detecteur_theme != nullptr) {
        m_page_reglages->set_etat_systeme(m_detecteur_theme->disponible(), sombre);
    }
}

void FenetrePrincipale::rafraichir_action_theme()
{
    if (m_actions.theme_sombre == nullptr) {
        return;
    }
    const bool sombre = (Theme::mode_courant() == Theme::Mode::Sombre);
    // Correctif 11 : l'interrupteur de l'en-tete dit le meme etat. set_sombre() ne fait rien
    // s'il le dit deja — sans quoi le theme applique par l'interrupteur lui-meme reviendrait
    // ici couper son animation au premier millieme de seconde.
    if (m_interrupteur_theme != nullptr) {
        m_interrupteur_theme->set_sombre(sombre);
    }
    // setChecked emet `toggled`, jamais `triggered` : pas de boucle avec le slot ci-dessus.
    m_actions.theme_sombre->setChecked(sombre);
    // L'icone dit l'etat COURANT : soleil quand on est en clair, lune quand on est en sombre.
    const Icones::Nom icone = sombre ? Icones::Nom::Lune : Icones::Nom::Soleil;
    m_actions.theme_sombre->setIcon(Icones::deux_etats(icone, 16, Theme::textePrincipal(),
                                                       Theme::textePrincipal()));
}

void FenetrePrincipale::a_propos()
{
    Composants::informer(
        this, tr("À propos de Ca$hfl00d"),
        tr("Ca$hfl00d — gestion de finances personnelles\n"
           "Groupe 16 — IFRI/UAC — version 0.7 (MVP)\n\n"
           "Qt %1").arg(QStringLiteral(QT_VERSION_STR)));
}

void FenetrePrincipale::restaurer_geometrie()
{
    QSettings reglages;
    const QByteArray geometrie = reglages.value(QStringLiteral("fenetre/geometrie")).toByteArray();

    // restoreGeometry() remet la taille ET la position, et se protege lui-meme d'un ecran qui
    // n'existe plus (la fenetre n'est alors jamais placee hors de l'ecran courant).
    if (!geometrie.isEmpty() && restoreGeometry(geometrie)) {
        return;
    }

    resize(1100, 700);
}

void FenetrePrincipale::showEvent(QShowEvent *evenement)
{
    QMainWindow::showEvent(evenement);

    // Une seule fois : les positions des widgets ne changent plus apres la mise en page initiale.
    static bool deja = false;
    if (deja || m_pages == nullptr || m_pages->currentWidget() == nullptr) {
        return;
    }
    deja = true;

    if (QLayout *disposition = m_pages->currentWidget()->layout()) {
        disposition->activate();
    }
    Composants::declarer_ordre_tabulation(m_pages->currentWidget());
}

void FenetrePrincipale::closeEvent(QCloseEvent *evenement)
{
    QSettings reglages;
    reglages.setValue(QStringLiteral("fenetre/geometrie"), saveGeometry());
    QMainWindow::closeEvent(evenement);
}

// L'accueil est un état de la pile centrale existante.
void FenetrePrincipale::demarrer_accueil()
{
    if (m_accueil_integre || !m_pages || !m_contexte.est_base_ouverte || !m_contexte.parametres
        || !m_contexte.comptes || !m_contexte.demo || m_contexte.parametres->premier_lancement_fait()
        || m_contexte.demo->contient_donnees_financieres() || metadonnees_personnelles(m_contexte)) return;
    DialogueAccueil *accueil = new DialogueAccueil(m_contexte.parametres, m_pages);
    accueil->setWindowFlags(Qt::Widget);
    accueil->setModal(false);
    m_accueil_integre=accueil;
    m_pages->addWidget(accueil);
    m_pages->setCurrentWidget(accueil);
    if (m_barre_navigation) m_barre_navigation->setVisible(false);
    menuBar()->setEnabled(false);
    m_titre_page->setText(tr("Bienvenue dans Cash Flood"));
    m_sous_titre_page->setText(tr("Choisissez comment commencer."));
    connect(accueil, &QDialog::finished, this, [this,accueil](int parcours) {
        const bool exemple_deja_charge=accueil->property("exempleChargePourAccueil").toBool();
        if (exemple_deja_charge && parcours != DialogueAccueil::Exemple) {
            Composants::informer(this,tr("Premier lancement"),tr("L'exemple a déjà été chargé. Terminez son initialisation sans le charger à nouveau."));
            accueil->show(); m_pages->setCurrentWidget(accueil); return;
        }
        if (parcours == DialogueAccueil::Exemple && !exemple_deja_charge) {
            if (!charger_exemple(accueil->profil(), accueil->jour())) {
                accueil->show(); m_pages->setCurrentWidget(accueil); return;
            }
            // Un échec d'écriture des réglages ne doit jamais ajouter deux fois l'exemple.
            accueil->setProperty("exempleChargePourAccueil",true);
        }
        const Resultat jour=m_contexte.parametres->definir_jour_debut_mois(accueil->jour());
        if (!jour.est_succes()) {
            Composants::informer(this,tr("Réglage"),jour.message());
            accueil->show(); m_pages->setCurrentWidget(accueil); return;
        }
        const auto pref=accueil->preference();
        choisir_apparence(pref == ServiceParametres::PreferenceTheme::Sombre ? Apparence::Sombre :
                          pref == ServiceParametres::PreferenceTheme::Systeme ? Apparence::Systeme : Apparence::Clair);
        const Resultat marque=m_contexte.parametres->definir_premier_lancement_fait(true);
        if (!marque.est_succes()) {
            Composants::informer(this,tr("Premier lancement"),marque.message());
            accueil->show(); m_pages->setCurrentWidget(accueil); return;
        }
        m_pages->removeWidget(accueil); m_accueil_integre.clear(); accueil->deleteLater();
        if (m_barre_navigation) m_barre_navigation->setVisible(true);
        menuBar()->setEnabled(true);
        if (parcours == DialogueAccueil::Creer) {
            afficher_page(PagesFenetre::Comptes);
            if (m_page_comptes) m_page_comptes->action_principale();
        } else if (parcours == DialogueAccueil::Passer) afficher_page(PagesFenetre::Comptes);
        else { afficher_page(PagesFenetre::TableauDeBord); signaler_budgets_demo(); }
    });
}

void FenetrePrincipale::charger_exemple_menu()
{
    if (!m_contexte.demo) {
        return;
    }
    const QStringList choix = QStringList() << tr("Équilibré") << tr("Dépensier") << tr("Épargnant") << tr("Épargne intensive");
    bool ok = false;
    const QString nom = QInputDialog::getItem(this, tr("Charger un exemple"), tr("Profil :"), choix, 0, false, &ok);
    if (!ok) {
        return;
    }
    const int index = choix.indexOf(nom);
    if (charger_exemple(index == 1 ? PlanDemo::Profil::Depensier :
                        index == 2 ? PlanDemo::Profil::Epargnant :
                        index == 3 ? PlanDemo::Profil::EpargneIntensive : PlanDemo::Profil::Equilibre)) {
        signaler_budgets_demo();
    }
}

bool FenetrePrincipale::charger_exemple(PlanDemo::Profil profil, int jour_debut)
{
    if (!m_contexte.demo || !m_contexte.donnees) {
        return false;
    }
    if (m_contexte.parametres && !m_contexte.parametres->profil_demo().trimmed().isEmpty()) {
        Composants::informer(this, tr("Exemple déjà chargé"),
            tr("Cette base contient déjà un profil de démonstration. Aucun second jeu ne sera ajouté ni remplacé. "
               "Utilisez une base de test dédiée ou le parcours distinct de réinitialisation après sauvegarde."));
        return false;
    }
    const bool deja = m_contexte.demo->contient_donnees_financieres() || metadonnees_personnelles(m_contexte);
    QMessageBox boite(QMessageBox::Warning, tr("Charger un exemple"),
        deja ? tr("Votre base contient déjà des données ou des catégories/étiquettes personnalisées. L'exemple sera ajouté sans les effacer : "
                  "2 comptes, jusqu'à 10 catégories utilisées, 90 opérations, 3 budgets, 4 étiquettes, "
                  "1 objectif, 3 versements et 2 modèles récurrents. Vous pouvez sauvegarder avant de continuer.") :
               tr("Ajouter 2 comptes, 10 catégories utilisées, 90 opérations, 3 budgets, 4 étiquettes, "
                  "1 objectif, 3 versements et 2 modèles récurrents d'exemple ?"),
        QMessageBox::NoButton, this);
    QPushButton *annuler = boite.addButton(tr("Annuler"), QMessageBox::RejectRole);
    QPushButton *sauver = deja ? boite.addButton(tr("Sauvegarder puis ajouter"), QMessageBox::ActionRole) : nullptr;
    QPushButton *ajouter = boite.addButton(tr("Ajouter l'exemple"), QMessageBox::AcceptRole);
    boite.setDefaultButton(annuler);
    boite.exec();
    if (boite.clickedButton() == annuler || !boite.clickedButton()) {
        return false;
    }
    if (boite.clickedButton() == sauver) {
        const QString destination = SauvegardeBase::choisir_destination(this, m_contexte.donnees);
        if (destination.isEmpty()) {
            return false;
        }
        const Resultat sauvegarde = m_contexte.donnees->sauvegarder(destination);
        if (!sauvegarde.est_succes()) { Composants::informer(this, tr("Sauvegarde impossible"), sauvegarde.message()); return false; }
    } else if (boite.clickedButton() != ajouter) return false;
    ServiceDemo::Bilan bilan;
    const Resultat resultat = m_contexte.demo->charger(profil, QDate::currentDate(),
                                   PlanDemo::graine_par_defaut(profil), deja, &bilan, jour_debut);
    if (!resultat.est_succes()) { Composants::informer(this, tr("Exemple impossible"), resultat.message()); return false; }
    actualiser_indicateur_demo();
    notifier(tr("Exemple chargé : %1 opérations, %2 objectif(s), %3 versement(s) et %4 modèle(s) récurrent(s).")
                 .arg(bilan.transactions).arg(bilan.objectifs).arg(bilan.versements).arg(bilan.recurrences),
             Toast::Type::succes);
    afficher_page(PagesFenetre::TableauDeBord);
    return true;
}

void FenetrePrincipale::actualiser_indicateur_demo()
{
    QString titre = tr("Ca$hfl00d — gestion de budget");
    if (m_contexte.parametres && m_contexte.comptes && !m_contexte.parametres->profil_demo().isEmpty()) {
        bool compte_demo = false;
        const QStringList ids = m_contexte.parametres->comptes_demo().split(QLatin1Char(','));
        for (const Compte &c : m_contexte.comptes->lister()) {
            if (ids.contains(QString::number(c.id))) {
                compte_demo = true;
            }
        }
        if (compte_demo) {
            titre += tr(" — Exemple ajouté : profil %1").arg(m_contexte.parametres->profil_demo());
        }
    }
    setWindowTitle(titre);
}

// Un résumé après validation, pas 90 notifications de franchissement pendant le lot.
void FenetrePrincipale::signaler_budgets_demo()
{
    if (!m_contexte.budgets) {
        return;
    }
    int depasses = 0;
    const QList<ProgressionBudget> progressions = m_contexte.budgets->progressions(QDate::currentDate());
    for (const ProgressionBudget &progression : progressions) {
        if (progression.est_depasse()) {
            ++depasses;
        }
    }
    if (depasses > 0) {
        notifier(tr("%1 budget(s) dépassé(s) après chargement de l'exemple").arg(depasses),
                 Toast::Type::avertissement);
    }
}

void FenetrePrincipale::ouvrir_palette_commandes()
{
    if (QApplication::activeModalWidget()) { return; }
    m_focus_avant_palette = QApplication::focusWidget();
    if (!m_palette_commandes) {
        m_palette_commandes = new PaletteCommandes(this);
        connect(m_palette_commandes, &QDialog::rejected, this, [this]() {
            const QPointer<QWidget> ancien_focus = m_focus_avant_palette;
            QTimer::singleShot(0, this, [this, ancien_focus]() {
                if (ancien_focus && ancien_focus->isVisible() && !QApplication::activeModalWidget()) {
                    activateWindow();
                    ancien_focus->setFocus(Qt::OtherFocusReason);
                }
            });
        });
        connect(m_palette_commandes, &PaletteCommandes::commande_choisie,
                this, &FenetrePrincipale::executer_commande_palette);
    }
    QList<CommandePalette> commandes = CatalogueCommandes::construire();
    for (CommandePalette &c : commandes) {
        QAction *a = nullptr;
        int destination = -1;
        if (c.id == QLatin1String("comptes")) { destination = PagesFenetre::Comptes; }
        else if (c.id == QLatin1String("transactions")) { destination = PagesFenetre::Transactions; }
        else if (c.id == QLatin1String("budgets")) { destination = PagesFenetre::Budgets; }
        else if (c.id == QLatin1String("categories")) { destination = PagesFenetre::Categories; }
        else if (c.id == QLatin1String("reglages")) { destination = PagesFenetre::Reglages; }
        else if (c.id == QLatin1String("tableau")) { destination = PagesFenetre::TableauDeBord; }
        if (destination >= 0 && (!m_pages || destination >= m_pages->count())) {
            c.disponible = false; c.raison = tr("Page indisponible sans base ouverte.");
        }
        if (c.id == QLatin1String("nouvelle_transaction") && !m_page_transactions) {
            c.disponible = false; c.raison = tr("Page Transactions indisponible.");
        }
        if (c.id == QLatin1String("nouveau") || c.id == QLatin1String("nouvelle_transaction")) { a = m_actions.nouveau; }
        else if (c.id == QLatin1String("supprimer") || c.id == QLatin1String("supprimer_transaction")) { a = m_actions.supprimer; }
        else if (c.id == QLatin1String("rafraichir")) { a = m_actions.rafraichir; }
        else if (c.id == QLatin1String("filtres")) { a = m_actions.effacer_filtres; }
        else if (c.id == QLatin1String("sauvegarder")) { a = m_actions.sauvegarder; }
        else if (c.id == QLatin1String("exporter")) { a = m_actions.exporter; }
        else if (c.id == QLatin1String("reinitialiser")) { a = m_actions.reinitialiser; }
        else if (c.id == QLatin1String("quitter")) { a = m_actions.quitter; }
        else if (c.id == QLatin1String("exemple")) { a = m_actions.charger_exemple; }
        else if (c.id == QLatin1String("propos")) { a = m_actions.a_propos; }
        else if (c.id == QLatin1String("theme")) { a = m_actions.theme_sombre; }
        if (a && !a->isEnabled()) { c.disponible = false; c.raison = tr("Action indisponible dans le contexte actuel."); }
        if (c.id == QLatin1String("supprimer")) {
            const int page = m_pages ? m_pages->currentIndex() : -1;
            bool selection = false;
            if (page == PagesFenetre::Comptes && m_page_comptes) { selection = m_page_comptes->selection_active(); }
            if (page == PagesFenetre::Transactions && m_page_transactions) { selection = m_page_transactions->transaction_selectionnee(); }
            if (page == PagesFenetre::Budgets && m_page_budgets) { selection = m_page_budgets->selection_active(); }
            if (page == PagesFenetre::Categories && m_page_categories) { selection = m_page_categories->selection_active(); }
            if (!selection) { c.disponible = false; c.raison = tr("Aucune ligne sélectionnée sur cette page."); }
        }
        if (c.id == QLatin1String("filtres") && m_pages && m_pages->currentIndex() != PagesFenetre::Transactions) {
            c.disponible = false; c.raison = tr("Disponible sur la page Transactions.");
        }
        if (c.id == QLatin1String("nouveau") && m_pages && m_pages->currentIndex() == PagesFenetre::TableauDeBord) {
            c.disponible = false; c.raison = tr("Aucune action de création sur cette page.");
        }
        if (c.id == QLatin1String("supprimer_transaction") &&
            (!m_page_transactions || !m_page_transactions->transaction_selectionnee())) {
            c.disponible = false; c.raison = tr("Aucune transaction sélectionnée.");
        }
    }
    m_palette_commandes->definir_commandes(commandes);
    m_palette_commandes->ouvrir();
}
void FenetrePrincipale::executer_commande_palette(const QString &id)
{
    if (id == QLatin1String("tableau")) { afficher_page(PagesFenetre::TableauDeBord); }
    else if (id == QLatin1String("comptes")) { afficher_page(PagesFenetre::Comptes); }
    else if (id == QLatin1String("transactions")) { afficher_page(PagesFenetre::Transactions); }
    else if (id == QLatin1String("budgets")) { afficher_page(PagesFenetre::Budgets); }
    else if (id == QLatin1String("categories")) { afficher_page(PagesFenetre::Categories); }
    else if (id == QLatin1String("reglages")) { afficher_page(PagesFenetre::Reglages); }
    else if (id == QLatin1String("nouvelle_transaction")) { afficher_page(PagesFenetre::Transactions); m_actions.nouveau->trigger(); }
    else if (id == QLatin1String("supprimer_transaction")) {
        if (m_page_transactions && m_page_transactions->transaction_selectionnee()) {
            afficher_page(PagesFenetre::Transactions); m_actions.supprimer->trigger();
        }
    }
    else if (id == QLatin1String("nouveau")) { m_actions.nouveau->trigger(); }
    else if (id == QLatin1String("supprimer")) { m_actions.supprimer->trigger(); }
    else if (id == QLatin1String("rafraichir")) { m_actions.rafraichir->trigger(); }
    else if (id == QLatin1String("filtres")) { m_actions.effacer_filtres->trigger(); }
    else if (id == QLatin1String("sauvegarder")) { m_actions.sauvegarder->trigger(); }
    else if (id == QLatin1String("exporter")) { m_actions.exporter->trigger(); }
    else if (id == QLatin1String("reinitialiser")) { m_actions.reinitialiser->trigger(); }
    else if (id == QLatin1String("quitter")) { m_actions.quitter->trigger(); }
    else if (id == QLatin1String("exemple")) { m_actions.charger_exemple->trigger(); }
    else if (id == QLatin1String("propos")) { m_actions.a_propos->trigger(); }
    else if (id == QLatin1String("theme")) { m_actions.theme_sombre->trigger(); }
}
