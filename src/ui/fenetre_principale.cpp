// ----------------------------------------------------------------------------
// fenetre_principale.cpp
// Role : implementation de fenetre_principale.h.
// Module : assemblage (M8)   Date : 02/12/2026
// ----------------------------------------------------------------------------
#include "fenetre_principale.h"

#include <QAction>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QDir>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>

#include "core/donnees/depot_budget.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_parametre.h"
#include "core/donnees/depot_transaction.h"
#include "core/services/service_budget.h"
#include "core/services/service_categorie.h"
#include "core/services/service_compte.h"
#include "core/services/service_donnees.h"
#include "core/services/service_parametres.h"
#include "core/services/service_transaction.h"
#include "ui/composants.h"
#include "ui/dialogues/dialogue_reinitialisation.h"
#include "ui/dialogues/sauvegarde_base.h"
#include "ui/icones.h"
#include "ui/jetons.h"
#include "ui/menu.h"
#include "ui/pages/page_budgets.h"
#include "ui/pages/page_categories.h"
#include "ui/pages/page_comptes.h"
#include "ui/pages/page_reglages.h"
#include "ui/pages/page_transactions.h"
#include "ui/theme.h"

namespace
{
// Dossier de donnees de l'utilisateur, cree au besoin. C'est le seul chemin que
// l'application invente : il vient de QStandardPaths, donc il est correct sur Windows,
// Linux et macOS sans une seule ligne specifique a un systeme.
QString chemin_par_defaut()
{
    QString dossier = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dossier.isEmpty())
        dossier = QDir::homePath() + QStringLiteral("/.cashflood");
    QDir().mkpath(dossier);
    return dossier + QStringLiteral("/cashflood.db");
}
}

