// ----------------------------------------------------------------------------
// test_gestionnaire_base.cpp
// Rôle    : la base elle-meme : schema v3, migrations, sauvegarde et reinitialisation.
// Module  : M1 (base), RT-13
// Auteur  : Stane            Date : 26/11/2026
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QSqlError>
#include <QSqlQuery>
#include <QFile>
#include <QTemporaryDir>
#include "core/donnees/gestionnaire_base.h"
#include "registre_tests.h"

// Tous les tests utilisent une base ":memory:" (sauf la reouverture, qui a besoin d'un fichier).
// Les tests G a N verifient la BASE elle-meme : ils servent de filet de securite si le schema
// change.
class TestGestionnaireBase : public QObject
{
    Q_OBJECT

private:
    // Compte le nombre de lignes renvoyees par une requete "SELECT COUNT(*) ..." sans parametre.
    // Le QSqlQuery est detruit en sortie de fonction : il ne gene donc jamais fermer().
    static qint64 compter(const QSqlDatabase &base, const QString &sql)
    {
        QSqlQuery requete(base);
        if (!requete.exec(sql) || !requete.next()) {
            return -1;
        }
        return requete.value(0).toLongLong();
    }

    static int inserer_compte(const QSqlDatabase &base, const QString &nom)
    {
        QSqlQuery requete(base);
        requete.prepare(QStringLiteral("INSERT INTO comptes (nom, ordre) VALUES (?, 1)"));
        requete.addBindValue(nom);
        return requete.exec() ? requete.lastInsertId().toInt() : -1;
    }

    static int identifiant_categorie(const QSqlDatabase &base, const QString &nom)
    {
        QSqlQuery requete(base);
        requete.prepare(QStringLiteral("SELECT id FROM categories WHERE nom = ?"));
        requete.addBindValue(nom);
        return (requete.exec() && requete.next()) ? requete.value(0).toInt() : -1;
    }

    // Renvoie vrai si l'insertion a reussi (la base peut la refuser : c'est ce qu'on teste).
    static bool inserer_transaction(const QSqlDatabase &base, int compte_id, int categorie_id,
                                    const QString &type, qint64 montant)
    {
        QSqlQuery requete(base);
        requete.prepare(QStringLiteral(
            "INSERT INTO transactions (compte_id, categorie_id, type, montant, date_operation)"
            " VALUES (?, ?, ?, ?, '2026-11-26')"));
        requete.addBindValue(compte_id);
        requete.addBindValue(categorie_id);
        requete.addBindValue(type);
        requete.addBindValue(montant);
        return requete.exec();
    }

private slots:
    // --- A a F : ce que ouvrir() prepare ---

