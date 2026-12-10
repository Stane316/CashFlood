// ----------------------------------------------------------------------------
// test_migration_v4.cpp
// Role    : la mise a niveau v3 -> v4 (etiquettes libres, BO-3, sprint 08) : base neuve,
//           base v3 vide, base v3 peuplee, migration deja appliquee, base plus recente,
//           chaine complete v1 -> v4, et 5 000 transactions.
// Module  : M1 (base) / BO-3   Auteur : Stane   Date : 13/12/2026
// Remarque: une base v3 est FABRIQUEE en partant d'une base v4 dont on retire les deux
//           tables neuves et dont on remet PRAGMA user_version a 3. Le schema obtenu est
//           alors exactement celui de la v3 (memes tables, memes colonnes, memes index) :
//           recopier 40 lignes de DDL figees aurait donne un deuxieme schema a maintenir,
//           qui aurait fini par diverger de celui du produit.
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QElapsedTimer>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QVariant>

#include "core/donnees/gestionnaire_base.h"
#include "registre_tests.h"

class TestMigrationV4 : public QObject
{
    Q_OBJECT

private:
    static qint64 compter(const QSqlDatabase &base, const QString &sql)
    {
        QSqlQuery requete(base);
        if (!requete.exec(sql) || !requete.next()) {
            return -1;
        }
        return requete.value(0).toLongLong();
    }

    static QString texte(const QSqlDatabase &base, const QString &sql)
    {
        QSqlQuery requete(base);
        if (!requete.exec(sql) || !requete.next()) {
            return QStringLiteral("(illisible)");
        }
        return requete.value(0).toString();
    }

