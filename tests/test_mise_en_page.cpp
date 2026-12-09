// ----------------------------------------------------------------------------
// test_mise_en_page.cpp
// Role    : les criteres du sprint 04 qui peuvent s'ecrire comme des tests.
// Module  : LOT1-S04 (mise en page et hierarchie)
// Auteur  : Stane   Date : 10/12/2026
//
// Ce que ce projet verifie -- et ce qu'il ne verifie PAS. Une mise en page se juge a l'oeil :
// aucune assertion ne dira jamais qu'un ecran est beau. Ce qui peut etre mesure l'est ici :
//   1. aucun widget visible ne depasse le rectangle de son parent (le « rien n'est rogne »
//      du critere 1) sur les six ecrans, a la plus petite taille permise ;
//   2. l'onglet « Graphiques » occupe la hauteur de la page et ses deux figures celle de
//      l'onglet (criteres 1 et 2) ;
//   3. le nombre de mois dessines et la place de la legende du camembert suivent la largeur
//      (critere 3 : legendes lisibles a 960 x 600) ;
//   4. le resume des Transactions dit « Flux net » (D-SOLDE, validee le 10/12) ;
//   5. la barre d'etat coupe un chemin trop long AU LIEU de le rogner.
//
// Pourquoi un projet de plus : un projet Qt ne peut porter qu'un QTEST_MAIN. tests_ui porte
// la barre de filtres, ce fichier-ci porte la fenetre complete (il lui faut la base, les six
// services et Qt Charts). Meme regle que pour les autres : voir tests.pro, qui exclut ce
// fichier de la suite sans interface.
// ----------------------------------------------------------------------------
#include <QtTest>

#include <QAbstractButton>
#include <QApplication>
#include <QDate>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFrame>
#include <QLabel>
#include <QStackedWidget>
#include <QStatusBar>
#include <QStyleFactory>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTimer>

#ifdef CASHFLOOD_AVEC_GRAPHIQUES
#include <QtCharts/QAbstractAxis>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLegend>
QT_CHARTS_USE_NAMESPACE
#endif

#include "core/contexte_application.h"
#include "core/donnees/depot_budget.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_parametre.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/services/service_budget.h"
#include "core/services/service_categorie.h"
#include "core/services/service_compte.h"
#include "core/services/service_donnees.h"
#include "core/services/service_parametres.h"
#include "core/services/service_transaction.h"
#include "ui/fenetre_principale.h"
#include "ui/pages/page_transactions.h"
#include "ui/theme.h"

namespace
{
// La plus petite taille que le produit doit tenir, et la plus grande de la recette.
const QSize PETITE(960, 600);
const QSize GRANDE(1440, 900);

// Un widget visible qui depasse le rectangle de son parent est rogne : son contenu est
// dessine hors du cadre et disparait. C'est la definition mesurable de « rien n'est coupe ».
int compter_les_rognages(QWidget *racine)
{
    int nombre = 0;
    for (QWidget *widget : racine->findChildren<QWidget *>()) {
        if (!widget->isVisible() || widget->parentWidget() == nullptr) {
            continue;
        }
        const QRect cadre = widget->parentWidget()->rect();
        const QRect position = widget->geometry();
        if (position.bottom() > cadre.bottom() + 1 || position.right() > cadre.right() + 1) {
            ++nombre;
        }
    }
    return nombre;
}
} // namespace

class TestMiseEnPage : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanupTestCase();

    void aucune_page_ne_rogne_son_contenu_a_960x600();
    void le_tableau_de_bord_remplit_la_hauteur_de_sa_page();
    void l_onglet_graphiques_remplit_sa_zone();
    void le_nombre_de_mois_suit_la_largeur_disponible();
    void la_legende_du_camembert_passe_sous_la_figure_en_fenetre_etroite();
    void le_resume_des_transactions_annonce_le_flux_net();
    void la_barre_d_etat_coupe_un_chemin_trop_long_au_lieu_de_le_rogner();

