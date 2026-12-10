#include <QtTest>
#include <QSqlQuery>
#include <QTemporaryDir>
#include "core/donnees/depot_budget.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_objectif_epargne.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/services/service_donnees.h"
#include "core/services/service_epargne.h"
#include "registre_tests.h"

class TestServiceEpargne : public QObject
{
    Q_OBJECT
private:
    static qint64 nombre(const QSqlDatabase &db, const QString &sql)
    {
        QSqlQuery q(db);
        return q.exec(sql) && q.next() ? q.value(0).toLongLong() : -1;
    }

    static int ajouter_transaction(GestionnaireBase &base)
    {
        QSqlQuery q(base.base());
        q.prepare(QStringLiteral("INSERT INTO comptes (nom, solde_initial, ordre) VALUES ('Courant', 0, 1)"));
        if (!q.exec()) return 0;
        q.prepare(QStringLiteral("INSERT INTO transactions (compte_id, categorie_id, type, montant, date_operation, description) "
                                 "VALUES (1, 1, 'depense', 1200, '2026-11-01', 'Transaction intouchable')"));
        return q.exec() ? q.lastInsertId().toInt() : 0;
    }

    static ObjectifEpargne nouvel_objectif(const QString &nom, qint64 cible,
                                            const QDate &echeance = QDate())
    {
        ObjectifEpargne o;
        o.nom = nom;
        o.montant_cible_cents = cible;
        o.date_echeance = echeance;
        o.date_creation = QDate::currentDate();
        return o;
    }

private slots:
    void initTestCase() {}

    void creation_premier_versement_et_somme_exacte()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotObjectifEpargne depot(&base);
        ServiceEpargne service(&depot, &base);
        QSignalSpy spy(&service, &ServiceEpargne::objectifs_modifies);

        ObjectifEpargne o = nouvel_objectif(QStringLiteral("Vacances"), 300000);
        const Resultat r = service.creer(o, 50000, QDate::currentDate(), QStringLiteral("Départ"));
        QVERIFY2(r.est_succes(), qPrintable(r.message()));
        QCOMPARE(spy.count(), 1);
        const ObjectifEpargne enregistre = service.trouver(static_cast<int>(r.id_cree()));
        QCOMPARE(enregistre.montant_epargne_cents, qint64(50000));
        QCOMPARE(service.versements(enregistre.id).size(), 1);
        QCOMPARE(enregistre.progression_pourcent(), 17);

