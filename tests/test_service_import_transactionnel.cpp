// ----------------------------------------------------------------------------
// test_service_import_transactionnel.cpp
// Contrat S14 : lot atomique et notifications regroupées via ServiceTransaction.
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QSqlQuery>

#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/services/service_transaction.h"
#include "registre_tests.h"

class TestServiceImportTransactionnel : public QObject
{
    Q_OBJECT
private:
    GestionnaireBase *base = nullptr;
    DepotCompte *depot_compte = nullptr;
    DepotCategorie *depot_categorie = nullptr;
    DepotTransaction *depot_transaction = nullptr;
    ServiceTransaction *service = nullptr;
    int compte_id = 0;

    Transaction operation(int montant, const QString &description = QStringLiteral("test")) const
    {
        Transaction t;
        t.compte_id = compte_id;
        t.categorie_id = 1;
        t.type = TypeTransaction::depense;
        t.montant = montant;
        t.date_operation = QDate(2026, 11, 30);
        t.description = description;
        return t;
    }

    int nombre_transactions() const
    {
        return depot_transaction->lister(FiltreTransactions()).size();
    }

private slots:
    void init()
    {
        base = new GestionnaireBase;
        QVERIFY(base->ouvrir(QStringLiteral(":memory:")).est_succes());
        depot_compte = new DepotCompte(base);
        depot_categorie = new DepotCategorie(base);
        depot_transaction = new DepotTransaction(base);
        service = new ServiceTransaction(depot_transaction, depot_compte, depot_categorie,
                                         nullptr, base);
        Compte compte;
        compte.nom = QStringLiteral("Wave");
        compte.ordre = 1;
        compte_id = depot_compte->inserer(compte);
        QVERIFY(compte_id > 0);
    }

    void cleanup()
    {
        delete service;
        delete depot_transaction;
        delete depot_categorie;
        delete depot_compte;
        delete base;
        service = nullptr;
        depot_transaction = nullptr;
        depot_categorie = nullptr;
        depot_compte = nullptr;
        base = nullptr;
    }

    void lot_valide_est_commis_avec_un_seul_signal()
    {
        QSignalSpy spy(service, &ServiceTransaction::transactions_modifiees);
        const Resultat r = service->ajouter_lot(QList<Transaction>()
                                                << operation(100) << operation(200));
        QVERIFY(r.est_succes());
        QCOMPARE(r.id_cree(), qint64(2));
        QCOMPARE(nombre_transactions(), 2);
        QCOMPARE(spy.count(), 1);
    }

    void validation_invalide_avant_ecriture_ne_laisse_aucune_ligne()
    {
        QSignalSpy spy(service, &ServiceTransaction::transactions_modifiees);
        Transaction invalide = operation(0);
        const Resultat r = service->ajouter_lot(QList<Transaction>()
                                                << operation(100) << invalide);
        QVERIFY(!r.est_succes());
        QCOMPARE(nombre_transactions(), 0);
        QCOMPARE(spy.count(), 0);
    }

    void echec_sql_au_milieu_annule_le_prefixe_du_lot()
    {
        QSignalSpy spy(service, &ServiceTransaction::transactions_modifiees);
        QSqlQuery trigger(base->base());
        QVERIFY(trigger.exec(QStringLiteral(
            "CREATE TRIGGER forcer_echec_import BEFORE INSERT ON transactions "
            "WHEN NEW.description = 'echec' BEGIN SELECT RAISE(ABORT, 'test'); END")));
        trigger.finish();
        const Resultat r = service->ajouter_lot(QList<Transaction>()
                                                << operation(100) << operation(200, QStringLiteral("echec")));
        QVERIFY(!r.est_succes());
        QCOMPARE(nombre_transactions(), 0);
        QCOMPARE(spy.count(), 0);
        QVERIFY(base->base().isOpen()); // la connexion reste ouverte après rollback
    }

    void import_progressif_peut_etre_annule_sans_laisser_de_prefixe()
    {
        QSignalSpy spy(service, &ServiceTransaction::transactions_modifiees);
        QVERIFY(service->commencer_import_lot(QList<Transaction>()
                                               << operation(10) << operation(20) << operation(30))
                    .est_succes());
        bool termine = true;
        QVERIFY(service->continuer_import_lot(1, &termine).est_succes());
        QVERIFY(!termine);
        QVERIFY(service->import_lot_actif());
        QVERIFY(service->annuler_import_lot().est_succes());
        QVERIFY(!service->import_lot_actif());
        QCOMPARE(nombre_transactions(), 0);
        QCOMPARE(spy.count(), 0);
    }

    void import_progressif_ne_signale_qu_apres_commit()
    {
        QSignalSpy spy(service, &ServiceTransaction::transactions_modifiees);
        QVERIFY(service->commencer_import_lot(QList<Transaction>()
                                               << operation(10) << operation(20) << operation(30))
                    .est_succes());
        bool termine = false;
        QVERIFY(service->continuer_import_lot(2, &termine).est_succes());
        QVERIFY(!termine);
        QCOMPARE(spy.count(), 0);
        const Resultat fin = service->continuer_import_lot(2, &termine);
        QVERIFY(fin.est_succes());
        QVERIFY(termine);
        QCOMPARE(fin.id_cree(), qint64(3));
        QCOMPARE(spy.count(), 1);
        QCOMPARE(nombre_transactions(), 3);
    }

    void service_sans_gestionnaire_refuse_le_lot()
    {
        ServiceTransaction sans_lot(depot_transaction, depot_compte, depot_categorie);
        const Resultat r = sans_lot.ajouter_lot(QList<Transaction>() << operation(100));
        QVERIFY(!r.est_succes());
        QCOMPARE(nombre_transactions(), 0);
    }
};

DECLARER_TEST(TestServiceImportTransactionnel)
#include "test_service_import_transactionnel.moc"
