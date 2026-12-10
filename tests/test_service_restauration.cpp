// ----------------------------------------------------------------------------
// test_service_restauration.cpp
// Tests S14 sur bases jetables : validation, sauvegarde avant remplacement, réouverture.
// ----------------------------------------------------------------------------
#include <QtTest>

#include <QDir>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>

#include "core/donnees/depot_budget.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/services/service_donnees.h"
#include "core/services/service_restauration.h"
#include "core/services/service_transaction.h"
#include "registre_tests.h"

class ServiceRestaurationEchecUneReouverture : public ServiceRestauration
{
public:
    using ServiceRestauration::ServiceRestauration;

protected:
    bool reouvrir_et_verifier(const QString &chemin, QString *motif) override
    {
        if (forcer_echec) {
            forcer_echec = false;
            *motif = QStringLiteral("échec de réouverture injecté par le test");
            return false;
        }
        return ServiceRestauration::reouvrir_et_verifier(chemin, motif);
    }

private:
    bool forcer_echec = true;
};

class TestServiceRestauration : public QObject
{
    Q_OBJECT
private:
    QTemporaryDir *dossier = nullptr;
    GestionnaireBase *base = nullptr;
    DepotCompte *depot_compte = nullptr;
    DepotTransaction *depot_transaction = nullptr;
    DepotCategorie *depot_categorie = nullptr;
    DepotBudget *depot_budget = nullptr;
    ServiceDonnees *donnees = nullptr;
    ServiceTransaction *transactions = nullptr;
    ServiceRestauration *restauration = nullptr;
    QString chemin_base;

    int creer_compte(const QString &nom)
    {
        Compte compte;
        compte.nom = nom;
        compte.ordre = depot_compte->lister().size() + 1;
        return depot_compte->inserer(compte);
    }

private slots:
    void init()
    {
        dossier = new QTemporaryDir;
        QVERIFY(dossier->isValid());
        chemin_base = dossier->filePath(QStringLiteral("active.db"));
        base = new GestionnaireBase;
        QVERIFY(base->ouvrir(chemin_base).est_succes());
        depot_compte = new DepotCompte(base);
        depot_transaction = new DepotTransaction(base);
        depot_categorie = new DepotCategorie(base);
        depot_budget = new DepotBudget(base);
        donnees = new ServiceDonnees(base, depot_compte, depot_transaction,
                                     depot_budget, depot_categorie);
        transactions = new ServiceTransaction(depot_transaction, depot_compte,
                                              depot_categorie, nullptr, base);
        restauration = new ServiceRestauration(base, donnees, transactions, nullptr);
        QVERIFY(creer_compte(QStringLiteral("Wave")) > 0);
    }

    void cleanup()
    {
        delete restauration;
        delete transactions;
        delete donnees;
        delete depot_budget;
        delete depot_categorie;
        delete depot_transaction;
        delete depot_compte;
        delete base;
        delete dossier;
    }

    void copie_valide_est_inspectee()
    {
        const QString copie = dossier->filePath(QStringLiteral("sauvegarde.db"));
        QVERIFY(donnees->sauvegarder(copie).est_succes());
        const CopieSauvegarde info = restauration->inspecter(copie);
        QVERIFY(info.integrite_ok);
        QVERIFY(info.compatible);
        QCOMPARE(info.version_schema, 5);
        QVERIFY(info.taille > 0);
    }

    void base_corrompue_est_refusee_avant_toute_modification()
    {
        const QString mauvaise = dossier->filePath(QStringLiteral("abimee.db"));
        QFile fichier(mauvaise);
        QVERIFY(fichier.open(QIODevice::WriteOnly));
        QCOMPARE(fichier.write("pas une base SQLite"), qint64(19));
        fichier.close();
        const CopieSauvegarde info = restauration->inspecter(mauvaise);
        QVERIFY(!info.compatible);
        QVERIFY(!info.motif_refus.isEmpty());
        QCOMPARE(depot_compte->lister().size(), 1);
    }