private:
    QWidget *page(const QString &classe) const;
    bool aller_a(const QString &destination);
    void redimensionner(const QSize &taille);

    QTemporaryDir m_dossier;
    GestionnaireBase *m_base = nullptr;
    DepotCompte *m_depot_comptes = nullptr;
    DepotTransaction *m_depot_transactions = nullptr;
    DepotCategorie *m_depot_categories = nullptr;
    DepotBudget *m_depot_budgets = nullptr;
    DepotParametre *m_depot_parametres = nullptr;
    ServiceCompte *m_service_comptes = nullptr;
    ServiceCategorie *m_service_categories = nullptr;
    ServiceTransaction *m_service_transactions = nullptr;
    ServiceParametres *m_service_parametres = nullptr;
    ServiceBudget *m_service_budgets = nullptr;
    ServiceDonnees *m_service_donnees = nullptr;
    FenetrePrincipale *m_fenetre = nullptr;
};

void TestMiseEnPage::initTestCase()
{
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    m_base = new GestionnaireBase;
    // Un chemin LONG a dessein : c'est ce qui fait deborder la barre d'etat (cas dedie).
    // Le test ne doit pas dependre du chemin de la machine qui l'execute : le dossier
    // temporaire est long, et son nom est engendre.
    const QString chemin = m_dossier.path()
                           + QStringLiteral("/une-arborescence-assez-profonde-pour-la-barre"
                                            "-d-etat/donnees/cashflood.db");
    QDir().mkpath(QFileInfo(chemin).absolutePath());
    QVERIFY2(m_base->ouvrir(chemin).est_succes(), "la base de test doit s'ouvrir");

    m_depot_comptes = new DepotCompte(m_base);
    m_depot_transactions = new DepotTransaction(m_base);
    m_depot_categories = new DepotCategorie(m_base);
    m_depot_budgets = new DepotBudget(m_base);
    m_depot_parametres = new DepotParametre(m_base);

    m_service_comptes = new ServiceCompte(m_depot_comptes, m_depot_transactions, m_base);
    m_service_categories = new ServiceCategorie(m_depot_categories, m_depot_transactions, m_base);
    m_service_transactions = new ServiceTransaction(m_depot_transactions, m_depot_comptes,
                                                    m_depot_categories);
    m_service_parametres = new ServiceParametres(m_depot_parametres);
    m_service_budgets = new ServiceBudget(m_depot_budgets, m_depot_transactions,
                                          m_service_parametres, m_base, m_depot_categories);
    m_service_donnees = new ServiceDonnees(m_base, m_depot_comptes, m_depot_transactions,
                                           m_depot_budgets, m_depot_categories);

    ContexteApplication contexte;
    contexte.chemin_base = chemin;
    contexte.base = m_base;
    contexte.est_base_ouverte = true;
    contexte.version_schema = m_base->version_schema();
    contexte.depot_comptes = m_depot_comptes;
    contexte.depot_transactions = m_depot_transactions;
    contexte.depot_categories = m_depot_categories;
    contexte.depot_budgets = m_depot_budgets;
    contexte.depot_parametres = m_depot_parametres;
    contexte.comptes = m_service_comptes;
    contexte.categories = m_service_categories;
    contexte.transactions = m_service_transactions;
    contexte.budgets = m_service_budgets;
    contexte.donnees = m_service_donnees;
    contexte.parametres = m_service_parametres;

    // Des donnees : un compte, trente operations, un budget proche du plafond. Sans elles,
    // les graphiques seraient vides et les mesures de hauteur ne diraient rien.
    QVERIFY(m_service_comptes->creer(QStringLiteral("Compte courant"), 250000).est_succes());
    const int compte = m_service_comptes->lister().first().id;
    const int categorie = m_service_categories->lister().isEmpty()
                              ? 0
                              : m_service_categories->lister().first().id;
    for (int i = 0; i < 30; ++i) {
        Transaction operation;
        operation.compte_id = compte;
        operation.categorie_id = categorie;
        operation.type = (i % 3 == 0) ? TypeTransaction::revenu : TypeTransaction::depense;
        operation.montant = 1000 + i * 250;
        operation.date_operation = QDate::currentDate().addDays(-i);
        operation.description = QStringLiteral("Opération %1").arg(i + 1);
        m_service_transactions->ajouter(operation);
    }
    if (categorie != 0) {
        const QList<int> categories = { categorie };
        m_service_budgets->creer(QStringLiteral("Courses"), 100000, categories);
    }

    Theme::appliquer(Theme::Mode::Clair);
    m_fenetre = new FenetrePrincipale(contexte);
    m_fenetre->resize(GRANDE);
    m_fenetre->show();
    QTest::qWait(400);
}

