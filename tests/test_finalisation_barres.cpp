#include <QtTest>
#include <QSqlQuery>
#include <QSqlError>
#include <QListWidget>
#include <QGraphicsRectItem>
#include <limits>
#include "core/donnees/gestionnaire_base.h"
#include "core/donnees/depot_budget.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/depot_parametre.h"
#include "core/services/service_budget.h"
#include "core/services/service_parametres.h"
#include "ui/graphiques/graphiques.h"
#include "registre_tests.h"
#ifdef CASHFLOOD_AVEC_GRAPHIQUES
#include <QtCharts/QChartView>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
QT_CHARTS_USE_NAMESPACE
#endif
class TestFinalisationBarres : public QObject {
 Q_OBJECT
private slots:
 void souris_sur_barre() {
#ifndef CASHFLOOD_AVEC_GRAPHIQUES
  QSKIP("Qt Charts indisponible.");
#else
  GestionnaireBase b; QVERIFY(b.ouvrir(":memory:").est_succes()); QSqlQuery q(b.base());
  QVERIFY(q.exec("INSERT INTO comptes (nom, ordre) VALUES ('Caisse',1)")); int compte=q.lastInsertId().toInt();
  QVERIFY(q.exec("INSERT INTO categories (nom, ordre) VALUES ('Essai',1)")); int categorie=q.lastInsertId().toInt();
  for(int i=0;i<2;++i) { QVERIFY(q.prepare("INSERT INTO transactions (compte_id,categorie_id,type,montant,date_operation,description) VALUES (?,?,?,?,?,'')")); q.addBindValue(compte);q.addBindValue(categorie);q.addBindValue(i ? "depense" : "revenu");q.addBindValue(i ? 100 : 200);q.addBindValue(QDate::currentDate().toString(Qt::ISODate));QVERIFY(q.exec()); }
  DepotBudget db(&b); DepotTransaction dt(&b); DepotParametre dp(&b); ServiceParametres params(&dp); ServiceBudget s(&db,&dt,&params,&b);
  QWidget *v=Graphiques::creer_vue(&s,nullptr); QVERIFY(v); v->resize(1000,700); v->show(); QTest::qWait(100);
  auto *vue=v->findChild<QChartView *>("graphique_mois"); auto *liste=v->findChild<QListWidget *>("liste_barres"); QVERIFY(vue); QVERIFY(liste);
  auto *serie=qobject_cast<QBarSeries *>(vue->chart()->series().first()); QVERIFY(serie); const int n=serie->barSets().first()->count(); QVERIFY(n>0);
  QSignalSpy survol(serie,SIGNAL(hovered(bool,int,QBarSet*))); QSignalSpy clic(serie,SIGNAL(clicked(int,QBarSet*)));
  QRectF aire=vue->chart()->plotArea(); const qreal bande=aire.width()/n, groupe=bande*serie->barWidth();
  QPointF coord(aire.left()+bande*(n-0.5)-groupe/4,aire.bottom()-aire.height()*(100.0/220.0));
  QPoint point=vue->mapFromScene(vue->chart()->mapToScene(coord)); QTest::mouseMove(vue->viewport(),point); QTest::qWait(80);
  QVERIFY2(!survol.isEmpty(),"Survol souris Qt non détecté"); int stable=survol.count(); QTest::qWait(200); QCOMPARE(survol.count(),stable);
  QTest::mouseClick(vue->viewport(),Qt::LeftButton,Qt::NoModifier,point); QTest::qWait(30); QVERIFY(!clic.isEmpty()); QCOMPARE(liste->currentRow(),(n-1)*2);
  QGraphicsRectItem *cadre=nullptr; for(auto *item:vue->chart()->childItems()) if(item->data(0).toString()==QStringLiteral("surbrillance_barre")) cadre=dynamic_cast<QGraphicsRectItem *>(item);
  QVERIFY(cadre); QVERIFY(cadre->isVisible()); QVERIFY(cadre->rect().contains(coord));
  // Le rectangle doit suivre l'autre série après déplacement réel du pointeur.
  QPointF coord2(aire.left()+bande*(n-0.5)+groupe/4,aire.bottom()-aire.height()*(50.0/220.0));
  point=vue->mapFromScene(vue->chart()->mapToScene(coord2)); QTest::mouseMove(vue->viewport(),point); QTest::mouseClick(vue->viewport(),Qt::LeftButton,Qt::NoModifier,point); QTest::qWait(30);
  QCOMPARE(liste->currentRow(),(n-1)*2+1); QVERIFY(cadre->isVisible()); QVERIFY(cadre->rect().contains(coord2));
  delete v;
#endif
 }
 void depassement_mensuel_explicite() {
  GestionnaireBase b; QVERIFY(b.ouvrir(":memory:").est_succes()); QSqlQuery q(b.base());
  QVERIFY(q.exec("INSERT INTO comptes (nom, ordre) VALUES ('Caisse',1)")); const int compte=q.lastInsertId().toInt();
  QVERIFY(q.exec("INSERT INTO categories (nom, ordre) VALUES ('Essai',1)")); const int categorie=q.lastInsertId().toInt();
  const QDate aujourd=QDate::currentDate();
  for(int i=0;i<3;++i) {
   QVERIFY(q.prepare("INSERT INTO transactions (compte_id,categorie_id,type,montant,date_operation,description) VALUES (?,?,?,?,?,'')"));
   q.addBindValue(compte); q.addBindValue(categorie); q.addBindValue(i==2 ? "depense" : "revenu");
   q.addBindValue(QVariant::fromValue<qint64>(i==0 ? std::numeric_limits<qint64>::max() : (i==1 ? 1 : 5)));
   q.addBindValue(aujourd.toString(Qt::ISODate)); QVERIFY2(q.exec(),qPrintable(q.lastError().text()));
  }
  DepotBudget db(&b); DepotTransaction dt(&b); DepotParametre dp(&b); ServiceParametres params(&dp); ServiceBudget s(&db,&dt,&params,&b);
  const auto totaux=s.totaux_par_mois(aujourd,1); QCOMPARE(totaux.size(),1); QVERIFY(totaux[0].revenus_debordement); QVERIFY(!totaux[0].depenses_debordement); QCOMPARE(totaux[0].depenses,qint64(5));
#ifdef CASHFLOOD_AVEC_GRAPHIQUES
  QWidget *v=Graphiques::creer_vue(&s,nullptr); QVERIFY(v); v->resize(960,600); v->show(); QTest::qWait(80);
  auto *liste=v->findChild<QListWidget *>("liste_barres"); QVERIFY(liste); QVERIFY(liste->count()>=2);
  QVERIFY(liste->item(liste->count()-2)->text().contains(QString::fromUtf8("indisponible (dépassement)")));
  QVERIFY(liste->item(liste->count()-1)->text().contains("5 FCFA"));
  auto *chart=v->findChild<QChartView *>("graphique_mois"); QVERIFY(chart); QVERIFY(chart->chart()->title().contains(QString::fromUtf8("dépassement")));
  auto *serie=qobject_cast<QBarSeries *>(chart->chart()->series().first()); QVERIFY(serie); QCOMPARE(serie->barSets().first()->at(serie->barSets().first()->count()-1),qreal(0));
  delete v;
#endif
 }
};
DECLARER_TEST(TestFinalisationBarres)
#include "test_finalisation_barres.moc"