FenetrePrincipale::FenetrePrincipale(const QString &chemin_base, QWidget *parent)
    : QMainWindow(parent)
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

    const bool base_ouverte = ouvrir_base(chemin_base.isEmpty() ? chemin_par_defaut() : chemin_base);

    if (base_ouverte) {
        m_depot_comptes = new DepotCompte(&m_gestionnaire);
        m_depot_transactions = new DepotTransaction(&m_gestionnaire);
        m_depot_categories = new DepotCategorie(&m_gestionnaire);
        m_service_comptes = new ServiceCompte(m_depot_comptes, m_depot_transactions, &m_gestionnaire);
        // M4-S : le service des operations, construit comme les autres (injection, RT-13).
        // M3-S : les categories, pour que renommer une categorie change son nom dans la
        // liste des operations (troisieme signal de la fiche M4, etape U6).
        // M3-S4/S5 : les categories ont besoin du depot des operations (reaffectation vers
        // « Divers ») et du gestionnaire (la transaction SQL qui rend l'ensemble atomique).
        m_service_categories = new ServiceCategorie(m_depot_categories, m_depot_transactions,
                                                    &m_gestionnaire);
        m_service_transactions = new ServiceTransaction(m_depot_transactions, m_depot_comptes,
                                                        m_depot_categories);
        // M5 (etage U, lot L8) : les budgets et leur reglage. ServiceBudget a besoin du depot
        // des operations (il additionne les depenses de la periode) et du gestionnaire (il
        // ecrit deux tables dans une transaction, S1 de la fiche M5).
        m_depot_budgets = new DepotBudget(&m_gestionnaire);
        m_depot_parametres = new DepotParametre(&m_gestionnaire);
        m_service_parametres = new ServiceParametres(m_depot_parametres);
        m_service_budgets = new ServiceBudget(m_depot_budgets, m_depot_transactions,
                                              m_service_parametres, &m_gestionnaire);
        // M7 : le service de sauvegarde et de remise a zero. Personne ne l'appelle encore
        // (le dialogue arrive avec U1-U4 de la fiche M7) : il est construit pour que la page
        // des budgets puisse s'abonner a donnees_reinitialisees() des maintenant (M5-U6).
        m_service_donnees = new ServiceDonnees(&m_gestionnaire, m_depot_comptes,
                                               m_depot_transactions, m_depot_budgets,
                                               m_depot_categories);
    }

    construire_interface();
    construire_menu();

    if (base_ouverte) {
        m_page_comptes = new PageComptes(m_service_comptes, m_depot_transactions);
        // L9 : les pages ne sont plus posees « a la place » d'une provisoire. La pile est
        // remplie a la fin, dans l'ordre exact de la barre laterale (bloc « L9 » plus bas) :
        // c'est le seul moyen simple de garantir qu'une entree de navigation tombe sur une
        // page et une seule.
        connect(m_service_comptes, &ServiceCompte::comptes_modifies,
                this, &FenetrePrincipale::rafraichir_barre_etat);

        // M4-U1 : la page des operations remplace la page provisoire « Module a venir »
        // de l'index 1. Meme precaution que pour les comptes : on INSERE a la place, puis
        // on retire la provisoire, sinon toutes les pages se decalent d'un cran.
        m_page_transactions = new PageTransactions(m_service_transactions, m_service_comptes,
                                                   m_service_categories, m_depot_comptes,
                                                   m_depot_categories);

        // Un ajout, une modification ou une suppression d'operation change le SOLDE du
        // compte (solde initial + revenus - depenses). La page des comptes doit donc se
        // redessiner : sans cette ligne, la recette R5 de la fiche M4 echoue (le solde
        // reste celui d'avant la suppression jusqu'au redemarrage).
        connect(m_service_transactions, &ServiceTransaction::transactions_modifiees,
                m_page_comptes, &PageComptes::rafraichir);

        // M3-U1 a U6 (lot L5) : la page des categories remplace la page provisoire de
        // l'index 3. Meme precaution que pour les deux autres : on insere a la place, puis
        // on retire la provisoire, sinon les pages suivantes se decalent d'un cran.
        m_page_categories = new PageCategories(m_service_categories);

        // Renommer une categorie change son nom dans la liste des operations (recette R8 de
        // la fiche M3), et supprimer une categorie deplace ses operations vers « Divers » :
        // les deux doivent se voir sans quitter l'ecran. Le troisieme signal de la fiche M4
        // etait deja prevu pour cela.
        connect(m_service_categories, &ServiceCategorie::categories_modifiees,
                m_page_transactions, &PageTransactions::rafraichir);
        // Et la page des comptes ne bouge pas : seuls les soldes y sont, or aucune operation
        // ne change de compte ici. La ligne est volontairement absente, pas oubliee.


        // M5-U4/U6 (lot L8) : la page des budgets remplace la page provisoire de l'index 2.
        // Elle recoit les six services : les trois de son affichage (budgets, categories,
        // reglages) et les trois qui changent ses chiffres (operations, comptes, remise a
        // zero) — c'est l'etape U6 de la fiche M5, faite ici en une seule fois.
        m_page_budgets = new PageBudgets(m_service_budgets, m_service_categories,
                                         m_service_parametres, m_service_transactions,
                                         m_service_comptes, m_service_donnees);
        // L9 (M5-U-2) : la page des reglages REMPLACE l'entree qui n'existait pas encore.
        // Jusqu'ici la barre laterale annoncait « Reglages » (index 4) alors que la pile ne
        // comptait que quatre pages : cliquer sur l'entree ne faisait rien du tout. C'est le
        // defaut M5-U-2 du registre, corrige ici.
        m_page_reglages = new PageReglages(m_service_parametres, m_service_budgets,
                                          m_service_donnees);

        // Une seule fois, dans l'ordre de la barre laterale. Une page, un index, aucun
        // decalage possible : la lecon du 02/12/2026 est maintenant tenue par la structure.
        m_pages->addWidget(m_page_comptes);      // 0
        m_pages->addWidget(m_page_transactions); // 1
        m_pages->addWidget(m_page_budgets);      // 2
        m_pages->addWidget(m_page_categories);   // 3
        m_pages->addWidget(m_page_reglages);     // 4
        m_pages->setCurrentIndex(0);
    }
    rafraichir_barre_etat();
    afficher_page(0);
}