void TestMiseEnPage::cleanupTestCase()
{
    delete m_fenetre;
    m_fenetre = nullptr;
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
    delete m_base;
    m_base = nullptr;
}

QWidget *TestMiseEnPage::page(const QString &classe) const
{
    for (QWidget *candidat : m_fenetre->findChildren<QWidget *>()) {
        if (QString::fromLatin1(candidat->metaObject()->className()) == classe) {
            return candidat;
        }
    }
    return nullptr;
}

bool TestMiseEnPage::aller_a(const QString &destination)
{
    for (QAbstractButton *bouton :
         m_fenetre->findChildren<QAbstractButton *>(QStringLiteral("boutonDestination"))) {
        if (bouton->text() == destination) {
            bouton->click();
            QTest::qWait(300);
            return true;
        }
    }
    return false;
}

void TestMiseEnPage::redimensionner(const QSize &taille)
{
    m_fenetre->resize(taille);
    QTest::qWait(250);
    // Le nombre de mois et la place de la legende se recalculent une fois la mise en page
    // faite (VueGraphiques::resizeEvent -> singleShot(0)). On laisse donc tourner la boucle.
    QTest::qWait(150);
}

// ---------------------------------------------------------------------------
// Critere 1 : a 960 x 600, aucune page ne rogne son contenu.
// ---------------------------------------------------------------------------
void TestMiseEnPage::aucune_page_ne_rogne_son_contenu_a_960x600()
{
    redimensionner(PETITE);
    const QString destinations[] = { QStringLiteral("Tableau de bord"), QStringLiteral("Comptes"),
                                     QStringLiteral("Transactions"), QStringLiteral("Budgets"),
                                     QStringLiteral("Catégories"), QStringLiteral("Réglages") };
    for (const QString &destination : destinations) {
        QVERIFY2(aller_a(destination),
                 qPrintable(QStringLiteral("destination introuvable : %1").arg(destination)));
        QWidget *ecran = m_fenetre->findChild<QStackedWidget *>()->currentWidget();
        QVERIFY(ecran != nullptr);
        const int rognages = compter_les_rognages(ecran);
        QVERIFY2(rognages == 0,
                 qPrintable(QStringLiteral("%1 : %2 widget(s) rogne(s) a 960 x 600")
                                .arg(destination)
                                .arg(rognages)));
    }
}

// ---------------------------------------------------------------------------
// Critere 2 : la zone principale du tableau de bord occupe la hauteur de la page.
// ---------------------------------------------------------------------------
void TestMiseEnPage::le_tableau_de_bord_remplit_la_hauteur_de_sa_page()
{
    redimensionner(GRANDE);
    QVERIFY(aller_a(QStringLiteral("Tableau de bord")));
    QWidget *ecran = page(QStringLiteral("PageTableauDeBord"));
    QVERIFY(ecran != nullptr);
    auto *onglets = ecran->findChild<QTabWidget *>(QStringLiteral("onglets_tableau_de_bord"));
    QVERIFY(onglets != nullptr);
    // 95 % : les quelques pixels restants sont les marges du conteneur, pas du vide.
    QVERIFY2(onglets->height() * 100 >= ecran->height() * 95,
             qPrintable(QStringLiteral("onglets %1 px pour une page de %2 px")
                            .arg(onglets->height())
                            .arg(ecran->height())));
}

