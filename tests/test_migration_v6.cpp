#include <QtTest>
#include <QSqlQuery>
#include <QTemporaryDir>
#include "core/donnees/gestionnaire_base.h"
#include "registre_tests.h"

class TestMigrationV6 : public QObject
{
    Q_OBJECT
private:
    static qint64 valeur(const QSqlDatabase &db, const QString &sql)
    { QSqlQuery q(db); return q.exec(sql) && q.next() ? q.value(0).toLongLong() : -1; }
private slots:
    void une_base_v5_peuplee_migre_sans_perte()
    {
        QTemporaryDir dir; QVERIFY(dir.isValid()); const QString path=dir.filePath(QStringLiteral("v5.db"));
        {
            GestionnaireBase base; QVERIFY(base.ouvrir(path).est_succes()); QSqlQuery q(base.base());
            QVERIFY(q.exec(QStringLiteral("INSERT INTO comptes(nom,solde_initial,ordre) VALUES('Courant',5000,1)")));
            QVERIFY(q.exec(QStringLiteral("INSERT INTO transactions(compte_id,categorie_id,type,montant,date_operation,description) VALUES(1,1,'depense',1250,'2026-11-30','Ancienne opération')")));
            QVERIFY(q.exec(QStringLiteral("INSERT INTO objectifs_epargne(nom,montant_cible_cents,date_creation) VALUES('Projet',100000,'2026-11-30')")));
            // Reconstitue une v5 : les nouvelles tables/colonnes ne sont pas nécessaires pour
            // l'état patrimonial; la migration doit ajouter v6 sans retoucher les lignes.
            QVERIFY(q.exec(QStringLiteral("PRAGMA foreign_keys=OFF")));
            QVERIFY(q.exec(QStringLiteral("DROP INDEX idx_transactions_date")));
            QVERIFY(q.exec(QStringLiteral("DROP INDEX idx_transactions_compte")));
            QVERIFY(q.exec(QStringLiteral("DROP INDEX idx_transactions_categorie")));
            QVERIFY(q.exec(QStringLiteral("CREATE TABLE transactions_v5 (id INTEGER PRIMARY KEY AUTOINCREMENT, compte_id INTEGER NOT NULL REFERENCES comptes(id) ON DELETE CASCADE, categorie_id INTEGER NOT NULL REFERENCES categories(id) ON DELETE RESTRICT, type TEXT NOT NULL CHECK(type IN ('revenu','depense')), montant INTEGER NOT NULL CHECK(montant>0), date_operation TEXT NOT NULL, description TEXT NOT NULL DEFAULT '', cree_le TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, modifie_le TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)")));
            QVERIFY(q.exec(QStringLiteral("INSERT INTO transactions_v5(id,compte_id,categorie_id,type,montant,date_operation,description,cree_le,modifie_le) SELECT id,compte_id,categorie_id,type,montant,date_operation,description,cree_le,modifie_le FROM transactions")));
            QVERIFY(q.exec(QStringLiteral("DROP TABLE transactions")));
            QVERIFY(q.exec(QStringLiteral("ALTER TABLE transactions_v5 RENAME TO transactions")));
            QVERIFY(q.exec(QStringLiteral("CREATE INDEX idx_transactions_date ON transactions(date_operation)")));
            QVERIFY(q.exec(QStringLiteral("CREATE INDEX idx_transactions_compte ON transactions(compte_id)")));
            QVERIFY(q.exec(QStringLiteral("CREATE INDEX idx_transactions_categorie ON transactions(categorie_id)")));
            QVERIFY(q.exec(QStringLiteral("DROP INDEX idx_recurrences_actif_debut")));
            QVERIFY(q.exec(QStringLiteral("DROP TABLE recurrences")));
            QVERIFY(q.exec(QStringLiteral("PRAGMA user_version=5")));
        }
        GestionnaireBase migree; QVERIFY2(migree.ouvrir(path).est_succes(), "v5 -> v6 doit réussir");
        QCOMPARE(migree.version_schema(),6);
        QCOMPARE(valeur(migree.base(),QStringLiteral("SELECT COUNT(*) FROM transactions")),qint64(1));
        QCOMPARE(valeur(migree.base(),QStringLiteral("SELECT montant FROM transactions WHERE id=1")),qint64(1250));
        QCOMPARE(valeur(migree.base(),QStringLiteral("SELECT COUNT(*) FROM objectifs_epargne")),qint64(1));
        QSqlQuery q(migree.base()); QVERIFY(q.exec(QStringLiteral("SELECT recurrence_id,echeance FROM transactions WHERE id=1"))); QVERIFY(q.next()); QVERIFY(q.value(0).isNull()); QVERIFY(q.value(1).isNull());
        QCOMPARE(valeur(migree.base(),QStringLiteral("SELECT COUNT(*) FROM pragma_foreign_key_check")),qint64(0));
        QCOMPARE(valeur(migree.base(),QStringLiteral("SELECT COUNT(*) FROM sqlite_master WHERE type='index' AND name='uq_transactions_recurrence_echeance'")),qint64(1));
    }
    void schema_neuf_est_v6_et_colonnes_nullable()
    {
        GestionnaireBase base; QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes()); QCOMPARE(base.version_schema(),6);
        QSqlQuery q(base.base()); QVERIFY(q.exec(QStringLiteral("PRAGMA table_info(transactions)")));
        bool recurrence=false,echeance=false; while(q.next()) { if(q.value(1).toString()==QStringLiteral("recurrence_id")) recurrence=q.value(3).toInt()==0; if(q.value(1).toString()==QStringLiteral("echeance")) echeance=q.value(3).toInt()==0; }
        QVERIFY(recurrence); QVERIFY(echeance);
    }
};
DECLARER_TEST(TestMigrationV6)
#include "test_migration_v6.moc"
