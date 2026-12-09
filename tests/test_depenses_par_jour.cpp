// ----------------------------------------------------------------------------
// test_depenses_par_jour.cpp
// Rôle : vérifie l'agrégat journalier et le temps local sur 5 000 opérations.
// Module : S10 (N-3)   Auteur : équipe Ca$hfl00d
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QElapsedTimer>
#include <QSqlQuery>
#include "core/donnees/gestionnaire_base.h"
#include "core/donnees/depot_transaction.h"
#include "registre_tests.h"

class TestDepensesParJour : public QObject
{
    Q_OBJECT
private slots:
    void bornes_types_jours_vides_et_erreurs()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        QSqlQuery sql(base.base());
        QVERIFY(sql.exec(QStringLiteral("INSERT INTO comptes (nom, ordre) VALUES ('Test', 1)")));
        DepotTransaction depot(&base);
        Transaction t;
        t.compte_id = 1; t.categorie_id = 1; t.montant = 500;
        t.date_operation = QDate(2026, 11, 12);
        QVERIFY(depot.inserer(t) > 0);
        t.montant = 800; QVERIFY(depot.inserer(t) > 0);
        t.type = TypeTransaction::revenu; t.montant = 9000; QVERIFY(depot.inserer(t) > 0);
        t.type = TypeTransaction::depense; t.date_operation = QDate(2026, 11, 14);
        QVERIFY(depot.inserer(t) > 0);
        QList<DepenseJour> jours;
        QVERIFY(depot.depenses_par_jour(QDate(2026,11,12), QDate(2026,11,13), &jours));
        QCOMPARE(jours.size(), 1);
        QCOMPARE(jours.first().date, QDate(2026,11,12));
        QCOMPARE(jours.first().montant, qint64(1300));
        QCOMPARE(jours.first().nombre, 2);
        QList<ActiviteJour> groupes;
        QVERIFY(depot.activites_par_jour(QDate(2026,11,12), QDate(2026,11,13), &groupes));
        QCOMPARE(groupes.size(), 2);
        qint64 depenses = 0, revenus = 0;
        for (const ActiviteJour &g : groupes) {
            QVERIFY(!g.categorie_nom.isEmpty());
            if (g.type == TypeTransaction::depense) { depenses += g.montant; }
            else { revenus += g.montant; }
        }
        QCOMPARE(depenses, qint64(1300)); QCOMPARE(revenus, qint64(9000));
        QVERIFY(depot.depenses_par_jour(QDate(2026,11,13), QDate(2026,11,13), &jours));
        QVERIFY(jours.isEmpty());
        QVERIFY(!depot.depenses_par_jour(QDate(2026,11,14), QDate(2026,11,13), &jours));
        QVERIFY(!depot.depenses_par_jour(QDate(), QDate(2026,11,13), &jours));
        QVERIFY(!depot.depenses_par_jour(QDate(2026,11,12), QDate(2026,11,13), nullptr));
    }
    void performance_cinq_mille_operations()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        QSqlQuery sql(base.base());
        QVERIFY(sql.exec(QStringLiteral("INSERT INTO comptes (nom, ordre) VALUES ('Test', 1)")));
        QVERIFY(base.commencer());
        QVERIFY(sql.prepare(QStringLiteral("INSERT INTO transactions "
            "(compte_id, categorie_id, type, montant, date_operation, description) "
            "VALUES (1, 1, 'depense', 100, ?, '')")));
        for (int i = 0; i < 5000; ++i) {
            sql.bindValue(0, QDate(2026,1,1).addDays(i % 365).toString(Qt::ISODate));
            QVERIFY(sql.exec());
        }
        sql.finish(); QVERIFY(base.valider());
        DepotTransaction depot(&base);
        QList<DepenseJour> jours;
        QElapsedTimer chrono; chrono.start();
        QVERIFY(depot.depenses_par_jour(QDate(2026,1,1), QDate(2026,12,31), &jours));
        const qint64 duree = chrono.elapsed();
        qInfo() << "Agrégation 5000 opérations en mémoire (ms) :" << duree;
        QVERIFY(duree < 100);
        QCOMPARE(jours.size(), 365);
        qint64 total = 0; int nombre = 0;
        for (const DepenseJour &jour : jours) { total += jour.montant; nombre += jour.nombre; }
        QCOMPARE(total, qint64(500000)); QCOMPARE(nombre, 5000);
        QList<ActiviteJour> groupes;
        chrono.restart();
        QVERIFY(depot.activites_par_jour(QDate(2026,1,1), QDate(2026,12,31), &groupes));
        const qint64 duree_groupes = chrono.elapsed();
        qInfo() << "Lecture commune 5000 opérations en mémoire (ms) :" << duree_groupes;
        QVERIFY(duree_groupes < 100);
        QCOMPARE(groupes.size(), 365);
        qint64 total_groupes = 0;
        for (const ActiviteJour &groupe : groupes) { total_groupes += groupe.montant; }
        QCOMPARE(total_groupes, qint64(500000));
    }
};
DECLARER_TEST(TestDepensesParJour)
#include "test_depenses_par_jour.moc"
