#include <QtTest>
#include <QSignalSpy>
#include <QSqlQuery>
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/depot_recurrence.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/services/service_transaction.h"
#include "core/services/service_recurrence.h"
#include "core/modele/filtre_transactions.h"
#include "registre_tests.h"

class TestServiceRecurrence : public QObject
{
    Q_OBJECT
private:
    static Recurrence mensuelle(const QString &nom, int jour, const QDate &debut)
    {
        Recurrence r; r.nom=nom; r.type=TypeTransaction::depense; r.montant_cents=90000;
        r.compte_id=1; r.categorie_id=1; r.periode=PeriodeRecurrence::Mensuelle;
        r.jour_du_mois=jour; r.date_debut=debut; return r;
    }
private slots:
    void initTestCase() { qRegisterMetaType<Transaction>("Transaction"); }
    void generation_idempotente_et_dates_planifiees()
    {
        GestionnaireBase base; QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCompte dc(&base); Compte c; c.nom=QStringLiteral("Courant"); QVERIFY(dc.inserer(c)>0);
        DepotCategorie dcat(&base); DepotTransaction dt(&base); DepotRecurrence dr(&base);
        ServiceTransaction st(&dt,&dc,&dcat,nullptr,&base); ServiceRecurrence sr(&dr,&dt,&st,&base);
        const int id=sr.creer(mensuelle(QStringLiteral("Loyer"),1,QDate(2026,12,1))).id_cree(); QVERIFY(id>0);
        QSignalSpy modifications(&st,&ServiceTransaction::transactions_modifiees);
        QCOMPARE(sr.generer_echeances(QDate(2026,12,1)).id_cree(),qint64(1));
        QCOMPARE(sr.generer_echeances(QDate(2026,12,1)).id_cree(),qint64(0));
        QCOMPARE(dt.lister(FiltreTransactions()).size(),1);
        const Transaction t=dt.lister(FiltreTransactions()).first(); QCOMPARE(t.date_operation,QDate(2026,12,1)); QCOMPARE(t.echeance,QDate(2026,12,1)); QCOMPARE(t.recurrence_id,id);
        QCOMPARE(modifications.count(),1);
    }
    void rattrapage_plus_de_trois_exige_confirmation_et_est_atomique()
    {
        GestionnaireBase base; QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCompte dc(&base); Compte c; c.nom=QStringLiteral("Courant"); QVERIFY(dc.inserer(c)>0);
        DepotTransaction dt(&base); DepotCategorie dcat(&base); DepotRecurrence dr(&base);
        ServiceTransaction st(&dt,&dc,&dcat,nullptr,&base); ServiceRecurrence sr(&dr,&dt,&st,&base);
        const int id=sr.creer(mensuelle(QStringLiteral("Abonnement"),1,QDate(2026,9,1))).id_cree(); QVERIFY(id>0);
        QCOMPARE(sr.compter_dues(QDate(2026,12,1)),4);
        const Resultat refus=sr.generer_echeances(QDate(2026,12,1),false); QVERIFY(!refus.est_succes());
        QCOMPARE(dt.lister(FiltreTransactions()).size(),0); QVERIFY(!dr.trouver(id).derniere_generation.isValid());
        const Resultat accepte=sr.generer_echeances(QDate(2026,12,1),true); QVERIFY(accepte.est_succes()); QCOMPARE(accepte.id_cree(),qint64(4));
        QCOMPARE(dt.lister(FiltreTransactions()).size(),4); QCOMPARE(dr.trouver(id).derniere_generation,QDate(2026,12,1));
    }
    void suspension_edition_future_et_suppression_preserve_historique()
    {
        GestionnaireBase base; QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCompte dc(&base); Compte c; c.nom=QStringLiteral("Courant"); QVERIFY(dc.inserer(c)>0);
        DepotTransaction dt(&base); DepotCategorie dcat(&base); DepotRecurrence dr(&base);
        ServiceTransaction st(&dt,&dc,&dcat,nullptr,&base); ServiceRecurrence sr(&dr,&dt,&st,&base);
        const int id=sr.creer(mensuelle(QStringLiteral("Salaire"),1,QDate(2026,11,1))).id_cree(); QVERIFY(id>0);
        QVERIFY(sr.definir_active(id,false).est_succes()); QCOMPARE(sr.generer_echeances(QDate(2026,12,1)).id_cree(),qint64(0));
        QVERIFY(sr.definir_active(id,true).est_succes());
        Recurrence modifiee=sr.trouver(id); modifiee.montant_cents=120000;
        QVERIFY(!sr.modifier(modifiee,QDate(2026,11,2)).est_succes()); // échéance due mais non générée : pas de réécriture rétroactive
        QCOMPARE(sr.generer_echeances(QDate(2026,11,1)).id_cree(),qint64(1));
        QVERIFY(sr.modifier(modifiee,QDate(2026,11,2)).est_succes());
        QCOMPARE(dt.lister(FiltreTransactions()).first().montant,qint64(90000));
        QVERIFY(sr.supprimer(id).est_succes());
        const Transaction conservee=dt.lister(FiltreTransactions()).first(); QCOMPARE(conservee.recurrence_id,0); QCOMPARE(conservee.montant,qint64(90000));
    }
    void deux_modeles_meme_jour_sont_distincts_et_badge_inclusif()
    {
        GestionnaireBase base; QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCompte dc(&base); Compte c; c.nom=QStringLiteral("Courant"); QVERIFY(dc.inserer(c)>0);
        DepotTransaction dt(&base); DepotCategorie dcat(&base); DepotRecurrence dr(&base);
        ServiceTransaction st(&dt,&dc,&dcat,nullptr,&base); ServiceRecurrence sr(&dr,&dt,&st,&base);
        QVERIFY(sr.creer(mensuelle(QStringLiteral("A"),30,QDate(2026,11,30))).est_succes());
        QVERIFY(sr.creer(mensuelle(QStringLiteral("B"),30,QDate(2026,11,30))).est_succes());
        QCOMPARE(sr.compter_dans_les_jours(QDate(2026,11,30),7),2);
        QCOMPARE(sr.generer_echeances(QDate(2026,11,30)).id_cree(),qint64(2));
        QCOMPARE(dt.lister(FiltreTransactions()).size(),2);
    }
};
DECLARER_TEST(TestServiceRecurrence)
#include "test_service_recurrence.moc"