        QVERIFY(service.ajouter_versement(enregistre.id, 100000, QDate::currentDate()).est_succes());
        QCOMPARE(service.trouver(enregistre.id).montant_epargne_cents, qint64(150000));
        QCOMPARE(service.versements(enregistre.id).size(), 2);
    }

    void validation_cible_nom_versement_et_date()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotObjectifEpargne depot(&base);
        ServiceEpargne service(&depot, &base);
        QVERIFY(!service.creer(nouvel_objectif(QString(), 1000)).est_succes());
        QVERIFY(!service.creer(nouvel_objectif(QStringLiteral("Nul"), 0)).est_succes());
        const Resultat r = service.creer(nouvel_objectif(QStringLiteral("Valide"), 10000));
        QVERIFY(r.est_succes());
        const int id = static_cast<int>(r.id_cree());
        QVERIFY(!service.ajouter_versement(id, 0, QDate::currentDate()).est_succes());
        QVERIFY(!service.ajouter_versement(id, -5, QDate::currentDate()).est_succes());
        QVERIFY(!service.ajouter_versement(id, 100, QDate()).est_succes());
        QVERIFY(!service.ajouter_versement(id, 100, QDate::currentDate().addDays(1)).est_succes());
    }

    void modification_cible_ne_reecrit_pas_les_versements_et_peut_etre_atteinte()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotObjectifEpargne depot(&base);
        ServiceEpargne service(&depot, &base);
        const Resultat r = service.creer(nouvel_objectif(QStringLiteral("Moto"), 300000),
                                        250000, QDate::currentDate());
        QVERIFY(r.est_succes());
        ObjectifEpargne o = service.trouver(static_cast<int>(r.id_cree()));
        o.montant_cible_cents = 200000;
        QVERIFY(service.modifier(o).est_succes());
        o = service.trouver(o.id);
        QCOMPARE(o.montant_epargne_cents, qint64(250000));
        QCOMPARE(o.progression_pourcent(), 100);
        QVERIFY(o.est_atteint());
        QCOMPARE(service.versements(o.id).size(), 1);
    }

    void cloture_reouverture_et_suppression_cascade_sans_toucher_transaction()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        const int transaction_id = ajouter_transaction(base);
        QVERIFY(transaction_id > 0);
        DepotObjectifEpargne depot(&base);
        ServiceEpargne service(&depot, &base);
        const Resultat r = service.creer(nouvel_objectif(QStringLiteral("Projet"), 50000),
                                         25000, QDate::currentDate(), QString(), transaction_id);
        QVERIFY(r.est_succes());
        const int objectif_id = static_cast<int>(r.id_cree());
        QCOMPARE(service.versements(objectif_id).first().transaction_id, transaction_id);
        QCOMPARE(service.trouver(objectif_id).montant_epargne_cents, qint64(25000));

        QVERIFY(service.cloturer(objectif_id).est_succes());
        QVERIFY(!service.ajouter_versement(objectif_id, 1000, QDate::currentDate()).est_succes());
        QVERIFY(service.rouvrir(objectif_id).est_succes());
        QVERIFY(service.ajouter_versement(objectif_id, 1000, QDate::currentDate()).est_succes());
        QCOMPARE(service.trouver(objectif_id).montant_epargne_cents, qint64(26000));

        QVERIFY(service.supprimer(objectif_id).est_succes());
        QCOMPARE(nombre(base.base(), QStringLiteral("SELECT COUNT(*) FROM versements_epargne")), qint64(0));
        QCOMPARE(nombre(base.base(), QStringLiteral("SELECT COUNT(*) FROM transactions WHERE id=1")), qint64(1));
        QSqlQuery transaction(base.base());
        QVERIFY(transaction.exec(QStringLiteral("SELECT montant, description FROM transactions WHERE id=1")));
        QVERIFY(transaction.next());
        QCOMPARE(transaction.value(0).toLongLong(), qint64(1200));
        QCOMPARE(transaction.value(1).toString(), QStringLiteral("Transaction intouchable"));
    }

    void projection_trois_mois_et_seuil_de_deux_versements()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotObjectifEpargne depot(&base);
        ServiceEpargne service(&depot, &base);
        const QDate reference(2026, 11, 30);
        const Resultat r = service.creer(nouvel_objectif(QStringLiteral("Voyage"), 60000));
        QVERIFY(r.est_succes());
        const int id = static_cast<int>(r.id_cree());
        QVERIFY(service.ajouter_versement(id, 10000, QDate(2026, 9, 5)).est_succes());
        QVERIFY(!service.projection(id, reference).disponible);
        QVERIFY(service.ajouter_versement(id, 10000, QDate(2026, 10, 5)).est_succes());
        QVERIFY(service.ajouter_versement(id, 10000, QDate(2026, 11, 5)).est_succes());
        const ServiceEpargne::Projection p = service.projection(id, reference);
        QVERIFY(p.disponible);
        QCOMPARE(p.nombre_versements, 3);
        QCOMPARE(p.moyenne_mensuelle_cents, qint64(10000));
        QCOMPARE(p.mois_restants, 3);
        QCOMPARE(p.date_estimee, QDate(2027, 2, 28));
        QVERIFY(!p.apres_echeance);
    }

    void liaison_declarative_detachee_si_transaction_supprimee_sans_perte_du_versement()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        const int transaction_id = ajouter_transaction(base);
        DepotObjectifEpargne depot(&base);
        ServiceEpargne service(&depot, &base);
        const Resultat r = service.creer(nouvel_objectif(QStringLiteral("Coussin"), 50000),
                                         20000, QDate::currentDate(), QString(), transaction_id);
        QVERIFY(r.est_succes());
        const int id = static_cast<int>(r.id_cree());
        QSqlQuery q(base.base());
        QVERIFY(q.exec(QStringLiteral("DELETE FROM transactions WHERE id=1")));
        QCOMPARE(service.trouver(id).montant_epargne_cents, qint64(20000));
        QCOMPARE(service.versements(id).first().transaction_id, 0);
        QCOMPARE(nombre(base.base(), QStringLiteral("SELECT COUNT(*) FROM versements_epargne")), qint64(1));
    }

    void reinitialisation_efface_objectifs_mais_ne_recree_pas_de_transaction()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCompte comptes(&base);
        DepotTransaction transactions(&base);
        DepotBudget budgets(&base);
        DepotCategorie categories(&base);
        DepotObjectifEpargne objectifs(&base);
        ServiceEpargne epargne(&objectifs, &base);
        ServiceDonnees donnees(&base, &comptes, &transactions, &budgets, &categories);
        donnees.definir_depot_objectifs(&objectifs);
        QVERIFY(epargne.creer(nouvel_objectif(QStringLiteral("Réserve"), 100000),
                             5000, QDate::currentDate()).est_succes());
        QCOMPARE(donnees.resume().objectifs_epargne, 1);
        QVERIFY(donnees.reinitialiser_sans_sauvegarde().est_succes());
        QCOMPARE(objectifs.compter(), 0);
        QCOMPARE(nombre(base.base(), QStringLiteral("SELECT COUNT(*) FROM versements_epargne")), qint64(0));
    }
};

DECLARER_TEST(TestServiceEpargne)
#include "test_service_epargne.moc"
