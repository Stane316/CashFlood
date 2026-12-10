#include <QtTest>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include "core/donnees/gestionnaire_base.h"
#include "registre_tests.h"

class TestMigrationV5 : public QObject
{
    Q_OBJECT
private:
    static qint64 nombre(const QSqlDatabase &db, const QString &sql)
    {
        QSqlQuery q(db);
        return q.exec(sql) && q.next() ? q.value(0).toLongLong() : -1;
    }

    static bool fabriquer_v4_peuplee(const QString &chemin)
    {
        GestionnaireBase base;
        if (!base.ouvrir(chemin).est_succes()) return false;
        QSqlQuery q(base.base());
        const QStringList sql = QStringList()
            << QStringLiteral("INSERT INTO comptes (nom, solde_initial, ordre) VALUES ('Courant', 76500, 1)")
            << QStringLiteral("INSERT INTO transactions (compte_id, categorie_id, type, montant, date_operation, description) "
                              "VALUES (1, 1, 'depense', 1250, '2026-11-20', 'Dépense conservée')")
            << QStringLiteral("INSERT INTO etiquettes (nom, couleur, ordre) VALUES ('Maison', '#4f46e5', 1)")
            << QStringLiteral("INSERT INTO transaction_etiquettes (transaction_id, etiquette_id) VALUES (1, 1)")
            << QStringLiteral("DROP TABLE versements_epargne")
            << QStringLiteral("DROP TABLE objectifs_epargne")
            << QStringLiteral("PRAGMA user_version = 4");
        for (const QString &statement : sql) {
            if (!q.exec(statement)) {
                qWarning() << "Fixture v4:" << statement << q.lastError().text();
                return false;
            }
        }
        return base.version_schema() == 4;
    }

private slots:
    void base_v4_peuplee_migre_sans_perte()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("base_v4.db"));
        QVERIFY(fabriquer_v4_peuplee(path));

        GestionnaireBase base;
        QVERIFY2(base.ouvrir(path).est_succes(), "v4 populated database should migrate");
        QCOMPARE(base.version_schema(), 5);
        QCOMPARE(nombre(base.base(), QStringLiteral("SELECT COUNT(*) FROM comptes")), qint64(1));
        QCOMPARE(nombre(base.base(), QStringLiteral("SELECT COUNT(*) FROM transactions")), qint64(1));
        QCOMPARE(nombre(base.base(), QStringLiteral("SELECT SUM(montant) FROM transactions")), qint64(1250));
        QCOMPARE(nombre(base.base(), QStringLiteral("SELECT COUNT(*) FROM etiquettes")), qint64(1));
        QCOMPARE(nombre(base.base(), QStringLiteral("SELECT COUNT(*) FROM transaction_etiquettes")), qint64(1));
        QCOMPARE(nombre(base.base(), QStringLiteral("SELECT COUNT(*) FROM objectifs_epargne")), qint64(0));
        QCOMPARE(nombre(base.base(), QStringLiteral("SELECT COUNT(*) FROM versements_epargne")), qint64(0));
        QCOMPARE(nombre(base.base(), QStringLiteral("SELECT COUNT(*) FROM sqlite_master WHERE type='index' "
                                                        "AND name IN ('idx_objectifs_epargne_echeance', "
                                                        "'idx_versements_epargne_objectif_date')")), qint64(2));
        QCOMPARE(nombre(base.base(), QStringLiteral("SELECT COUNT(*) FROM pragma_foreign_key_check")), qint64(0));

        QSqlQuery description(base.base());
        QVERIFY(description.exec(QStringLiteral("SELECT description FROM transactions WHERE id=1")));
        QVERIFY(description.next());
        QCOMPARE(description.value(0).toString(), QStringLiteral("Dépense conservée"));
    }

    void migration_v5_idempotente_a_la_reouverture()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("base_v4.db"));
        QVERIFY(fabriquer_v4_peuplee(path));
        {
            GestionnaireBase base;
            QVERIFY(base.ouvrir(path).est_succes());
            QSqlQuery q(base.base());
            QVERIFY(q.exec(QStringLiteral("INSERT INTO objectifs_epargne "
                "(nom, montant_cible_cents, date_creation) VALUES ('Voyage', 300000, '2026-11-30')")));
        }
        GestionnaireBase reopened;
        QVERIFY(reopened.ouvrir(path).est_succes());
        QCOMPARE(reopened.version_schema(), 5);
        QCOMPARE(nombre(reopened.base(), QStringLiteral("SELECT COUNT(*) FROM objectifs_epargne")), qint64(1));
        QCOMPARE(nombre(reopened.base(), QStringLiteral("SELECT COUNT(*) FROM transactions")), qint64(1));
    }

    void echec_de_creation_v5_roule_toute_la_migration()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("base_v4_incoherente.db"));
        QVERIFY(fabriquer_v4_peuplee(path));
        {
            const QString name = QStringLiteral("fixture_conflict_v5");
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
            db.setDatabaseName(path);
            QVERIFY(db.open());
            QSqlQuery q(db);
            QVERIFY(q.exec(QStringLiteral("CREATE TABLE objectifs_epargne (id INTEGER)")));
            db.close();
            db = QSqlDatabase();
            QSqlDatabase::removeDatabase(name);
        }
        GestionnaireBase base;
        const Resultat result = base.ouvrir(path);
        QVERIFY(!result.est_succes());
        // L'ouverture échouée ferme la connexion; lecture brute confirme que l'étape n'a pas
        // avancé le numéro ni laissé la table des versements à moitié créée.
        const QString name = QStringLiteral("fixture_check_rollback");
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
        db.setDatabaseName(path);
        QVERIFY(db.open());
        QCOMPARE(nombre(db, QStringLiteral("PRAGMA user_version")), qint64(4));
        QCOMPARE(nombre(db, QStringLiteral("SELECT COUNT(*) FROM sqlite_master WHERE type='table' "
                                              "AND name='versements_epargne'")), qint64(0));
        db.close();
        db = QSqlDatabase();
        QSqlDatabase::removeDatabase(name);
    }
};

DECLARER_TEST(TestMigrationV5)
#include "test_migration_v5.moc"