    void version_future_est_refusee_sans_derogation_possible()
    {
        const QString copie = dossier->filePath(QStringLiteral("future.db"));
        QVERIFY(donnees->sauvegarder(copie).est_succes());
        const QString connexion = QStringLiteral("test_service_restauration_future");
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connexion);
            db.setDatabaseName(copie);
            QVERIFY(db.open());
            QSqlQuery q(db);
            QVERIFY(q.exec(QStringLiteral("PRAGMA user_version = 6")));
            q.finish();
            db.close();
            db = QSqlDatabase();
        }
        QSqlDatabase::removeDatabase(connexion);
        const CopieSauvegarde info = restauration->inspecter(copie);
        QVERIFY(info.integrite_ok);
        QVERIFY(!info.compatible);
        QVERIFY(!restauration->restaurer(copie, true).est_succes());
        QCOMPARE(depot_compte->lister().size(), 1);
    }

    void restauration_valide_cree_sauvegarde_automatique_et_reouvre()
    {
        const QString copie = dossier->filePath(QStringLiteral("sauvegarde.db"));
        QVERIFY(donnees->sauvegarder(copie).est_succes());
        QVERIFY(creer_compte(QStringLiteral("Cash")) > 0);
        QCOMPARE(depot_compte->lister().size(), 2);

        QSignalSpy spy(restauration, &ServiceRestauration::donnees_restaurees);
        const Resultat resultat = restauration->restaurer(copie, true);
        QVERIFY2(resultat.est_succes(), qPrintable(resultat.message()));
        QCOMPARE(depot_compte->lister().size(), 1);
        QVERIFY(base->base().isOpen());
        QCOMPARE(spy.count(), 1);
        QVERIFY(!restauration->derniere_copie_securite().isEmpty());

        const QStringList fichiers = QDir(dossier->path()).entryList(
            QStringList() << QStringLiteral("avant_restauration_*.db"), QDir::Files);
        QCOMPARE(fichiers.size(), 1);
        QCOMPARE(restauration->derniere_copie_securite(),
                 dossier->filePath(fichiers.first()));
        const CopieSauvegarde securite = restauration->inspecter(
            dossier->filePath(fichiers.first()));
        QVERIFY(securite.compatible);
        QCOMPARE(securite.version_schema, 5);
    }

    void echec_force_de_reouverture_retablit_la_base_precedente()
    {
        const QString copie_candidate = dossier->filePath(QStringLiteral("candidate.db"));
        QVERIFY(donnees->sauvegarder(copie_candidate).est_succes());
        QVERIFY(creer_compte(QStringLiteral("Cash")) > 0);
        QCOMPARE(depot_compte->lister().size(), 2);

        ServiceRestaurationEchecUneReouverture restaure_avec_echec(
            base, donnees, transactions, nullptr);
        QSignalSpy spy(&restaure_avec_echec, &ServiceRestauration::donnees_restaurees);
        const Resultat resultat = restaure_avec_echec.restaurer(copie_candidate, true);
        QVERIFY(!resultat.est_succes());
        QVERIFY(resultat.message().contains(QStringLiteral("rétablie")));
        QVERIFY(base->base().isOpen());
        const QList<Compte> comptes_retablis = depot_compte->lister();
        QCOMPARE(comptes_retablis.size(), 2);
        bool cash_retabli = false;
        for (const Compte &compte : comptes_retablis) {
            cash_retabli = cash_retabli || compte.nom == QStringLiteral("Cash");
        }
        QVERIFY(cash_retabli);
        QCOMPARE(spy.count(), 0);

        const QStringList fichiers = QDir(dossier->path()).entryList(
            QStringList() << QStringLiteral("avant_restauration_*.db"), QDir::Files);
        QCOMPARE(fichiers.size(), 1);
        const CopieSauvegarde securite = restaure_avec_echec.inspecter(
            dossier->filePath(fichiers.first()));
        QVERIFY(securite.compatible);
        QCOMPARE(securite.version_schema, 5);
    }

    void date_plus_recente_exige_une_declaration_expresse()
    {
        const QString copie = dossier->filePath(QStringLiteral("recent.db"));
        QVERIFY(donnees->sauvegarder(copie).est_succes());
        // Forcer un horodatage ultérieur sans toucher à la base active.
        QFile fichier(copie);
        QVERIFY(fichier.open(QIODevice::ReadWrite));
        QVERIFY(fichier.setFileTime(QDateTime::currentDateTime().addSecs(60),
                                    QFileDevice::FileModificationTime));
        const Resultat refuse = restauration->restaurer(copie, false);
        QVERIFY(!refuse.est_succes());
        QCOMPARE(depot_compte->lister().size(), 1);
    }
};

DECLARER_TEST(TestServiceRestauration)
#include "test_service_restauration.moc"