// ---------------------------------------------------------------------------
// Criteres 1 et 2 : l'onglet « Graphiques » et ses deux figures remplissent leur zone.
// ---------------------------------------------------------------------------
void TestMiseEnPage::l_onglet_graphiques_remplit_sa_zone()
{
    redimensionner(GRANDE);
    QVERIFY(aller_a(QStringLiteral("Tableau de bord")));
    QWidget *ecran = page(QStringLiteral("PageTableauDeBord"));
    QVERIFY(ecran != nullptr);
    auto *onglets = ecran->findChild<QTabWidget *>(QStringLiteral("onglets_tableau_de_bord"));
    QVERIFY(onglets != nullptr);
#ifdef CASHFLOOD_AVEC_GRAPHIQUES
    // S10 : l'onglet Analyses s'ajoute sans retirer Graphiques (accord utilisateur).
    QVERIFY2(onglets->count() == 3, "Qt Charts est la : Chiffres, Graphiques et Analyses doivent exister");
    QCOMPARE(onglets->tabText(1), QStringLiteral("Graphiques"));
    onglets->setCurrentIndex(1);
    QTest::qWait(300);

    QWidget *vue = ecran->findChild<QWidget *>(QStringLiteral("vue_graphiques"));
    QVERIFY(vue != nullptr);
    QVERIFY2(vue->height() * 100 >= onglets->height() * 90,
             qPrintable(QStringLiteral("la vue occupe %1 px sur un onglet de %2 px")
                            .arg(vue->height())
                            .arg(onglets->height())));

    // Les deux figures prennent la hauteur, et jamais moins que le minimum du produit.
    for (const QString &nom : { QStringLiteral("graphique_categories"),
                                QStringLiteral("graphique_mois") }) {
        auto *vue_graphique = vue->findChild<QChartView *>(nom);
        QVERIFY2(vue_graphique != nullptr, qPrintable(nom));
        QVERIFY2(vue_graphique->height() >= 220,
                 qPrintable(QStringLiteral("%1 : %2 px, minimum attendu 220")
                                .arg(nom)
                                .arg(vue_graphique->height())));
        QVERIFY2(vue_graphique->sizePolicy().verticalPolicy() == QSizePolicy::Expanding,
                 qPrintable(QStringLiteral("%1 : politique verticale %2, Expanding attendu")
                                .arg(nom)
                                .arg(vue_graphique->sizePolicy().verticalPolicy())));
    }
    onglets->setCurrentIndex(0);
#else
    QSKIP("Qt Charts absent : l'onglet Graphiques n'existe pas dans cette configuration.");
#endif
}

// ---------------------------------------------------------------------------
// Critere 3 : le nombre de mois suit la largeur, pour qu'aucune etiquette ne soit coupee.
// ---------------------------------------------------------------------------
void TestMiseEnPage::le_nombre_de_mois_suit_la_largeur_disponible()
{
#ifdef CASHFLOOD_AVEC_GRAPHIQUES
    QVERIFY(aller_a(QStringLiteral("Tableau de bord")));
    QWidget *ecran = page(QStringLiteral("PageTableauDeBord"));
    QVERIFY(ecran != nullptr);
    auto *onglets = ecran->findChild<QTabWidget *>(QStringLiteral("onglets_tableau_de_bord"));
    QVERIFY(onglets != nullptr);
    onglets->setCurrentIndex(1);
    QTest::qWait(300);

    auto *vue = ecran->findChild<QChartView *>(QStringLiteral("graphique_mois"));
    QVERIFY(vue != nullptr);
    QVERIFY(vue->chart() != nullptr);

    auto compter_les_mois = [](QChartView *vue_graphique) {
        for (QAbstractAxis *axe : vue_graphique->chart()->axes()) {
            if (auto *categories = qobject_cast<QBarCategoryAxis *>(axe)) {
                return categories->categories().size();
            }
        }
        return -1;
    };

    redimensionner(GRANDE);
    QTest::qWait(200);
    const int en_grand = compter_les_mois(vue);
    redimensionner(PETITE);
    QTest::qWait(200);
    const int en_petit = compter_les_mois(vue);

    QCOMPARE(en_grand, 6);        // une fenetre large montre le semestre entier
    QVERIFY2(en_petit >= 3 && en_petit < en_grand,
             qPrintable(QStringLiteral("a 960 x 600 : %1 mois (attendu entre 3 et 5)")
                            .arg(en_petit)));
#else
    QSKIP("Qt Charts absent : il n'y a pas d'axe des mois a mesurer.");
#endif
}