    // Fabrique une base v3 dans un fichier : schema de la v3, donnees demandees, version 3.
    static bool creer_base_v3(const QString &chemin, int nombre_transactions)
    {
        {
            GestionnaireBase neuve;
            if (!neuve.ouvrir(chemin).est_succes()) {
                return false;
            }

            QSqlQuery requete(neuve.base());
            const QStringList donnees =
                QStringList()
                << QStringLiteral("INSERT INTO comptes (nom, solde_initial, ordre) "
                                  "VALUES ('Courant', 75000, 1)")
                << QStringLiteral("INSERT INTO comptes (nom, solde_initial, ordre) "
                                  "VALUES ('Épargne', 250000, 2)")
                << QStringLiteral("UPDATE categories SET couleur = '#ff9f0a' "
                                  "WHERE nom = 'Alimentation'")
                << QStringLiteral("INSERT INTO budgets (nom, plafond) VALUES ('Vie', 100000)")
                << QStringLiteral("INSERT INTO budget_categories (budget_id, categorie_id) "
                                  "VALUES (1, 1)");
            for (const QString &ordre : donnees) {
                if (!requete.exec(ordre)) {
                    qWarning() << "fabrication v3 :" << ordre << requete.lastError().text();
                    return false;
                }
            }

            // Les transactions : en UNE transaction SQL, sinon 5 000 insertions d'une ligne
            // prendraient des minutes (SQLite synchronise le disque a chaque commit).
            if (!requete.exec(QStringLiteral("BEGIN"))) {
                return false;
            }
            QSqlQuery insertion(neuve.base());
            if (!insertion.prepare(QStringLiteral(
                    "INSERT INTO transactions (compte_id, categorie_id, type, montant, "
                    "date_operation, description) "
                    "VALUES (1, 1, 'depense', ?, '2026-11-30', 'Courses')"))) {
                return false;
            }
            for (int i = 0; i < nombre_transactions; ++i) {
                insertion.addBindValue(100 + i);
                if (!insertion.exec()) {
                    qWarning() << "insertion en serie :" << insertion.lastError().text();
                    return false;
                }
            }
            if (!requete.exec(QStringLiteral("COMMIT"))) {
                return false;
            }

            // Redescente en v3 : on retire d’abord les tables v5, puis les deux tables du sprint 08.
            const QStringList retrait =
                QStringList()
                << QStringLiteral("DROP TABLE versements_epargne")
                << QStringLiteral("DROP TABLE objectifs_epargne")
                << QStringLiteral("DROP TABLE transaction_etiquettes")
                << QStringLiteral("DROP TABLE etiquettes")
                << QStringLiteral("PRAGMA user_version = 3");
            for (const QString &ordre : retrait) {
                if (!requete.exec(ordre)) {
                    qWarning() << "descente v3 :" << ordre << requete.lastError().text();
                    return false;
                }
            }
            requete.finish();
        }   // la base est fermee ici
        return true;
    }

private slots:
    void une_base_neuve_est_directement_en_v5()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        QCOMPARE(base.version_schema(), 5);
        // Les deux tables et leur index existent, et rien d'autre n'a ete cree en plus.
        QCOMPARE(compter(base.base(),
                         QStringLiteral("SELECT COUNT(*) FROM sqlite_master WHERE type = 'table' "
                                        "AND name IN ('etiquettes', 'transaction_etiquettes')")),
                 qint64(2));
        QCOMPARE(compter(base.base(),
                         QStringLiteral("SELECT COUNT(*) FROM sqlite_master WHERE type = 'index' "
                                        "AND name = 'idx_transaction_etiquettes_etiquette'")),
                 qint64(1));
    }

    void une_base_v3_vide_migre_sans_erreur()
    {
        QTemporaryDir dossier;
        QVERIFY(dossier.isValid());
        const QString chemin = dossier.filePath(QStringLiteral("v3_vide.db"));
        QVERIFY(creer_base_v3(chemin, 0));

        GestionnaireBase base;
        QVERIFY(base.ouvrir(chemin).est_succes());
        QCOMPARE(base.version_schema(), 5);
        QCOMPARE(compter(base.base(), QStringLiteral("SELECT COUNT(*) FROM etiquettes")), qint64(0));
        // Les neuf categories par defaut sont toujours la : la migration n'a rien recree.
        QCOMPARE(compter(base.base(), QStringLiteral("SELECT COUNT(*) FROM categories")),
                 qint64(9));
    }

    void une_base_v3_peuplee_ne_perd_rien()
    {
        QTemporaryDir dossier;
        QVERIFY(dossier.isValid());
        const QString chemin = dossier.filePath(QStringLiteral("v3_pleine.db"));
        QVERIFY(creer_base_v3(chemin, 25));

        GestionnaireBase base;
        QVERIFY(base.ouvrir(chemin).est_succes());
        QCOMPARE(base.version_schema(), 5);

        // Les nombres, d'abord : rien n'a disparu.
        QCOMPARE(compter(base.base(), QStringLiteral("SELECT COUNT(*) FROM comptes")), qint64(2));
        QCOMPARE(compter(base.base(), QStringLiteral("SELECT COUNT(*) FROM categories")),
                 qint64(9));
        QCOMPARE(compter(base.base(), QStringLiteral("SELECT COUNT(*) FROM transactions")),
                 qint64(25));
        QCOMPARE(compter(base.base(), QStringLiteral("SELECT COUNT(*) FROM budgets")), qint64(1));
        QCOMPARE(compter(base.base(), QStringLiteral("SELECT COUNT(*) FROM budget_categories")),
                 qint64(1));

        // Puis les valeurs EXACTES : une migration qui garde le nombre de lignes mais change
        // une couleur ou un solde serait un echec silencieux.
        QCOMPARE(texte(base.base(), QStringLiteral(
                                      "SELECT solde_initial FROM comptes WHERE nom = 'Courant'")),
                 QStringLiteral("75000"));
        QCOMPARE(texte(base.base(), QStringLiteral(
                                      "SELECT couleur FROM categories WHERE nom = 'Alimentation'")),
                 QStringLiteral("#ff9f0a"));
        QCOMPARE(texte(base.base(), QStringLiteral("SELECT plafond FROM budgets")),
                 QStringLiteral("100000"));
        QCOMPARE(texte(base.base(), QStringLiteral(
                                      "SELECT SUM(montant) FROM transactions")),
                 QStringLiteral("2800"));   // 25 x 100 + (0 + 1 + ... + 24)
        QCOMPARE(texte(base.base(), QStringLiteral(
                                      "SELECT ordre FROM categories WHERE nom = 'Divers'")),
                 QStringLiteral("1000000"));

        // Et les etiquettes sont utilisables tout de suite apres la migration.
        {
            QSqlQuery requete(base.base());
            QVERIFY(requete.exec(QStringLiteral(
                "INSERT INTO etiquettes (nom, couleur, ordre) VALUES ('Maison', '#ff9f0a', 1)")));
            QVERIFY(requete.exec(QStringLiteral(
                "INSERT INTO transaction_etiquettes (transaction_id, etiquette_id) VALUES (1, 1)")));
        }
        QCOMPARE(compter(base.base(),
                         QStringLiteral("SELECT COUNT(*) FROM transaction_etiquettes")),
                 qint64(1));
    }

    void une_base_deja_en_v4_ne_remigre_pas()
    {
        QTemporaryDir dossier;
        QVERIFY(dossier.isValid());
        const QString chemin = dossier.filePath(QStringLiteral("v4.db"));
        QVERIFY(creer_base_v3(chemin, 3));

        {
            GestionnaireBase premiere;
            QVERIFY(premiere.ouvrir(chemin).est_succes());
            QCOMPARE(premiere.version_schema(), 5);
            QSqlQuery requete(premiere.base());
            QVERIFY(requete.exec(QStringLiteral(
                "INSERT INTO etiquettes (nom, couleur, ordre) VALUES ('Projet', '#0a84ff', 1)")));
        }

        // Deuxieme ouverture : la migration ne doit PAS rejouer (CREATE TABLE echouerait),
        // et l'etiquette ecrite entre les deux doit etre toujours la.
        GestionnaireBase seconde;
        QVERIFY(seconde.ouvrir(chemin).est_succes());
        QCOMPARE(seconde.version_schema(), 5);
        QCOMPARE(compter(seconde.base(), QStringLiteral("SELECT COUNT(*) FROM etiquettes")),
                 qint64(1));
        QCOMPARE(compter(seconde.base(), QStringLiteral("SELECT COUNT(*) FROM transactions")),
                 qint64(3));
    }

    void une_base_plus_recente_est_refusee()
    {
        QTemporaryDir dossier;
        QVERIFY(dossier.isValid());
        const QString chemin = dossier.filePath(QStringLiteral("v6.db"));
        QVERIFY(creer_base_v3(chemin, 1));
        {
            GestionnaireBase provisoire;
            QVERIFY(provisoire.ouvrir(chemin).est_succes());
            QSqlQuery requete(provisoire.base());
            QVERIFY(requete.exec(QStringLiteral("PRAGMA user_version = 6")));
        }

        GestionnaireBase base;
        const Resultat resultat = base.ouvrir(chemin);
        QVERIFY(!resultat.est_succes());
        QVERIFY(resultat.message().contains(QStringLiteral("plus récente")));
    }

    void la_chaine_v1_v4_tient()
    {
        // Une base v1 minimale (celle d'avant la contrainte CHECK et avant l'ordre des
        // categories). Le DDL est fige ici, comme dans test_gestionnaire_base : un test de
        // migration doit decrire l'ancien schema, pas suivre le nouveau.
        QTemporaryDir dossier;
        QVERIFY(dossier.isValid());
        const QString chemin = dossier.filePath(QStringLiteral("v1.db"));
        {
            QSqlDatabase base = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"),
                                                          QStringLiteral("fabrication_v1_v4"));
            base.setDatabaseName(chemin);
            QVERIFY(base.open());
            QSqlQuery requete(base);
            const QStringList ordres =
                QStringList()
                << QStringLiteral("CREATE TABLE comptes (id INTEGER PRIMARY KEY AUTOINCREMENT, "
                                  "nom TEXT NOT NULL UNIQUE COLLATE NOCASE, "
                                  "solde_initial INTEGER NOT NULL DEFAULT 0, "
                                  "ordre INTEGER NOT NULL, "
                                  "cree_le TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)")
                << QStringLiteral("CREATE TABLE categories (id INTEGER PRIMARY KEY AUTOINCREMENT, "
                                  "nom TEXT NOT NULL UNIQUE COLLATE NOCASE, "
                                  "est_systeme INTEGER NOT NULL DEFAULT 0, "
                                  "couleur TEXT NOT NULL DEFAULT '')")
                << QStringLiteral("CREATE TABLE transactions (id INTEGER PRIMARY KEY "
                                  "AUTOINCREMENT, compte_id INTEGER NOT NULL REFERENCES comptes(id) "
                                  "ON DELETE CASCADE, categorie_id INTEGER NOT NULL REFERENCES "
                                  "categories(id) ON DELETE RESTRICT, type TEXT NOT NULL "
                                  "CHECK (type IN ('revenu', 'depense')), montant INTEGER NOT NULL "
                                  "CHECK (montant > 0), date_operation TEXT NOT NULL, "
                                  "description TEXT NOT NULL DEFAULT '', cree_le TEXT NOT NULL "
                                  "DEFAULT CURRENT_TIMESTAMP, modifie_le TEXT NOT NULL "
                                  "DEFAULT CURRENT_TIMESTAMP)")
                << QStringLiteral("CREATE TABLE budgets (id INTEGER PRIMARY KEY AUTOINCREMENT, "
                                  "nom TEXT NOT NULL, plafond INTEGER NOT NULL "
                                  "CHECK (plafond > 0), cree_le TEXT NOT NULL "
                                  "DEFAULT CURRENT_TIMESTAMP)")
                << QStringLiteral("CREATE TABLE budget_categories (budget_id INTEGER NOT NULL "
                                  "REFERENCES budgets(id) ON DELETE CASCADE, categorie_id INTEGER "
                                  "NOT NULL REFERENCES categories(id) ON DELETE CASCADE, "
                                  "PRIMARY KEY (budget_id, categorie_id))")
                << QStringLiteral("CREATE TABLE parametres (cle TEXT PRIMARY KEY, "
                                  "valeur TEXT NOT NULL)")
                << QStringLiteral("CREATE INDEX idx_transactions_date "
                                  "ON transactions(date_operation)")
                << QStringLiteral("CREATE INDEX idx_transactions_compte "
                                  "ON transactions(compte_id)")
                << QStringLiteral("CREATE INDEX idx_transactions_categorie "
                                  "ON transactions(categorie_id)")
                << QStringLiteral("CREATE INDEX idx_budget_categories_categorie "
                                  "ON budget_categories(categorie_id)")
                << QStringLiteral("INSERT INTO comptes (nom, ordre) VALUES ('Wave', 1)")
                << QStringLiteral("INSERT INTO categories (nom) VALUES ('Transport')")
                << QStringLiteral("INSERT INTO categories (nom, est_systeme) "
                                  "VALUES ('Divers', 1)")
                << QStringLiteral("INSERT INTO transactions (compte_id, categorie_id, type, "
                                  "montant, date_operation, description) "
                                  "VALUES (1, 1, 'depense', 1500, '2026-11-20', 'Courses')")
                << QStringLiteral("PRAGMA user_version = 1");
            for (const QString &ordre : ordres) {
                QVERIFY2(requete.exec(ordre), qPrintable(ordre + QStringLiteral(" : ")
                                                         + requete.lastError().text()));
            }
            requete.finish();
            base.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("fabrication_v1_v4"));

        GestionnaireBase base;
        QVERIFY(base.ouvrir(chemin).est_succes());
        // v1 -> v2 -> v3 -> v4 : la version finale est celle du code.
        QCOMPARE(base.version_schema(), 5);
        QCOMPARE(compter(base.base(), QStringLiteral("SELECT COUNT(*) FROM transactions")),
                 qint64(1));
        QCOMPARE(texte(base.base(), QStringLiteral(
                                      "SELECT montant FROM transactions")),
                 QStringLiteral("1500"));
        // Les deux tables du sprint 08 sont la, et vides.
        QCOMPARE(compter(base.base(), QStringLiteral("SELECT COUNT(*) FROM etiquettes")),
                 qint64(0));
    }

    void cinq_mille_transactions_migrent()
    {
        QTemporaryDir dossier;
        QVERIFY(dossier.isValid());
        const QString chemin = dossier.filePath(QStringLiteral("v3_5000.db"));
        QVERIFY(creer_base_v3(chemin, 5000));

        // On chronometre UNIQUEMENT l'ouverture (donc la migration) : c'est le chiffre que
        // la fiche demande de rapporter.
        GestionnaireBase base;
        QElapsedTimer chronometre;
        chronometre.start();
        const Resultat resultat = base.ouvrir(chemin);
        const qint64 millisecondes = chronometre.elapsed();
        qInfo("%s", qPrintable(QStringLiteral("Migration v3 -> v5 de 5 000 transactions : %1 ms")
                                  .arg(millisecondes)));

        QVERIFY(resultat.est_succes());
        QCOMPARE(base.version_schema(), 5);
        // Aucune transaction perdue, et la somme est exactement celle d'avant.
        QCOMPARE(compter(base.base(), QStringLiteral("SELECT COUNT(*) FROM transactions")),
                 qint64(5000));
        QCOMPARE(texte(base.base(), QStringLiteral("SELECT SUM(montant) FROM transactions")),
                 QString::number(qint64(5000) * 100 + qint64(4999) * 5000 / 2));
        // Une migration purement additive doit rester rapide : 5 000 lignes ne sont pas
        // relues, seules deux tables sont creees. Le seuil est large (5 s) : c'est un garde-
        // fou contre une migration qui se mettrait a reconstruire une table par erreur.
        QVERIFY2(millisecondes < 5000, "les migrations v4 et v5 sont additives : elle doit etre "
                                       "quasi instantanee, meme sur 5 000 transactions");
    }
};

DECLARER_TEST(TestMigrationV4)
#include "test_migration_v4.moc"
