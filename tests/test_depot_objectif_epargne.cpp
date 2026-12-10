#include <QtTest>
#include <QTemporaryDir>
#include "core/donnees/depot_objectif_epargne.h"
#include "core/donnees/gestionnaire_base.h"
#include "registre_tests.h"

class TestDepotObjectifEpargne : public QObject
{
    Q_OBJECT
private slots:
    void crud_objectif_et_versement()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotObjectifEpargne depot(&base);
        ObjectifEpargne objectif;
        objectif.nom = QStringLiteral("Vacances");
        objectif.montant_cible_cents = 300000;
        objectif.date_creation = QDate(2026, 11, 30);
        const int id = depot.inserer(objectif);
        QVERIFY(id > 0);
        QCOMPARE(depot.compter(), 1);

        VersementEpargne versement;
        versement.objectif_id = id;
        versement.montant_cents = 50000;
        versement.date = QDate(2026, 11, 30);
        versement.note = QStringLiteral("Premier versement");
        const int versement_id = depot.inserer_versement(versement);
        QVERIFY(versement_id > 0);
        QVERIFY(depot.mettre_a_jour_total(id, 50000));

        ObjectifEpargne lu = depot.trouver(id);
        QCOMPARE(lu.nom, QStringLiteral("Vacances"));
        QCOMPARE(lu.montant_cible_cents, qint64(300000));
        QCOMPARE(lu.montant_epargne_cents, qint64(50000));
        QCOMPARE(depot.lister_versements(id).size(), 1);
        QCOMPARE(depot.objectif_du_versement(versement_id), id);

        lu.nom = QStringLiteral("Voyage");
        lu.montant_cible_cents = 250000;
        QVERIFY(depot.mettre_a_jour(lu));
        QCOMPARE(depot.trouver(id).nom, QStringLiteral("Voyage"));
        QCOMPARE(depot.trouver(id).montant_epargne_cents, qint64(50000));

        QVERIFY(depot.supprimer(id));
        QCOMPARE(depot.compter(), 0);
        QCOMPARE(depot.lister_versements(id).size(), 0);
    }
};

DECLARER_TEST(TestDepotObjectifEpargne)
#include "test_depot_objectif_epargne.moc"