// ---------------------------------------------------------------------------
// Critere 3 : la legende du camembert ne se fait pas couper dans une carte etroite.
// ---------------------------------------------------------------------------
void TestMiseEnPage::la_legende_du_camembert_passe_sous_la_figure_en_fenetre_etroite()
{
#ifdef CASHFLOOD_AVEC_GRAPHIQUES
    QVERIFY(aller_a(QStringLiteral("Tableau de bord")));
    QWidget *ecran = page(QStringLiteral("PageTableauDeBord"));
    QVERIFY(ecran != nullptr);
    auto *onglets = ecran->findChild<QTabWidget *>(QStringLiteral("onglets_tableau_de_bord"));
    QVERIFY(onglets != nullptr);
    onglets->setCurrentIndex(1);
    QTest::qWait(300);
    auto *vue = ecran->findChild<QChartView *>(QStringLiteral("graphique_categories"));
    QVERIFY(vue != nullptr);

    redimensionner(PETITE);
    QTest::qWait(200);
    QCOMPARE(vue->chart()->legend()->alignment(), Qt::AlignBottom);

    redimensionner(GRANDE);
    QTest::qWait(200);
    QCOMPARE(vue->chart()->legend()->alignment(), Qt::AlignRight);
#else
    QSKIP("Qt Charts absent : il n'y a pas de legende a mesurer.");
#endif
}

// ---------------------------------------------------------------------------
// D-SOLDE (validee par Stane le 10/12) : le resume dit « Flux net ».
// ---------------------------------------------------------------------------
void TestMiseEnPage::le_resume_des_transactions_annonce_le_flux_net()
{
    QVERIFY(aller_a(QStringLiteral("Transactions")));
    auto *transactions = qobject_cast<QWidget *>(page(QStringLiteral("PageTransactions")));
    QVERIFY(transactions != nullptr);

    bool trouve = false;
    bool ancien = false;
    for (QLabel *etiquette : transactions->findChildren<QLabel *>()) {
        if (etiquette->text() == QStringLiteral("Flux net")) {
            trouve = true;
        }
        if (etiquette->text() == QStringLiteral("Solde")) {
            ancien = true;
        }
    }
    QVERIFY2(trouve, "le resume doit annoncer « Flux net »");
    QVERIFY2(!ancien, "« Solde » ne doit plus nommer ce chiffre dans le resume");
}

// ---------------------------------------------------------------------------
// Barre d'etat : un chemin long doit etre coupe avec des points de suspension, jamais rogne,
// et le texte entier doit rester accessible dans l'infobulle.
// ---------------------------------------------------------------------------
void TestMiseEnPage::la_barre_d_etat_coupe_un_chemin_trop_long_au_lieu_de_le_rogner()
{
    redimensionner(PETITE);
    // On cherche DANS la barre d'etat, et par un nom unique : « etiquette_etat » existe deja
    // dans la page Reglages, et findChild() sur la fenetre rendait l'un ou l'autre.
    auto *etiquette = m_fenetre->statusBar()->findChild<QLabel *>(QStringLiteral("etiquette_base"));
    QVERIFY2(etiquette != nullptr, "l'etiquette de la barre d'etat porte un nom d'objet");
    QVERIFY(!etiquette->text().isEmpty());
    QVERIFY2(etiquette->toolTip().contains(QStringLiteral("cashflood.db")),
             "l'infobulle garde le chemin entier");
    QVERIFY2(etiquette->toolTip().size() > etiquette->text().size(),
             "le texte affiche est plus court que le texte complet : c'est la coupure");
    QVERIFY2(etiquette->text().contains(QChar(0x2026)),
             qPrintable(QStringLiteral("le chemin long doit etre coupe : « %1 »")
                            .arg(etiquette->text())));
    QVERIFY2(etiquette->width() <= m_fenetre->width(),
             "la barre d'etat ne deborde pas de la fenetre");
}

QTEST_MAIN(TestMiseEnPage)
#include "test_mise_en_page.moc"
