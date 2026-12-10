#include <QtTest>
#include <QSqlQuery>
#include "core/donnees/depot_recurrence.h"
#include "core/donnees/gestionnaire_base.h"
#include "registre_tests.h"

class TestDepotRecurrence : public QObject
{
    Q_OBJECT
private slots:
    void crud_et_dates_nullables()
    {
        GestionnaireBase base; QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        QSqlQuery q(base.base()); QVERIFY(q.exec(QStringLiteral("INSERT INTO comptes(nom,solde_initial,ordre) VALUES('Courant',0,1)")));
        DepotRecurrence depot(&base); Recurrence r; r.nom=QStringLiteral("Loyer"); r.compte_id=1; r.categorie_id=1; r.montant_cents=90000; r.periode=PeriodeRecurrence::Mensuelle; r.jour_du_mois=1; r.date_debut=QDate(2026,12,1);
        const int id=depot.inserer(r); QVERIFY(id>0);
        QCOMPARE(depot.lister().size(),1); QCOMPARE(depot.trouver(id).nom,QStringLiteral("Loyer"));
        Recurrence change=depot.trouver(id); change.nom=QStringLiteral("Loyer maison"); change.actif=false;
        QVERIFY(depot.mettre_a_jour(change)); QCOMPARE(depot.trouver(id).nom,QStringLiteral("Loyer maison")); QVERIFY(!depot.trouver(id).actif);
        QVERIFY(depot.definir_actif(id,true)); QVERIFY(depot.supprimer(id)); QCOMPARE(depot.compter(),0);
    }
    void une_occurrence_par_modele_et_date()
    {
        GestionnaireBase base; QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        QSqlQuery q(base.base()); QVERIFY(q.exec(QStringLiteral("INSERT INTO comptes(nom,solde_initial,ordre) VALUES('Courant',0,1)")));
        DepotRecurrence depot(&base); Recurrence r; r.nom=QStringLiteral("Loyer"); r.compte_id=1; r.categorie_id=1; r.montant_cents=100; r.date_debut=QDate(2026,11,1); const int a=depot.inserer(r); QVERIFY(a>0);
        r.nom=QStringLiteral("Salaire"); const int b=depot.inserer(r); QVERIFY(b>0); QVERIFY(a!=b);
        QSqlQuery insert(base.base());
        insert.prepare(QStringLiteral("INSERT INTO transactions(compte_id,categorie_id,type,montant,date_operation,description,recurrence_id,echeance) VALUES(1,1,'depense',100,'2026-11-01','Loyer',?,?)"));
        insert.addBindValue(a); insert.addBindValue(QStringLiteral("2026-11-01")); QVERIFY(insert.exec());
        QSqlQuery duplicate(base.base()); duplicate.prepare(QStringLiteral("INSERT INTO transactions(compte_id,categorie_id,type,montant,date_operation,description,recurrence_id,echeance) VALUES(1,1,'depense',100,'2026-11-01','Loyer',?,?)"));
        duplicate.addBindValue(a); duplicate.addBindValue(QStringLiteral("2026-11-01")); QVERIFY(!duplicate.exec());
        QSqlQuery autre(base.base()); autre.prepare(QStringLiteral("INSERT INTO transactions(compte_id,categorie_id,type,montant,date_operation,description,recurrence_id,echeance) VALUES(1,1,'depense',100,'2026-11-01','Salaire',?,?)"));
        autre.addBindValue(b); autre.addBindValue(QStringLiteral("2026-11-01")); QVERIFY(autre.exec());
    }
};
DECLARER_TEST(TestDepotRecurrence)
#include "test_depot_recurrence.moc"
