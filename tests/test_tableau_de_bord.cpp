// ----------------------------------------------------------------------------
// test_tableau_de_bord.cpp
// Rôle    : les trois agrégats du tableau de bord (S9a de BO-8), avec des données construites
//           à la main, montant par montant.
// Module  : BO-8 (tableau de bord)   Exigences : EX-Q4 (montants en qint64) · EX-R2 ; fiche
//           BO-8, S9a (« 3 agrégats dans un service existant »).
// Auteur  : Stane                    Date : 07/12/2026
//
// Ce que ces cas vérifient, et pourquoi ils existent :
//   Le tableau de bord affiche trois chiffres. S'ils sont calculés dans la page, personne ne
//   les teste — les 423 tests n'ouvrent aucune fenêtre — et une erreur de somme ne se voit
//   qu'à l'écran, chez l'utilisateur. Ils sont donc dans ServiceBudget, et voici leur preuve.
//   Le jeu d'essai est celui de la fiche M5 (3.4) : il contient volontairement des opérations
//   HORS période (31 octobre, 1er décembre) et un REVENU de 99 000, pour qu'un total trop
//   large ou trop généreux échoue au lieu de tomber juste par hasard.
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QSqlQuery>

#include "core/donnees/depot_budget.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_parametre.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/modele/transaction.h"
#include "core/services/service_budget.h"
#include "core/services/service_parametres.h"
#include "registre_tests.h"

class TestTableauDeBord : public QObject
{
    Q_OBJECT

private:
    GestionnaireBase m_gestionnaire;
    DepotBudget *m_depot_budget = nullptr;
    DepotCategorie *m_depot_categorie = nullptr;
    DepotParametre *m_depot_parametre = nullptr;
    DepotTransaction *m_depot_transaction = nullptr;
    ServiceParametres *m_parametres = nullptr;
    ServiceBudget *m_service = nullptr;
    int m_compte = 0;

    // La période de référence de tous les cas : novembre 2026, jour de début = 1 (réglage par
    // défaut), donc du 1er au 30 novembre.
    static QDate le_15_novembre() { return QDate(2026, 11, 15); }

    void ajouter(TypeTransaction type, qint64 montant, int categorie, const QDate &date)
    {
        Transaction t;
        t.compte_id = m_compte;
        t.categorie_id = categorie;
        t.type = type;
        t.montant = montant;
        t.date_operation = date;
        QVERIFY(m_depot_transaction->inserer(t) > 0);
    }