FenetrePrincipale::~FenetrePrincipale()
{
    // Ordre impose : les services tiennent des pointeurs vers les depots, qui tiennent un
    // pointeur vers le gestionnaire. On les detruit donc avant lui.
    delete m_service_donnees;
    delete m_service_budgets;
    delete m_service_parametres;
    delete m_service_transactions;
    delete m_service_categories;
    delete m_service_comptes;
    delete m_depot_parametres;
    delete m_depot_budgets;
    delete m_depot_categories;
    delete m_depot_transactions;
    delete m_depot_comptes;
    m_gestionnaire.fermer();
}

bool FenetrePrincipale::ouvrir_base(const QString &chemin)
{
    m_chemin_base = chemin;
    const Resultat resultat = m_gestionnaire.ouvrir(chemin);
    return resultat.est_succes();
}

QWidget *FenetrePrincipale::construire_barre_laterale()
{
    auto *laterale = new QFrame;
    laterale->setObjectName(QStringLiteral("barreLaterale"));
    laterale->setFixedWidth(232);

    auto *disposition = new QVBoxLayout(laterale);
    disposition->setContentsMargins(0, 0, 0, 0);
    disposition->setSpacing(0);

    auto *nom = new QLabel(QStringLiteral("Ca$hfl00d"));
    nom->setObjectName(QStringLiteral("nomApplication"));

    auto *sous_titre = new QLabel(tr("GESTION DE BUDGET"));
    sous_titre->setObjectName(QStringLiteral("sousTitreApplication"));

    disposition->addWidget(nom);
    disposition->addWidget(sous_titre);

    // Le titre de la carte d'une page « a venir » est « Module a venir » : repeter le nom de
    // la section ferait doublon avec l'en-tete, qui l'affiche deja en grand.
    // Une entree par module du logiciel. Les cinq entrees sont cliquables : un module non
    // encore branche ouvre une page qui dit ce qui arrive et quand. Une entree grisee laissait
    // croire que l'application n'avait qu'un seul ecran (constat de Stane, 02/12/2026) ; une
    // page d'explication est plus utile et tout aussi honnete.
    // L9 : les cinq entrees ouvrent une vraie page. Le drapeau « branchee » et son infobulle
    // « Module a venir » ont donc disparu : laisser une infobulle pareille sur une page
    // terminee annoncait un chantier qui n'existe plus (constat M5-U-2 du registre).
    struct Entree
    {
        const char *texte;
        int page;
        Icones::Nom icone;
    };
    const Entree entrees[] = {
        { "Comptes", 0, Icones::Nom::Comptes },
        { "Transactions", 1, Icones::Nom::Transactions },
        { "Budgets", 2, Icones::Nom::Budgets },
        { "Catégories", 3, Icones::Nom::Categories },
        { "Réglages", 4, Icones::Nom::Reglages },
    };

    for (const Entree &entree : entrees) {
        QPushButton *bouton = ajouter_navigation(laterale, tr(entree.texte),
                                                 entree.page, entree.icone);
        disposition->addWidget(bouton);
    }

    disposition->addStretch();

    auto *pied = new QLabel(tr("Version 0.7 — MVP"));
    pied->setObjectName(QStringLiteral("piedLaterale"));
    disposition->addWidget(pied);

    return laterale;
}

QPushButton *FenetrePrincipale::ajouter_navigation(QWidget *parent, const QString &texte,
                                                     int page, Icones::Nom icone)
{
    // C2 bis : un bouton de navigation vient du composant commun (icone de la
    // famille U-3, focus clavier, etat coche gere par la feuille du theme).
    QPushButton *bouton = Composants::bouton_navigation(texte, icone, parent);
    connect(bouton, &QPushButton::clicked, this, [this, page]() { afficher_page(page); });
    m_boutons_navigation.append(bouton);
    return bouton;
}

