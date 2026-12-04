// ----------------------------------------------------------------------------
// fenetre_principale.cpp
// Role : implementation de fenetre_principale.h.
// Module : assemblage (M8)   Date : 02/12/2026
// ----------------------------------------------------------------------------
#include "fenetre_principale.h"

#include <QCoreApplication>
#include <QDir>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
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
#include "ui/icones.h"
#include "ui/jetons.h"
#include "ui/pages/page_budgets.h"
#include "ui/pages/page_categories.h"
#include "ui/pages/page_comptes.h"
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
    resize(1100, 700);
    setMinimumSize(880, 560);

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

    if (base_ouverte) {
        m_page_comptes = new PageComptes(m_service_comptes, m_depot_transactions);
        // La page 0 a ete posee provisoirement par construire_interface() (« Chargement… ») :
        // on la RETIRE au lieu de la laisser dans la pile. Un simple insertWidget() la
        // decalait d'un cran, et « Transactions » affichait alors « Comptes — Chargement… »
        // (constate a l'ecran le 02/12/2026). Chaque entree de navigation doit tomber sur
        // exactement une page, dans le meme ordre que la barre laterale.
        QWidget *provisoire = m_pages->widget(0);
        m_pages->insertWidget(0, m_page_comptes);
        m_pages->removeWidget(provisoire);
        provisoire->deleteLater();
        m_pages->setCurrentIndex(0);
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
        QWidget *provisoire_transactions = m_pages->widget(1);
        m_pages->insertWidget(1, m_page_transactions);
        m_pages->removeWidget(provisoire_transactions);
        provisoire_transactions->deleteLater();
        m_pages->setCurrentIndex(0);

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

        QWidget *provisoire_categories = m_pages->widget(3);
        m_pages->insertWidget(3, m_page_categories);
        m_pages->removeWidget(provisoire_categories);
        provisoire_categories->deleteLater();
        m_pages->setCurrentIndex(0);

        // M5-U4/U6 (lot L8) : la page des budgets remplace la page provisoire de l'index 2.
        // Elle recoit les six services : les trois de son affichage (budgets, categories,
        // reglages) et les trois qui changent ses chiffres (operations, comptes, remise a
        // zero) — c'est l'etape U6 de la fiche M5, faite ici en une seule fois.
        m_page_budgets = new PageBudgets(m_service_budgets, m_service_categories,
                                         m_service_parametres, m_service_transactions,
                                         m_service_comptes, m_service_donnees);
        QWidget *provisoire_budgets = m_pages->widget(2);
        m_pages->insertWidget(2, m_page_budgets);
        m_pages->removeWidget(provisoire_budgets);
        provisoire_budgets->deleteLater();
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
    struct Entree
    {
        const char *texte;
        int page;
        bool branchee;
        Icones::Nom icone;
    };
    const Entree entrees[] = {
        { "Comptes", 0, true, Icones::Nom::Comptes },
        { "Transactions", 1, false, Icones::Nom::Transactions },
        { "Budgets", 2, false, Icones::Nom::Budgets },
        { "Catégories", 3, true, Icones::Nom::Categories },
        { "Réglages", 4, false, Icones::Nom::Reglages },
    };

    for (const Entree &entree : entrees) {
        QPushButton *bouton = ajouter_navigation(laterale, tr(entree.texte),
                                                 entree.page, entree.icone);
        if (!entree.branchee)
            bouton->setToolTip(tr("Module à venir : cliquez pour voir ce qui est prévu."));
        disposition->addWidget(bouton);
    }

    disposition->addStretch();

    auto *pied = new QLabel(tr("Version 0.6 — MVP"));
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
    } else {
        m_pages->addWidget(construire_page_a_venir(
            tr("Comptes"), tr("Chargement…")));          // remplace par la vraie page ensuite
    }

    m_pages->addWidget(construire_page_a_venir(
        tr("Module à venir"),
        tr("L'écran des transactions (saisie, filtres, recherche) arrive avec le module M4-U "
           "et la recherche M6. Les données sont déjà en base : rien ne sera à reprendre.")));
    m_pages->addWidget(construire_page_a_venir(
        tr("Module à venir"),
        tr("Les budgets et leur progression arrivent avec le module M5. Le réglage du jour de "
           "début du mois est déjà en place.")));
    m_pages->addWidget(construire_page_a_venir(
        tr("Module à venir"),
        tr("Les réglages arrivent avec le module M5-U. Le service qui les gouverne "
           "(jour de début du mois, de 1 à 28) est déjà écrit et testé.")));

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
