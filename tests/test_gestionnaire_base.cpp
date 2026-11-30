#include <QtTest>
#include <QSqlError>
#include <QSqlQuery>
#include <QFile>
#include <QTemporaryDir>
#include "core/donnees/gestionnaire_base.h"
#include "registre_tests.h"

// Tous les tests utilisent une base ":memory:" (sauf la reouverture, qui a besoin d'un fichier).
// Les tests G a N verifient la BASE elle-meme : ils servent de filet de securite si le schema change.
class TestGestionnaireBase : public QObject
{
    Q_OBJECT

private:
    // Compte le nombre de lignes renvoyees par une requete "SELECT COUNT(*) ..." sans parametre.
    // Le QSqlQuery est detruit en sortie de fonction : il ne gene donc jamais fermer().
    static qint64 compter(const QSqlDatabase &base, const QString &sql)
    {
        QSqlQuery requete(base);
        if (!requete.exec(sql) || !requete.next())
            return -1;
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

    void ouverture_cree_six_tables()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        QCOMPARE(compter(gestionnaire.base(),
                         QStringLiteral("SELECT COUNT(*) FROM sqlite_master"
                                        " WHERE type = 'table' AND name NOT LIKE 'sqlite_%'")),
                 qint64(6));
    }

    void ouverture_cree_quatre_index()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        // Les index automatiques (UNIQUE, cle composee) portent un nom en "sqlite_autoindex_" : exclus.
        QCOMPARE(compter(gestionnaire.base(),
                         QStringLiteral("SELECT COUNT(*) FROM sqlite_master"
                                        " WHERE type = 'index' AND name NOT LIKE 'sqlite_%'")),
                 qint64(4));
    }

    void version_schema_vaut_un()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        QCOMPARE(gestionnaire.version_schema(), 1);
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
        QCOMPARE(compter(gestionnaire.base(),
                         QStringLiteral("SELECT COUNT(*) FROM categories WHERE nom = 'Divers' AND est_systeme = 1")),
                 qint64(1));

        // Les accents doivent survivre a l'aller-retour par la base.
        QCOMPARE(compter(gestionnaire.base(),
                         QStringLiteral("SELECT COUNT(*) FROM categories WHERE nom IN ('Éducation', 'Santé')")),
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
        QCOMPARE(second.version_schema(), 1);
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

        QVERIFY(!inserer_transaction(gestionnaire.base(), compte, categorie, QStringLiteral("depense"), 0));
        QVERIFY(inserer_transaction(gestionnaire.base(), compte, categorie, QStringLiteral("depense"), 1));
    }

    void type_inconnu_refuse()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        const int compte = inserer_compte(gestionnaire.base(), QStringLiteral("Wave"));
        const int categorie = identifiant_categorie(gestionnaire.base(), QStringLiteral("Divers"));

        QVERIFY(!inserer_transaction(gestionnaire.base(), compte, categorie, QStringLiteral("x"), 100));
    }

    void compte_inexistant_refuse()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        const int categorie = identifiant_categorie(gestionnaire.base(), QStringLiteral("Divers"));

        QVERIFY(!inserer_transaction(gestionnaire.base(), 999, categorie, QStringLiteral("depense"), 100));
    }

    void suppression_compte_cascade()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        const int compte = inserer_compte(gestionnaire.base(), QStringLiteral("Wave"));
        const int categorie = identifiant_categorie(gestionnaire.base(), QStringLiteral("Divers"));
        QVERIFY(inserer_transaction(gestionnaire.base(), compte, categorie, QStringLiteral("depense"), 100));
        QVERIFY(inserer_transaction(gestionnaire.base(), compte, categorie, QStringLiteral("revenu"), 200));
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
        QVERIFY(inserer_transaction(gestionnaire.base(), compte, categorie, QStringLiteral("depense"), 100));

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
        QCOMPARE(compter(premier.base(), QStringLiteral("SELECT COUNT(*) FROM comptes")), qint64(1));
        QCOMPARE(compter(second.base(), QStringLiteral("SELECT COUNT(*) FROM comptes")), qint64(0));
    }

    void fermer_puis_rouvrir_fonctionne()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        gestionnaire.fermer();
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        QCOMPARE(gestionnaire.version_schema(), 1);
    }

    void ouvrir_un_dossier_inexistant_renvoie_une_erreur()
    {
        GestionnaireBase gestionnaire;
        const Resultat resultat = gestionnaire.ouvrir(QStringLiteral("/dossier/inexistant/essai.db"));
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
        const int categorie = identifiant_categorie(gestionnaire.base(), QStringLiteral("Transport"));
        QVERIFY(inserer_transaction(gestionnaire.base(), compte, categorie, QStringLiteral("depense"), 500));

        {
            QSqlQuery requete(gestionnaire.base());
            QVERIFY(requete.exec(QStringLiteral("INSERT INTO parametres (cle, valeur) VALUES ('jour_debut_mois', '25')")));
            QVERIFY(requete.exec(QStringLiteral("INSERT INTO budgets (nom, plafond) VALUES ('Transport', 10000)")));
        }

        QVERIFY(gestionnaire.vider_donnees().est_succes());

        QCOMPARE(compter(gestionnaire.base(), QStringLiteral("SELECT COUNT(*) FROM comptes")), qint64(0));
        QCOMPARE(compter(gestionnaire.base(), QStringLiteral("SELECT COUNT(*) FROM transactions")), qint64(0));
        QCOMPARE(compter(gestionnaire.base(), QStringLiteral("SELECT COUNT(*) FROM budgets")), qint64(0));
        QCOMPARE(compter(gestionnaire.base(), QStringLiteral("SELECT COUNT(*) FROM categories")), qint64(9));
        QCOMPARE(compter(gestionnaire.base(),
                         QStringLiteral("SELECT COUNT(*) FROM categories WHERE nom = 'Divers' AND est_systeme = 1")),
                 qint64(1));
        QCOMPARE(compter(gestionnaire.base(), QStringLiteral("SELECT COUNT(*) FROM parametres")), qint64(1));
        QCOMPARE(gestionnaire.version_schema(), 1);
    }

};

DECLARER_TEST(TestGestionnaireBase)
#include "test_gestionnaire_base.moc"