QWidget *FenetrePrincipale::construire_page_a_venir(const QString &titre, const QString &explication)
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

    auto *disposition = new QHBoxLayout(centrale);
    disposition->setContentsMargins(0, 0, 0, 0);
    disposition->setSpacing(0);
    disposition->addWidget(construire_barre_laterale());

    // Colonne de droite : en-tete fixe + pages interchangeables.
    auto *colonne = new QWidget;
    auto *colonne_disposition = new QVBoxLayout(colonne);
    // Grille de 4 px (jeton) : plus aucune marge inventee dans l'ecran.
    colonne_disposition->setContentsMargins(Jetons::Espace::xxl, Jetons::Espace::xl,
                                            Jetons::Espace::xxl, Jetons::Espace::xl);
    colonne_disposition->setSpacing(Jetons::Espace::l);

    m_titre_page = new QLabel(tr("Mes comptes"));
    m_titre_page->setObjectName(QStringLiteral("titrePage"));
    m_sous_titre_page = new QLabel(tr("Suivez le solde de chacun de vos comptes."));
    m_sous_titre_page->setObjectName(QStringLiteral("sousTitrePage"));

    colonne_disposition->addWidget(m_titre_page);
    colonne_disposition->addWidget(m_sous_titre_page);

    m_pages = new QStackedWidget;

    if (!m_depot_comptes) {
        // La base n'a pas pu s'ouvrir : on le dit a l'ecran, on ne laisse pas une fenetre vide.
        m_pages->addWidget(construire_page_a_venir(
            tr("La base de données n'a pas pu être ouverte"),
            tr("Chemin essayé : %1\n\nVérifiez que le dossier existe et qu'il est accessible en "
               "écriture, puis relancez l'application.").arg(m_chemin_base)));
    }
    // L9 : quand la base est ouverte, la pile reste VIDE ici. Les cinq vraies pages sont
    // ajoutees a la suite, dans l'ordre de la barre laterale. Plus aucune page « Module a
    // venir » ne traine dans le produit (le seul utilisateur de construire_page_a_venir()
    // restant est ce message d'erreur, qui n'est pas une page de module).

    colonne_disposition->addWidget(m_pages, 1);

    disposition->addWidget(colonne, 1);
    setCentralWidget(centrale);

    m_etiquette_etat = new QLabel;
    statusBar()->addPermanentWidget(m_etiquette_etat);
}

void FenetrePrincipale::afficher_page(int index)
{
    if (index < 0 || index >= m_pages->count())
        return;

    m_pages->setCurrentIndex(index);

    // Critere 8 (correctif du 05/12) : la chaine de tabulation suit l'ordre VISUEL de la page
    // affichee. Fait ici, en un seul endroit, plutot que page par page : une page ajoutee plus
    // tard en herite sans rien ecrire. Mesure avant correctif : la page Transactions envoyait le
    // focus sur « Reinitialiser » en dernier alors qu'il est en haut a droite, et les pages
    // Budgets et Categories ne laissaient jamais atteindre leurs boutons au clavier.
    if (m_pages->currentWidget() != nullptr) {
        if (QLayout *disposition = m_pages->currentWidget()->layout())
            disposition->activate();
        Composants::declarer_ordre_tabulation(m_pages->currentWidget());
    }

    for (int i = 0; i < m_boutons_navigation.size(); ++i)
        m_boutons_navigation.at(i)->setChecked(i == index);

    // L'en-tete suit la page : un seul titre pour l'ecran, pas un titre par page.
    static const char *const titres[] = {
        QT_TR_NOOP("Mes comptes"), QT_TR_NOOP("Transactions"), QT_TR_NOOP("Budgets"),
        QT_TR_NOOP("Catégories"), QT_TR_NOOP("Réglages")
    };
    static const char *const sous_titres[] = {
        QT_TR_NOOP("Suivez le solde de chacun de vos comptes."),
        QT_TR_NOOP("Retrouvez, filtrez et recherchez vos opérations."),
        QT_TR_NOOP("Fixez un plafond par catégorie et suivez sa progression."),
        QT_TR_NOOP("Organisez vos dépenses et vos revenus."),
        QT_TR_NOOP("Adaptez le logiciel à votre façon de compter."),
    };

    if (index >= 0 && index < 5) {
        m_titre_page->setText(tr(titres[index]));
        m_sous_titre_page->setText(tr(sous_titres[index]));
    }
}

