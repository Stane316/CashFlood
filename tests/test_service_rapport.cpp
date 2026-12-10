#include <QtTest>
#include <QSqlQuery>
#include "core/donnees/depot_budget.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_parametre.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/modele/transaction.h"
#include "core/formatage_montant.h"
#include "core/services/service_budget.h"
#include "core/services/service_parametres.h"
#include "core/services/service_rapport.h"
#include "registre_tests.h"

class TestServiceRapport : public QObject
{
    Q_OBJECT
private:
    GestionnaireBase m_base;
    DepotBudget *m_depot_budget = nullptr;
    DepotCategorie *m_depot_categorie = nullptr;
    DepotParametre *m_depot_parametres = nullptr;
    DepotTransaction *m_depot_transactions = nullptr;
    ServiceParametres *m_parametres = nullptr;
    ServiceBudget *m_budgets = nullptr;
    ServiceRapport *m_service = nullptr;
    int m_compte = 0;

    void transaction(TypeTransaction type, qint64 montant, int categorie, const QDate &date)
    {
        Transaction t;
        t.compte_id = m_compte;
        t.categorie_id = categorie;
        t.type = type;
        t.montant = montant;
        t.date_operation = date;
        QVERIFY(m_depot_transactions->inserer(t) > 0);
    }

private slots:
    void init()
    {
        QVERIFY(m_base.ouvrir(QStringLiteral(":memory:")).est_succes());
        QSqlQuery q(m_base.base());
        QVERIFY(q.exec(QStringLiteral("INSERT INTO comptes(nom,ordre) VALUES('Rapport',1)")));
        m_compte = q.lastInsertId().toInt();
        m_depot_budget = new DepotBudget(&m_base);
        m_depot_categorie = new DepotCategorie(&m_base);
        m_depot_parametres = new DepotParametre(&m_base);
        m_depot_transactions = new DepotTransaction(&m_base);
        m_parametres = new ServiceParametres(m_depot_parametres);
        m_budgets = new ServiceBudget(m_depot_budget, m_depot_transactions,
                                      m_parametres, &m_base, m_depot_categorie);
        m_service = new ServiceRapport(m_budgets);
    }

    void cleanup()
    {
        delete m_service;
        delete m_budgets;
        delete m_parametres;
        delete m_depot_transactions;
        delete m_depot_parametres;
        delete m_depot_categorie;
        delete m_depot_budget;
        m_base.fermer();
    }

private slots:
    void periode_et_kpi_reprennent_les_agregats_et_variations()
    {
        transaction(TypeTransaction::revenu, 200000, 4, QDate(2026, 11, 10));
        transaction(TypeTransaction::depense, 60000, 1, QDate(2026, 11, 12));
        transaction(TypeTransaction::revenu, 100000, 4, QDate(2026, 10, 10));
        transaction(TypeTransaction::depense, 30000, 1, QDate(2026, 10, 12));
        QVERIFY(m_budgets->creer(QStringLiteral("Alimentation"), 100000,
                                 QList<int>() << 1).est_succes());

        DonneesRapport r;
        QString erreur;
        QVERIFY2(m_service->construire(QDate(2026, 11, 18), &r, &erreur), qPrintable(erreur));
        QCOMPARE(r.periode.debut(), QDate(2026, 11, 1));
        QCOMPARE(r.periode.fin(), QDate(2026, 11, 30));
        QCOMPARE(r.courant.revenus, qint64(200000));
        QCOMPARE(r.courant.depenses, qint64(60000));
        QCOMPARE(r.courant.flux_net(), qint64(140000));
        QCOMPARE(r.budget_restant, qint64(40000));
        QVERIFY(r.comparaison_disponible);
        QCOMPARE(r.variation_revenus, QStringLiteral("100 % de plus que la période précédente"));
        QCOMPARE(r.variation_depenses, QStringLiteral("100 % de plus que la période précédente"));
        QCOMPARE(r.variation_flux, QStringLiteral("Période précédente : %1")
                                      .arg(formater_montant(70000)));
        QCOMPARE(r.budgets.size(), 1);
        QCOMPARE(r.budgets.first().pourcentage, 60);
    }

    void cycle_budgetaire_non_calendaire_est_respecte()
    {
        QVERIFY(m_parametres->definir_jour_debut_mois(15).est_succes());
        transaction(TypeTransaction::revenu, 50000, 4, QDate(2026, 11, 14));
        transaction(TypeTransaction::revenu, 90000, 4, QDate(2026, 11, 15));
        transaction(TypeTransaction::depense, 10000, 1, QDate(2026, 11, 20));

        DonneesRapport r;
        QString erreur;
        QVERIFY2(m_service->construire(QDate(2026, 11, 20), &r, &erreur), qPrintable(erreur));
        QCOMPARE(r.periode.debut(), QDate(2026, 11, 15));
        QCOMPARE(r.periode.fin(), QDate(2026, 12, 14));
        QCOMPARE(r.courant.revenus, qint64(90000));
        QCOMPARE(r.precedent.revenus, qint64(50000));
        QCOMPARE(r.courant.depenses, qint64(10000));
    }

    void periode_vide_n_est_pas_une_erreur_et_aucun_pourcentage_n_est_invente()
    {
        DonneesRapport r;
        QString erreur;
        QVERIFY2(m_service->construire(QDate(2026, 11, 15), &r, &erreur), qPrintable(erreur));
        QVERIFY(r.courant.est_vide());
        QVERIFY(!r.comparaison_disponible);
        QVERIFY(r.variation_revenus.isEmpty());
        QVERIFY(r.categories.isEmpty());
        QVERIFY(r.budgets.isEmpty());
        QCOMPARE(r.budget_restant, qint64(0));
    }

    void les_listes_categories_et_budgets_sont_bornees_a_cinq()
    {
        for (int i = 1; i <= 6; ++i) {
            transaction(TypeTransaction::depense, i * 1000, i, QDate(2026, 11, i));
            QVERIFY(m_budgets->creer(QStringLiteral("Budget %1").arg(i), i * 2000,
                                     QList<int>() << i).est_succes());
        }
        DonneesRapport r;
        QString erreur;
        QVERIFY2(m_service->construire(QDate(2026, 11, 15), &r, &erreur), qPrintable(erreur));
        QCOMPARE(r.nombre_categories, 6);
        QCOMPARE(r.categories.size(), 5);
        QCOMPARE(r.autres_categories, 1);
        QCOMPARE(r.nombre_budgets, 6);
        QCOMPARE(r.budgets.size(), 5);
        QCOMPARE(r.autres_budgets, 1);
        QCOMPARE(r.categories.first().montant, qint64(6000));
        QCOMPARE(r.budgets.first().consomme, qint64(6000));
    }

    void une_erreur_de_lecture_n_est_pas_presentee_comme_un_mois_vide()
    {
        QSqlQuery q(m_base.base());
        QVERIFY(q.exec(QStringLiteral("ALTER TABLE transactions RENAME TO transactions_indisponibles")));
        DonneesRapport r;
        QString erreur;
        QVERIFY(!m_service->construire(QDate(2026, 11, 15), &r, &erreur));
        QVERIFY(!erreur.isEmpty());
    }
};

DECLARER_TEST(TestServiceRapport)

#include "test_service_rapport.moc"