    void ouverture_cree_onze_tables()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        QCOMPARE(compter(gestionnaire.base(),
                         QStringLiteral("SELECT COUNT(*) FROM sqlite_master"
                                        " WHERE type = 'table' AND name NOT LIKE 'sqlite_%'")),
                 // S13 : les dix tables précédentes + la table v6 des modèles de récurrence.
                 qint64(11));
    }

    void ouverture_cree_neuf_index()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        // Les index automatiques (UNIQUE, cle composee) portent un nom en "sqlite_autoindex_" :
        // exclus.
        QCOMPARE(compter(gestionnaire.base(),
                         QStringLiteral("SELECT COUNT(*) FROM sqlite_master"
                                        " WHERE type = 'index' AND name NOT LIKE 'sqlite_%'")),
                 // S13 : sept index existants + deux index de récurrence.
                 qint64(9));
    }

    void version_schema_vaut_six()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        // S13 : le schéma courant est la v5 (objectifs et versements explicites).
        QCOMPARE(gestionnaire.version_schema(), 6);
    }

    void categories_par_defaut_presentes()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        QCOMPARE(compter(gestionnaire.base(), QStringLiteral("SELECT COUNT(*) FROM categories")),
                 qint64(9));

        // "Divers" est la seule categorie systeme.
        QCOMPARE(compter(gestionnaire.base(),
                         QStringLiteral("SELECT COUNT(*) FROM categories WHERE est_systeme = 1")),
                 qint64(1));
        QCOMPARE(
            compter(
                gestionnaire.base(),
                QStringLiteral(
                    "SELECT COUNT(*) FROM categories WHERE nom = 'Divers' AND est_systeme = 1")),
            qint64(1));

        // Les accents doivent survivre a l'aller-retour par la base.
        QCOMPARE(
            compter(gestionnaire.base(),
                    QStringLiteral(
                        "SELECT COUNT(*) FROM categories WHERE nom IN ('Éducation', 'Santé')")),
            qint64(2));
    }

    void aucun_compte_au_premier_lancement()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        QCOMPARE(compter(gestionnaire.base(), QStringLiteral("SELECT COUNT(*) FROM comptes")),
                 qint64(0));
    }

    void reouverture_ne_duplique_rien()
    {
        QTemporaryDir dossier;
        QVERIFY(dossier.isValid());
        const QString chemin = dossier.filePath(QStringLiteral("essai.db"));

        {
            GestionnaireBase premier;
            QVERIFY(premier.ouvrir(chemin).est_succes());
        } // fermeture par le destructeur

        GestionnaireBase second;
        QVERIFY(second.ouvrir(chemin).est_succes());
        QCOMPARE(compter(second.base(), QStringLiteral("SELECT COUNT(*) FROM categories")),
                 qint64(9));
        QCOMPARE(second.version_schema(), 6);
    }

    void cles_etrangeres_actives()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        QCOMPARE(compter(gestionnaire.base(), QStringLiteral("PRAGMA foreign_keys")), qint64(1));
    }

    void ouvrir_deux_fois_est_refuse()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        QVERIFY(!gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
    }

    // --- G a L : la base se protege elle-meme ---

    void montant_zero_refuse()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        const int compte = inserer_compte(gestionnaire.base(), QStringLiteral("Wave"));
        const int categorie = identifiant_categorie(gestionnaire.base(), QStringLiteral("Divers"));

        QVERIFY(!inserer_transaction(gestionnaire.base(), compte, categorie,
                                     QStringLiteral("depense"), 0));
        QVERIFY(inserer_transaction(gestionnaire.base(), compte, categorie,
                                    QStringLiteral("depense"), 1));
    }

    void type_inconnu_refuse()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        const int compte = inserer_compte(gestionnaire.base(), QStringLiteral("Wave"));
        const int categorie = identifiant_categorie(gestionnaire.base(), QStringLiteral("Divers"));

        QVERIFY(
            !inserer_transaction(gestionnaire.base(), compte, categorie, QStringLiteral("x"), 100));
    }

    void compte_inexistant_refuse()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        const int categorie = identifiant_categorie(gestionnaire.base(), QStringLiteral("Divers"));

        QVERIFY(!inserer_transaction(gestionnaire.base(), 999, categorie, QStringLiteral("depense"),
                                     100));
    }

    void suppression_compte_cascade()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        const int compte = inserer_compte(gestionnaire.base(), QStringLiteral("Wave"));
        const int categorie = identifiant_categorie(gestionnaire.base(), QStringLiteral("Divers"));
        QVERIFY(inserer_transaction(gestionnaire.base(), compte, categorie,
                                    QStringLiteral("depense"), 100));
        QVERIFY(inserer_transaction(gestionnaire.base(), compte, categorie,
                                    QStringLiteral("revenu"), 200));
        QCOMPARE(compter(gestionnaire.base(), QStringLiteral("SELECT COUNT(*) FROM transactions")),
                 qint64(2));

        QSqlQuery suppression(gestionnaire.base());
        QVERIFY(suppression.exec(QStringLiteral("DELETE FROM comptes")));
        suppression.finish();

        QCOMPARE(compter(gestionnaire.base(), QStringLiteral("SELECT COUNT(*) FROM transactions")),
                 qint64(0));
    }

    void suppression_categorie_utilisee_refusee()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        const int compte = inserer_compte(gestionnaire.base(), QStringLiteral("Wave"));
        const int categorie = identifiant_categorie(gestionnaire.base(), QStringLiteral("Divers"));
        QVERIFY(inserer_transaction(gestionnaire.base(), compte, categorie,
                                    QStringLiteral("depense"), 100));

        QSqlQuery suppression(gestionnaire.base());
        QVERIFY(!suppression.exec(QStringLiteral("DELETE FROM categories WHERE nom = 'Divers'")));
        suppression.finish();
    }

    void doublon_nom_sans_casse_refuse()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        QVERIFY(inserer_compte(gestionnaire.base(), QStringLiteral("Wave")) > 0);
        QCOMPARE(inserer_compte(gestionnaire.base(), QStringLiteral("WAVE")), -1);
    }

    // --- M, N : transactions SQL et independance ---

    void annulation_ne_laisse_rien()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        QVERIFY(gestionnaire.commencer());
        QVERIFY(inserer_compte(gestionnaire.base(), QStringLiteral("Wave")) > 0);
        QVERIFY(gestionnaire.annuler());
        QCOMPARE(compter(gestionnaire.base(), QStringLiteral("SELECT COUNT(*) FROM comptes")),
                 qint64(0));
    }

    void validation_conserve_les_lignes()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        QVERIFY(gestionnaire.commencer());
        QVERIFY(inserer_compte(gestionnaire.base(), QStringLiteral("Wave")) > 0);
        QVERIFY(gestionnaire.valider());
        QCOMPARE(compter(gestionnaire.base(), QStringLiteral("SELECT COUNT(*) FROM comptes")),
                 qint64(1));
    }

    void transactions_sql_ne_s_imbriquent_pas()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        QVERIFY(gestionnaire.commencer());
        QVERIFY(!gestionnaire.commencer()); // le second commencer() echoue : c'est la regle R-TX
        QVERIFY(gestionnaire.annuler());
    }

    void deux_gestionnaires_independants()
    {
        GestionnaireBase premier;
        GestionnaireBase second;
        QVERIFY(premier.ouvrir(QStringLiteral(":memory:")).est_succes());
        QVERIFY(second.ouvrir(QStringLiteral(":memory:")).est_succes());

        QVERIFY(inserer_compte(premier.base(), QStringLiteral("Wave")) > 0);
        QCOMPARE(compter(premier.base(), QStringLiteral("SELECT COUNT(*) FROM comptes")),
                 qint64(1));
        QCOMPARE(compter(second.base(), QStringLiteral("SELECT COUNT(*) FROM comptes")), qint64(0));
    }

    void fermer_puis_rouvrir_fonctionne()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        gestionnaire.fermer();
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        QCOMPARE(gestionnaire.version_schema(), 6);
    }

    void ouvrir_un_dossier_inexistant_renvoie_une_erreur()
    {
        GestionnaireBase gestionnaire;
        const Resultat resultat =
            gestionnaire.ouvrir(QStringLiteral("/dossier/inexistant/essai.db"));
        QVERIFY(!resultat.est_succes());
        QVERIFY(!resultat.message().isEmpty());
    }

    void ouvrir_un_fichier_non_sqlite_renvoie_une_erreur()
    {
        QTemporaryDir dossier;
        QVERIFY(dossier.isValid());
        const QString chemin = dossier.filePath(QStringLiteral("pas_une_base.db"));

        // Un fichier texte porte l'extension .db : SQLite l'accepte a l'ouverture mais echoue
        // a la premiere lecture. L'erreur doit remonter, sans tentative de creation de schema
        // par-dessus un fichier qu'on ne sait pas lire.
        {
            QFile fichier(chemin);
            QVERIFY(fichier.open(QIODevice::WriteOnly));
            fichier.write("ceci n'est pas une base SQLite");
        }

        GestionnaireBase gestionnaire;
        const Resultat resultat = gestionnaire.ouvrir(chemin);
        QVERIFY(!resultat.est_succes());
        QVERIFY(!resultat.message().isEmpty());
    }

    // --- Extension : vider_donnees() ---

    void vider_donnees_remet_la_base_a_neuf_et_garde_les_parametres()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        const int compte = inserer_compte(gestionnaire.base(), QStringLiteral("Wave"));
        const int categorie =
            identifiant_categorie(gestionnaire.base(), QStringLiteral("Transport"));
        QVERIFY(inserer_transaction(gestionnaire.base(), compte, categorie,
                                    QStringLiteral("depense"), 500));

        {
            QSqlQuery requete(gestionnaire.base());
            QVERIFY(requete.exec(QStringLiteral(
                "INSERT INTO parametres (cle, valeur) VALUES ('jour_debut_mois', '25')")));
            QVERIFY(requete.exec(
                QStringLiteral("INSERT INTO budgets (nom, plafond) VALUES ('Transport', 10000)")));
        }

        QVERIFY(gestionnaire.vider_donnees().est_succes());

        QCOMPARE(compter(gestionnaire.base(), QStringLiteral("SELECT COUNT(*) FROM comptes")),
                 qint64(0));
        QCOMPARE(compter(gestionnaire.base(), QStringLiteral("SELECT COUNT(*) FROM transactions")),
                 qint64(0));
        QCOMPARE(compter(gestionnaire.base(), QStringLiteral("SELECT COUNT(*) FROM budgets")),
                 qint64(0));
        QCOMPARE(compter(gestionnaire.base(), QStringLiteral("SELECT COUNT(*) FROM categories")),
                 qint64(9));
        QCOMPARE(
            compter(
                gestionnaire.base(),
                QStringLiteral(
                    "SELECT COUNT(*) FROM categories WHERE nom = 'Divers' AND est_systeme = 1")),
            qint64(1));
        QCOMPARE(compter(gestionnaire.base(), QStringLiteral("SELECT COUNT(*) FROM parametres")),
                 qint64(1));
        QCOMPARE(gestionnaire.version_schema(), 6);
    }

    // Fabrique un fichier de base au schema v1 (celui d'avant la contrainte CHECK), avec un
    // compte, une categorie et une transaction. Le DDL est volontairement recopie ici, fige :
    // un test de migration doit decrire l'ancien schema, pas suivre le nouveau.
    static bool creer_base_v1(const QString &chemin, bool avec_date_invalide)
    {
        bool ok = true;
        {
            QSqlDatabase base = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"),
                                                          QStringLiteral("fabrication_v1"));
            base.setDatabaseName(chemin);
            ok = base.open();
            if (ok) {
                QSqlQuery requete(base);
                const QStringList ordres =
                    QStringList()
                    << QStringLiteral("CREATE TABLE comptes (id INTEGER PRIMARY KEY AUTOINCREMENT, "
                                      "nom TEXT NOT NULL UNIQUE COLLATE NOCASE, "
                                      "solde_initial INTEGER NOT NULL DEFAULT 0, "
                                      "ordre INTEGER NOT NULL, "
                                      "cree_le TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)")
                    << QStringLiteral(
                           "CREATE TABLE categories (id INTEGER PRIMARY KEY AUTOINCREMENT, "
                           "nom TEXT NOT NULL UNIQUE COLLATE NOCASE, "
                           "est_systeme INTEGER NOT NULL DEFAULT 0, "
                           "couleur TEXT NOT NULL DEFAULT '')")
                    << QStringLiteral(
                           "CREATE TABLE transactions (id INTEGER PRIMARY KEY AUTOINCREMENT, "
                           "compte_id INTEGER NOT NULL REFERENCES comptes(id) ON DELETE CASCADE, "
                           "categorie_id INTEGER NOT NULL REFERENCES categories(id) ON DELETE "
                               "RESTRICT, "
                           "type TEXT NOT NULL CHECK (type IN ('revenu', 'depense')), "
                           "montant INTEGER NOT NULL CHECK (montant > 0), "
                           "date_operation TEXT NOT NULL, "
                           "description TEXT NOT NULL DEFAULT '', "
                           "cree_le TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, "
                           "modifie_le TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)")
                    << QStringLiteral(
                           "CREATE TABLE budgets (id INTEGER PRIMARY KEY AUTOINCREMENT, "
                           "nom TEXT NOT NULL, plafond INTEGER NOT NULL CHECK (plafond > 0), "
                           "cree_le TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)")
                    << QStringLiteral("CREATE TABLE budget_categories (budget_id INTEGER NOT NULL "
                                      "REFERENCES budgets(id) ON DELETE CASCADE, "
                                      "categorie_id INTEGER NOT NULL REFERENCES categories(id) "
                                      "ON DELETE CASCADE, PRIMARY KEY (budget_id, categorie_id))")
                    << QStringLiteral(
                           "CREATE TABLE parametres (cle TEXT PRIMARY KEY, valeur TEXT NOT NULL)")
                    << QStringLiteral(
                           "CREATE INDEX idx_transactions_date ON transactions(date_operation)")
                    << QStringLiteral(
                           "CREATE INDEX idx_transactions_compte ON transactions(compte_id)")
                    << QStringLiteral(
                           "CREATE INDEX idx_transactions_categorie ON transactions(categorie_id)")
                    << QStringLiteral("CREATE INDEX idx_budget_categories_categorie "
                                      "ON budget_categories(categorie_id)")
                    << QStringLiteral("INSERT INTO comptes (nom, ordre) VALUES ('Wave', 1)")
                    << QStringLiteral("INSERT INTO categories (nom) VALUES ('Transport')")
                    << QStringLiteral(
                           "INSERT INTO transactions (compte_id, categorie_id, type, montant, "
                           "date_operation, description) VALUES (1, 1, 'depense', 1500, '%1', "
                               "'Courses')")
                           .arg(avec_date_invalide ? QString() : QStringLiteral("2026-11-20"))
                    << QStringLiteral("PRAGMA user_version = 1");
                for (const QString &ordre : ordres) {
                    if (!requete.exec(ordre)) {
                        qWarning() << "fabrication v1 :" << ordre << requete.lastError().text();
                        ok = false;
                        break;
                    }
                }
            }
            base.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("fabrication_v1"));
        return ok;
    }

    // --- Schema v2 : la date des transactions est controlee ---

    void le_schema_refuse_une_date_invalide()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        const int compte = inserer_compte(gestionnaire.base(), QStringLiteral("Wave"));
        const int categorie =
            identifiant_categorie(gestionnaire.base(), QStringLiteral("Transport"));

        const auto essayer = [&](const QString &date) {
            QSqlQuery requete(gestionnaire.base());
            requete.prepare(QStringLiteral(
                "INSERT INTO transactions (compte_id, categorie_id, type, montant, date_operation) "
                "VALUES (?, ?, 'depense', 500, ?)"));
            requete.addBindValue(compte);
            requete.addBindValue(categorie);
            requete.addBindValue(date);
            return requete.exec();
        };

        QVERIFY2(!essayer(QString()), "une chaine vide doit etre refusee (defaut M4-1)");
        QVERIFY2(!essayer(QStringLiteral("2026-13-45")), "un 45 du mois 13 n'existe pas");
        QVERIFY2(!essayer(QStringLiteral("20/11/2026")), "le format doit etre AAAA-MM-JJ");
        QVERIFY2(essayer(QStringLiteral("2026-11-20")), "une date valide doit passer");

        QCOMPARE(compter(gestionnaire.base(), QStringLiteral("SELECT COUNT(*) FROM transactions")),
                 qint64(1));
    }

    // Lot L5 : la chaine des migrations ne s'arrete pas a v2. Une base v1 doit arriver en v3
    // dans la MEME ouverture, avec la colonne d'ordre des categories en place.
    void migration_v2_vers_v3_ajoute_l_ordre_des_categories()
    {
        QTemporaryDir dossier;
        QVERIFY(dossier.isValid());
        const QString chemin = dossier.filePath(QStringLiteral("v2_minimale.db"));

        // Une base v2 reduite a la table des categories : c'est la seule table que la
        // migration touche, et la reproduire a la main evite de dependre de l'ancien code.
        {
            QSqlDatabase base = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"),
                                                          QStringLiteral("v2_minimale"));
            base.setDatabaseName(chemin);
            QVERIFY(base.open());
            QSqlQuery requete(base);
            QVERIFY(requete.exec(QStringLiteral(
                "CREATE TABLE categories ("
                "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
                "  nom TEXT NOT NULL UNIQUE COLLATE NOCASE,"
                "  est_systeme INTEGER NOT NULL DEFAULT 0 CHECK (est_systeme IN (0, 1)),"
                "  couleur TEXT NOT NULL DEFAULT '')")));
            QVERIFY(requete.exec(QStringLiteral(
                "INSERT INTO categories (nom, est_systeme) VALUES ('Alimentation', 0)")));
            QVERIFY(requete.exec(QStringLiteral(
                "INSERT INTO categories (nom, est_systeme) VALUES ('Transport', 0)")));
            QVERIFY(requete.exec(QStringLiteral(
                "INSERT INTO categories (nom, est_systeme) VALUES ('Divers', 1)")));
            // S15 exige une fixture v2 cohérente avec le produit : les comptes et transactions
            // existent déjà à ce niveau, même si cette recette porte sur l’ordre des catégories.
            QVERIFY(requete.exec(QStringLiteral("CREATE TABLE comptes (id INTEGER PRIMARY KEY, nom TEXT NOT NULL, solde_initial INTEGER NOT NULL DEFAULT 0, ordre INTEGER NOT NULL)")));
            QVERIFY(requete.exec(QStringLiteral("INSERT INTO comptes(id,nom,solde_initial,ordre) VALUES(1,'Courant',0,1)")));
            QVERIFY(requete.exec(QStringLiteral("CREATE TABLE transactions (id INTEGER PRIMARY KEY, compte_id INTEGER NOT NULL REFERENCES comptes(id), categorie_id INTEGER NOT NULL REFERENCES categories(id), type TEXT NOT NULL, montant INTEGER NOT NULL, date_operation TEXT NOT NULL, description TEXT NOT NULL DEFAULT '', cree_le TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, modifie_le TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)")));
            QVERIFY(requete.exec(QStringLiteral("PRAGMA user_version = 2")));
            requete.finish();
            base.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("v2_minimale"));

        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(chemin).est_succes());
        // v2 -> v3 -> v4 : la version finale est celle du code.
        QCOMPARE(gestionnaire.version_schema(), 6);

        // Les rangs reprennent les identifiants : l'ordre affiche jusque-la est conserve.
        {
            QSqlQuery requete(gestionnaire.base());
            QVERIFY(requete.exec(QStringLiteral(
                "SELECT nom, ordre FROM categories ORDER BY ordre")));
            QVERIFY(requete.next());
            QCOMPARE(requete.value(0).toString(), QStringLiteral("Alimentation"));
            QCOMPARE(requete.value(1).toInt(), 1);
            QVERIFY(requete.next());
            QCOMPARE(requete.value(0).toString(), QStringLiteral("Transport"));
            QCOMPARE(requete.value(1).toInt(), 2);
            QVERIFY(requete.next());
            // « Divers » recoit le rang reserve : elle reste la derniere, et pour toujours.
            QCOMPARE(requete.value(0).toString(), QStringLiteral("Divers"));
            QVERIFY(requete.value(1).toInt() >= 1000000);
        }
    }

    // Les neuf categories d'une base neuve ont un rang lisible : 1 a 8, puis le rang reserve
    // pour « Divers ».
    void les_categories_par_defaut_ont_un_rang_de_un_a_huit_et_divers_apres()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());

        QSqlQuery requete(gestionnaire.base());
        QVERIFY(requete.exec(QStringLiteral("SELECT nom, est_systeme, ordre FROM categories "
                                            "ORDER BY ordre")));
        int rang = 0;
        int divers = 0;
        while (requete.next()) {
            ++rang;
            if (requete.value(1).toInt() == 1) {
                ++divers;
                QCOMPARE(requete.value(0).toString(), QStringLiteral("Divers"));
                QVERIFY(requete.value(2).toInt() >= 1000000);
                QCOMPARE(rang, 9);   // malgre son rang, elle est la neuvieme et derniere
            } else {
                QCOMPARE(requete.value(2).toInt(), rang);
            }
        }
        QCOMPARE(rang, 9);
        QCOMPARE(divers, 1);
    }

    void migration_v1_vers_v2_conserve_les_donnees()
    {
        QTemporaryDir dossier;
        QVERIFY(dossier.isValid());
        const QString chemin = dossier.filePath(QStringLiteral("v1_saine.db"));
        QVERIFY(creer_base_v1(chemin, false));

        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(chemin).est_succes());
        // v1 -> v2 -> v3 -> v4 : la version finale est celle du code, pas celle de l'etape.
        QCOMPARE(gestionnaire.version_schema(), 6);

        // La transaction de la v1 est toujours la, avec sa date et sa description.
        QCOMPARE(compter(gestionnaire.base(), QStringLiteral("SELECT COUNT(*) FROM transactions")),
                 qint64(1));
        {
            QSqlQuery requete(gestionnaire.base());
            QVERIFY(requete.exec(QStringLiteral(
                "SELECT date_operation, description, montant FROM transactions")));
            QVERIFY(requete.next());
            QCOMPARE(requete.value(0).toString(), QStringLiteral("2026-11-20"));
            QCOMPARE(requete.value(1).toString(), QStringLiteral("Courses"));
            QCOMPARE(requete.value(2).toLongLong(), qint64(1500));
        }

        // La contrainte est desormais active.
        {
            QSqlQuery requete(gestionnaire.base());
            requete.prepare(QStringLiteral(
                "INSERT INTO transactions (compte_id, categorie_id, type, montant, date_operation) "
                "VALUES (1, 1, 'depense', 500, ?)"));
            requete.addBindValue(QString());
            QVERIFY(!requete.exec());
        }

        // Les trois index de la table reconstruite sont revenus.
        QCOMPARE(compter(gestionnaire.base(),
                         QStringLiteral("SELECT COUNT(*) FROM sqlite_master WHERE type = 'index' "
                                        "AND name LIKE 'idx_transactions%'")),
                 qint64(3));

        // Les cles etrangeres ont ete remises en service apres la reconstruction.
        {
            QSqlQuery requete(gestionnaire.base());
            QVERIFY(requete.exec(QStringLiteral("PRAGMA foreign_keys")));
            QVERIFY(requete.next());
            QCOMPARE(requete.value(0).toInt(), 1);
        }

        // La numerotation continue apres la ligne existante (pas de reutilisation de l'id 1).
        {
            QSqlQuery requete(gestionnaire.base());
            QVERIFY(requete.exec(QStringLiteral(
                "INSERT INTO transactions (compte_id, categorie_id, type, montant, date_operation) "
                "VALUES (1, 1, 'depense', 700, '2026-11-21')")));
            QCOMPARE(requete.lastInsertId().toInt(), 2);
        }

        // Et une reouverture ne refait rien.
        gestionnaire.fermer();
        QVERIFY(gestionnaire.ouvrir(chemin).est_succes());
        QCOMPARE(gestionnaire.version_schema(), 6);
        QCOMPARE(compter(gestionnaire.base(), QStringLiteral("SELECT COUNT(*) FROM transactions")),
                 qint64(2));
    }

    void migration_refusee_si_une_date_est_invalide()
    {
        QTemporaryDir dossier;
        QVERIFY(dossier.isValid());
        const QString chemin = dossier.filePath(QStringLiteral("v1_abimee.db"));
        QVERIFY(creer_base_v1(chemin, true));

        GestionnaireBase gestionnaire;
        const Resultat resultat = gestionnaire.ouvrir(chemin);
        QVERIFY2(!resultat.est_succes(), "une base avec une date vide doit etre refusee");
        QVERIFY(resultat.message().contains(QStringLiteral("sans date valide")));

        // La base n'a pas ete modifiee : elle est toujours en v1, avec sa ligne.
        {
            QSqlDatabase base = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"),
                                                          QStringLiteral("verification_v1"));
            base.setDatabaseName(chemin);
            QVERIFY(base.open());
            QSqlQuery requete(base);
            QVERIFY(requete.exec(QStringLiteral("PRAGMA user_version")));
            QVERIFY(requete.next());
            QCOMPARE(requete.value(0).toInt(), 1);
            QVERIFY(requete.exec(QStringLiteral("SELECT COUNT(*) FROM transactions")));
            QVERIFY(requete.next());
            QCOMPARE(requete.value(0).toInt(), 1);
            base.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("verification_v1"));
    }

};

DECLARER_TEST(TestGestionnaireBase)
#include "test_gestionnaire_base.moc"
