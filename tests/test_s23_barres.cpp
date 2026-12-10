#include <QtTest>
#include <QListWidget>
#include <QLabel>
#include <QCheckBox>
#include <QSqlQuery>
#include <QSqlError>
#include "ui/graphiques/graphiques.h"
#include "core/formatage_montant.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/donnees/depot_budget.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/depot_parametre.h"
#include "core/services/service_parametres.h"
#include "core/services/service_budget.h"
#include "registre_tests.h"
#ifdef CASHFLOOD_AVEC_GRAPHIQUES
#include <QtCharts/QChartView>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
QT_CHARTS_USE_NAMESPACE
#endif
class TestS23Barres : public QObject {
 Q_OBJECT
private slots:
 void repli_et_service_absent() {
   QWidget *v=Graphiques::creer_vue(nullptr,nullptr);
   if (!Graphiques::disponibles()) { QVERIFY(!v); QVERIFY(!Graphiques::message_indisponible().isEmpty()); return; }
   QVERIFY(v); v->resize(960,600); v->show(); QTest::qWait(30); QVERIFY(v->findChild<QLabel *>("etat_graphiques")); delete v;
 }
 void series_mois_clavier_et_exactitude() {
#ifndef CASHFLOOD_AVEC_GRAPHIQUES
   QSKIP("Interaction disponible seulement avec Qt Charts.");
#else
   GestionnaireBase b; QVERIFY(b.ouvrir(":memory:").est_succes()); QSqlQuery q(b.base());
   QVERIFY(q.exec("INSERT INTO comptes (nom, ordre) VALUES ('Caisse', 1)")); int compte=q.lastInsertId().toInt();
   QVERIFY(q.exec("INSERT INTO categories (nom, ordre) VALUES ('Test', 1)")); int categorie=q.lastInsertId().toInt();
   const QDate maintenant=QDate::currentDate();
   for (int k=0;k<2;++k) for(int t=0;t<2;++t) {
     QVERIFY(q.prepare("INSERT INTO transactions (compte_id,categorie_id,type,montant,date_operation,description) VALUES (?,?,?,?,?,'')"));
     q.addBindValue(compte); q.addBindValue(categorie); q.addBindValue(t ? "depense" : "revenu");
     q.addBindValue(k==0 && t==0 ? QVariant::fromValue<qint64>(9007199254740993LL) : QVariant(100*k+10*t+1));
     q.addBindValue(maintenant.addMonths(-k).toString(Qt::ISODate)); QVERIFY2(q.exec(),qPrintable(q.lastError().text()));
   }
   DepotBudget db(&b); DepotTransaction dt(&b); DepotCategorie dc(&b); DepotParametre dp(&b); ServiceParametres params(&dp); ServiceBudget service(&db,&dt,&params,&b,&dc);
   QWidget *v=Graphiques::creer_vue(&service,nullptr); QVERIFY(v); v->resize(1000,700); v->show(); QTest::qWait(80);
   auto *liste=v->findChild<QListWidget *>("liste_barres"); auto *detail=v->findChild<QLabel *>("detail_barres"); auto *anim=v->findChild<QCheckBox *>("animation_barres"); auto *chart=v->findChild<QChartView *>("graphique_mois");
   QVERIFY(liste); QVERIFY(detail); QVERIFY(anim); QVERIFY(chart); QVERIFY(!anim->isChecked()); QVERIFY(liste->count()>=6);
   int dernier=liste->count()-2; QVERIFY(liste->item(dernier)->text().contains(formater_montant(9007199254740993LL))); QVERIFY(liste->item(dernier+1)->text().contains("11 FCFA"));
   QVERIFY(liste->item(dernier)->text().contains(maintenant.addDays(1-maintenant.day()).toString("dd/MM/yyyy")));
   auto *series=qobject_cast<QBarSeries *>(chart->chart()->series().first()); QVERIFY(series); auto sets=series->barSets(); QCOMPARE(sets.size(),2);
   series->hovered(true, dernier/2, sets[1]); QCOMPARE(detail->text(),liste->item(dernier+1)->text());
   series->clicked(dernier/2,sets[0]); QCOMPARE(liste->currentRow(),dernier);
   series->hovered(false,dernier/2,sets[1]); QCOMPARE(detail->text(),liste->item(dernier)->text());
   liste->setFocus(); QTest::keyClick(liste,Qt::Key_Down); QCOMPARE(liste->currentRow(),dernier+1); QCOMPARE(detail->text(),liste->currentItem()->text());
   const QDate date=liste->currentItem()->data(Qt::UserRole).toDate(); const int type=liste->currentItem()->data(Qt::UserRole+1).toInt();
   Graphiques::rafraichir(v); QCOMPARE(liste->currentItem()->data(Qt::UserRole).toDate(),date); QCOMPARE(liste->currentItem()->data(Qt::UserRole+1).toInt(),type);
   anim->setChecked(true); QCOMPARE(chart->chart()->animationOptions(), QChart::SeriesAnimations); anim->setChecked(false); QCOMPARE(chart->chart()->animationOptions(),QChart::NoAnimation);
   QVERIFY(q.exec("SELECT count(*) FROM transactions")); QVERIFY(q.next()); QCOMPARE(q.value(0).toInt(),4);
   if(!qEnvironmentVariableIsEmpty("S23_CAPTURE")) { v->resize(960,600); QTest::qWait(150); v->grab().save(qEnvironmentVariable("S23_CAPTURE")); }
   delete v;
#endif
 }
};
DECLARER_TEST(TestS23Barres)
#include "test_s23_barres.moc"