void FenetrePrincipale::rafraichir_barre_etat()
{
    if (!m_etiquette_etat)
        return;

    if (!m_depot_comptes) {
        m_etiquette_etat->setText(tr("Base indisponible — %1").arg(m_chemin_base));
        return;
    }

    const int comptes = m_service_comptes ? m_service_comptes->lister().size() : 0;
    m_etiquette_etat->setText(
        tr("Base : %1  ·  schéma v%2  ·  %3 compte(s)")
            .arg(QDir::toNativeSeparators(m_chemin_base))
            .arg(m_gestionnaire.version_schema())
            .arg(comptes));
}

// ------------------------------------------------------------------------------------------
// Menu, clavier et geometrie (chantier M8-U, lots U-5 et U-6)
// ------------------------------------------------------------------------------------------
void FenetrePrincipale::construire_menu()
{
    m_actions = Menu::construire(this);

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
    connect(m_actions.reinitialiser, &QAction::triggered, this,
            &FenetrePrincipale::reinitialiser_donnees);
    connect(m_actions.quitter, &QAction::triggered, this, &FenetrePrincipale::close);
    connect(m_actions.a_propos, &QAction::triggered, this, &FenetrePrincipale::a_propos);

    // Sans base ouverte, les actions qui ecrivent n'ont pas de sens : on les desactive au lieu
    // de les laisser echouer en silence (meme regle que les boutons des pages).
    const bool base_disponible = m_service_donnees != nullptr;
    m_actions.nouveau->setEnabled(base_disponible);
    m_actions.supprimer->setEnabled(base_disponible);
    m_actions.rafraichir->setEnabled(base_disponible);
    m_actions.effacer_filtres->setEnabled(base_disponible);
    m_actions.sauvegarder->setEnabled(base_disponible);
    m_actions.reinitialiser->setEnabled(base_disponible);
}

void FenetrePrincipale::transmettre_a_la_page(const char *methode) const
{
    QWidget *page = m_pages ? m_pages->currentWidget() : nullptr;
    if (page == nullptr)
        return;

    // Le contrat est declare par chaque page (quatre slots publics, meme nom partout) : on
    // verifie qu'il est la avant d'appeler, pour qu'une page ajoutee plus tard sans le contrat
    // ne fasse pas echouer le clavier — elle l'ignore simplement.
    if (page->metaObject()->indexOfMethod(QByteArray(methode) + "()") >= 0)
        QMetaObject::invokeMethod(page, methode);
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

void FenetrePrincipale::sauvegarder_base()
{
    if (m_service_donnees == nullptr)
        return;
    // Les memes deux fonctions que la page Reglages : un seul endroit connait le filtre de
    // fichiers et le dossier de depart (SauvegardeBase, fiche M7 etape U3).
    SauvegardeBase::sauvegarder_avec_dialogue(m_service_donnees, this);
}

void FenetrePrincipale::reinitialiser_donnees()
{
    if (m_service_donnees == nullptr)
        return;

    DialogueReinitialisation dialogue(m_service_donnees, this);
    if (dialogue.exec() != QDialog::Accepted)
        return;

    // Les pages se rechargent par le signal donnees_reinitialisees() (RT-17) ; la barre d'etat,
    // elle, se contente de dire ce qui vient de se passer.
    statusBar()->showMessage(tr("Vos données ont été effacées."), 4000);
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
    if (!geometrie.isEmpty() && restoreGeometry(geometrie))
        return;

    resize(1100, 700);
}

void FenetrePrincipale::showEvent(QShowEvent *evenement)
{
    QMainWindow::showEvent(evenement);

    // Une seule fois : les positions des widgets ne changent plus apres la mise en page initiale.
    static bool deja = false;
    if (deja || m_pages == nullptr || m_pages->currentWidget() == nullptr)
        return;
    deja = true;

    if (QLayout *disposition = m_pages->currentWidget()->layout())
        disposition->activate();
    Composants::declarer_ordre_tabulation(m_pages->currentWidget());
}

void FenetrePrincipale::closeEvent(QCloseEvent *evenement)
{
    QSettings reglages;
    reglages.setValue(QStringLiteral("fenetre/geometrie"), saveGeometry());
    QMainWindow::closeEvent(evenement);
}