    // Jeu d'essai de la fiche M5, partie 3.4. Novembre 2026 :
    //   catégorie 1 (Alimentation) : 20 000 + 5 000 = 25 000
    //   catégorie 2 (Transport)    :  8 000 + 1 000 =  9 000
    //   catégorie 9 (Divers)       :  3 000
    //   total dépenses de la période : 37 000  (le revenu de 99 000 ne compte pas)
    //   hors période, ignorés : 7 000 (31 oct.) et 9 000 (1er déc.)
    //   budgets : Courses 50 000 (cat 1), Mobilité 8 000 (cat 2), Quotidien 40 000 (cat 1+2)
    //   restes   : 25 000 + (-1 000) + 6 000 = 30 000
    void remplir_le_jeu_d_essai()
    {
        ajouter(TypeTransaction::depense, 20000, 1, QDate(2026, 11, 3));
        ajouter(TypeTransaction::depense, 5000, 1, QDate(2026, 11, 10));
        ajouter(TypeTransaction::depense, 7000, 1, QDate(2026, 10, 31));
        ajouter(TypeTransaction::depense, 9000, 1, QDate(2026, 12, 1));
        ajouter(TypeTransaction::depense, 8000, 2, QDate(2026, 11, 12));
        ajouter(TypeTransaction::depense, 1000, 2, QDate(2026, 11, 25));
        ajouter(TypeTransaction::depense, 3000, 9, QDate(2026, 11, 5));
        ajouter(TypeTransaction::revenu, 99000, 1, QDate(2026, 11, 20));
        QVERIFY(m_service->creer(QStringLiteral("Courses"), 50000, QList<int>() << 1).est_succes());
        QVERIFY(m_service->creer(QStringLiteral("Mobilité"), 8000, QList<int>() << 2).est_succes());
        QVERIFY(m_service->creer(QStringLiteral("Quotidien"), 40000, QList<int>() << 1 << 2)
                    .est_succes());
    }

private slots:
    void init()
    {
        QVERIFY(m_gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        QSqlQuery requete(m_gestionnaire.base());
        QVERIFY(
            requete.exec(QStringLiteral("INSERT INTO comptes (nom, ordre) VALUES ('Caisse', 1)")));
        m_compte = requete.lastInsertId().toInt();
        requete.finish();

        m_depot_budget = new DepotBudget(&m_gestionnaire);
        m_depot_categorie = new DepotCategorie(&m_gestionnaire);
        m_depot_parametre = new DepotParametre(&m_gestionnaire);
        m_depot_transaction = new DepotTransaction(&m_gestionnaire);
        m_parametres = new ServiceParametres(m_depot_parametre);
        m_service = new ServiceBudget(m_depot_budget, m_depot_transaction, m_parametres,
                                      &m_gestionnaire, m_depot_categorie);
    }

    void cleanup()
    {
        delete m_service;
        delete m_parametres;
        delete m_depot_transaction;
        delete m_depot_parametre;
        delete m_depot_categorie;
        delete m_depot_budget;
        m_gestionnaire.fermer();
    }

    // ---- agrégat 1 : total des dépenses --------------------------------
    void le_total_des_depenses_ne_compte_que_la_periode_et_les_depenses()
    {
        remplir_le_jeu_d_essai();

        // 25 000 + 9 000 + 3 000. Ni les 7 000 d'octobre, ni les 9 000 de décembre, et surtout
        // pas le revenu de 99 000 : un total qui additionnerait tous les types donnerait 136 000.
        QCOMPARE(m_service->total_depenses(le_15_novembre()), qint64(37000));
    }

    // ---- agrégat 2 : reste à dépenser ----------------------------------
    void le_reste_a_depenser_somme_les_budgets_depassements_compris()
    {
        remplir_le_jeu_d_essai();

        // 25 000 (Courses) - 1 000 (Mobilité dépassée) + 6 000 (Quotidien).
        // Borner chaque reste à 0 donnerait 31 000 : le dépassement de Mobilité serait caché.
        QCOMPARE(m_service->reste_a_depenser(le_15_novembre()), qint64(30000));
    }

    void une_autre_periode_a_ses_propres_chiffres()
    {
        remplir_le_jeu_d_essai();

        // Octobre 2026 : une seule operation tombe dans le mois, celle du 31 (7 000, categorie 1),
        // et aucune dans la categorie 2. Si la periode etait ignoree, on retrouverait les 37 000
        // de novembre — c'est le sens de ce cas.
        QCOMPARE(m_service->total_depenses(QDate(2026, 10, 15)), qint64(7000));

        // Les budgets, eux, ne dependent pas du mois : ce sont les memes plafonds, moins ce qui
        // a ete depense dans leurs categories pendant CETTE periode.
        //   Courses  50 000 - 7 000 = 43 000
        //   Mobilite  8 000 -     0 =  8 000
        //   Quotidien 40 000 - 7 000 = 33 000
        QCOMPARE(m_service->reste_a_depenser(QDate(2026, 10, 15)), qint64(84000));

        // Et la categorie la plus consommee d'octobre est Alimentation, avec 7 000 et non 25 000.
        QCOMPARE(m_service->categorie_la_plus_consommee(QDate(2026, 10, 15)).montant, qint64(7000));
    }

    // ---- agrégat 3 : catégorie la plus consommée -----------------------
    void la_categorie_la_plus_consommee_est_celle_du_plus_gros_total()
    {
        remplir_le_jeu_d_essai();

        const ServiceBudget::CategorieConsommee premiere =
            m_service->categorie_la_plus_consommee(le_15_novembre());
        // 25 000 contre 9 000 et 3 000 : Alimentation l'emporte.
        QCOMPARE(premiere.montant, qint64(25000));
        QCOMPARE(premiere.id, 1);
        QVERIFY2(!premiere.nom.isEmpty(), "le nom vient du depot des categories");
        QCOMPARE(premiere.nom, QStringLiteral("Alimentation"));
    }

    // ---- les trois cas de bord ----------------------------------------
    void sans_aucune_donnee_les_trois_chiffres_sont_nuls()
    {
        // Base vide : pas de transaction, pas de budget. Une page de tableau de bord s'ouvre
        // aussi sur une base neuve ; elle ne doit ni planter, ni afficher « Aucune dépense »
        // avec un montant.
        QCOMPARE(m_service->total_depenses(le_15_novembre()), qint64(0));
        QCOMPARE(m_service->reste_a_depenser(le_15_novembre()), qint64(0));
        const ServiceBudget::CategorieConsommee vide =
            m_service->categorie_la_plus_consommee(le_15_novembre());
        QCOMPARE(vide.id, 0);
        QCOMPARE(vide.montant, qint64(0));
        QVERIFY(vide.nom.isEmpty());
    }

    void une_date_invalide_ne_lit_pas_toute_la_base()
    {
        remplir_le_jeu_d_essai();

        // Sans cette garde, « borne absente » voudrait dire « toute l'histoire du compte » et
        // le tableau de bord afficherait des totaux d'une autre époque.
        QCOMPARE(m_service->total_depenses(QDate()), qint64(0));
        QCOMPARE(m_service->reste_a_depenser(QDate()), qint64(0));
        QCOMPARE(m_service->categorie_la_plus_consommee(QDate()).id, 0);
    }

    void sans_depot_de_categorie_le_nom_est_vide_mais_le_reste_est_juste()
    {
        // Un service construit sans le dépôt des catégories (les appelants d'avant S9a) doit
        // continuer de fonctionner : identifiant et montant restent justes, seul le nom manque.
        ServiceBudget sans_noms(m_depot_budget, m_depot_transaction, m_parametres, &m_gestionnaire);
        remplir_le_jeu_d_essai();

        const ServiceBudget::CategorieConsommee premiere =
            sans_noms.categorie_la_plus_consommee(le_15_novembre());
        QCOMPARE(premiere.id, 1);
        QCOMPARE(premiere.montant, qint64(25000));
        QVERIFY(premiere.nom.isEmpty());
    }
};

DECLARER_TEST(TestTableauDeBord)
#include "test_tableau_de_bord.moc"
