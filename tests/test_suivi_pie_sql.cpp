#include <QtTest>
#include <QSqlQuery>
#include <QSqlError>
#include <QLabel>
#include <QListWidget>
#include <QElapsedTimer>
#ifdef CASHFLOOD_AVEC_GRAPHIQUES
#include <QtCharts/QChartView>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
QT_CHARTS_USE_NAMESPACE
#endif
#include <limits>
#include "core/donnees/gestionnaire_base.h"
#include "core/donnees/depot_budget.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/depot_parametre.h"
#include "core/services/service_parametres.h"
#include "core/services/service_budget.h"
#include "ui/graphiques/graphiques.h"
#include "registre_tests.h"
class TestSuiviPieSql : public QObject {
 Q_OBJECT
 struct Fixture {
  GestionnaireBase base; DepotBudget db{&base}; DepotTransaction dt{&base}; DepotCategorie dc{&base}; DepotParametre dp{&base}; ServiceParametres params{&dp}; ServiceBudget service{&db,&dt,&params,&base,&dc};
  int compte=0, categorie=0;
  bool initialiser() {
   if(!base.ouvrir(":memory:").est_succes()) return false; QSqlQuery q(base.base());
   if(!q.exec("INSERT INTO comptes (nom,ordre) VALUES ('Test',1)")) return false; compte=q.lastInsertId().toInt();
   if(!q.exec("INSERT INTO categories (nom,ordre) VALUES ('Test pie',30)")) return false; categorie=q.lastInsertId().toInt(); return true;
  }
  bool ajouter(qint64 montant,int cat=0) { QSqlQuery q(base.base());
   if(!q.prepare("INSERT INTO transactions (compte_id,categorie_id,type,montant,date_operation,description) VALUES (?,?,'depense',?,?,'')")) return false;
   q.addBindValue(compte); q.addBindValue(cat ? cat : categorie); q.addBindValue(QVariant::fromValue<qint64>(montant)); q.addBindValue(QDate::currentDate().toString(Qt::ISODate)); return q.exec();
  }
 };
private slots:
 void vide_normal_et_erreur_sql() {
  Fixture f; QVERIFY(f.initialiser()); bool ok=false;
  QCOMPARE(f.service.depenses_par_categorie(QDate::currentDate(),&ok).size(),0); QVERIFY(ok);
  QVERIFY(f.ajouter(123)); auto r=f.service.depenses_par_categorie(QDate::currentDate(),&ok); QVERIFY(ok); QCOMPARE(r.size(),1); QCOMPARE(r[0].montant,qint64(123));
  QSqlQuery q(f.base.base()); QVERIFY(q.exec("DROP TABLE transactions")); r=f.service.depenses_par_categorie(QDate::currentDate(),&ok); QVERIFY(!ok); QVERIFY(r.isEmpty());
 }
 void debordement_sql_et_affichage() {
  Fixture f; QVERIFY(f.initialiser()); QVERIFY(f.ajouter(std::numeric_limits<qint64>::max())); QVERIFY(f.ajouter(1)); bool ok=true;
  auto r=f.service.depenses_par_categorie(QDate::currentDate(),&ok); QVERIFY(!ok); QVERIFY(r.isEmpty());
#ifdef CASHFLOOD_AVEC_GRAPHIQUES
  QWidget *v=Graphiques::creer_vue(&f.service,nullptr); QVERIFY(v); v->resize(960,600); v->show(); QTest::qWait(80);
  auto *detail=v->findChild<QLabel *>("detail_categories"); auto *legende=v->findChild<QListWidget *>("legende_categories"); QVERIFY(detail); QVERIFY(legende);
  QVERIFY(detail->text().contains(QString::fromUtf8("dépassement"))); QVERIFY(!legende->isVisible());
  if(!qEnvironmentVariableIsEmpty("PIE_ERREUR_CAPTURE")) QVERIFY(v->grab().save(qEnvironmentVariable("PIE_ERREUR_CAPTURE")));
  delete v;
#endif
 }
 void depassement_total_entre_categories() {
  Fixture f; QVERIFY(f.initialiser()); QSqlQuery q(f.base.base()); QVERIFY(q.exec("INSERT INTO categories (nom,ordre) VALUES ('Autre pie',31)")); int autre=q.lastInsertId().toInt();
  QVERIFY(f.ajouter(std::numeric_limits<qint64>::max(),f.categorie)); QVERIFY(f.ajouter(1,autre)); bool ok=false;
  auto r=f.service.depenses_par_categorie(QDate::currentDate(),&ok); QVERIFY(ok); QCOMPARE(r.size(),2);
#ifdef CASHFLOOD_AVEC_GRAPHIQUES
  QWidget *v=Graphiques::creer_vue(&f.service,nullptr); QVERIFY(v); v->resize(960,600); v->show(); QTest::qWait(80);
  auto *detail=v->findChild<QLabel *>("detail_categories"); QVERIFY(detail); QVERIFY(detail->text().contains(QString::fromUtf8("dépassement"))); delete v;
#endif
 }
 void mesure_evenements_survol() {
#ifdef CASHFLOOD_AVEC_GRAPHIQUES
  Fixture f; QVERIFY(f.initialiser()); QVERIFY(f.ajouter(12345)); QSqlQuery q(f.base.base()); QVERIFY(q.exec("INSERT INTO categories (nom,ordre) VALUES ('Mesure',31)")); QVERIFY(f.ajouter(8000,q.lastInsertId().toInt()));
  QWidget *v=Graphiques::creer_vue(&f.service,nullptr); QVERIFY(v); v->resize(960,600); v->show(); QTest::qWait(80);
  auto *vue=v->findChild<QChartView *>("graphique_categories"); QVERIFY(vue); auto *serie=qobject_cast<QPieSeries *>(vue->chart()->series().first()); QVERIFY(serie); QCOMPARE(serie->count(),2);
  QSignalSpy a(serie->slices()[0],SIGNAL(hovered(bool))), b(serie->slices()[1],SIGNAL(hovered(bool))); QPoint points[2]; bool vu[2]={false,false};
  for(int y=4;y<vue->viewport()->height()-4 && !(vu[0] && vu[1]);y+=7) for(int x=4;x<vue->viewport()->width()-4 && !(vu[0] && vu[1]);x+=7) {
   QTest::mouseMove(vue->viewport(),QPoint(x,y)); QCoreApplication::processEvents(); int i=vue->chart()->property("survol_categorie").toInt(); if(i>=0 && i<2) {points[i]=QPoint(x,y);vu[i]=true;}
  }
  QVERIFY(vu[0]); QVERIFY(vu[1]); a.clear(); b.clear(); QElapsedTimer chrono; chrono.start(); qint64 maximum_ns=0;
  for(int i=0;i<100;++i) { QElapsedTimer tour; tour.start(); QTest::mouseMove(vue->viewport(),points[i%2]); QCoreApplication::processEvents(); maximum_ns=qMax(maximum_ns,tour.nsecsElapsed()); }
  const qint64 duree=chrono.elapsed(); QVERIFY(a.count()>10); QVERIFY(b.count()>10); QVERIFY(!serie->slices()[0]->isExploded()); QVERIFY(!serie->slices()[1]->isExploded());
  qInfo() << "Mesure offscreen sur 100 mouvements :" << duree << "ms, maximum événement :" << maximum_ns/1000000.0 << "ms ; signaux" << a.count() << b.count(); delete v;
#else
  QSKIP("Qt Charts indisponible");
#endif
 }
 void mesure_evenements_barres() {
#ifdef CASHFLOOD_AVEC_GRAPHIQUES
  Fixture f; QVERIFY(f.initialiser()); QVERIFY(f.ajouter(100)); QSqlQuery q(f.base.base());
  QVERIFY(q.prepare("INSERT INTO transactions (compte_id,categorie_id,type,montant,date_operation,description) VALUES (?,?,'revenu',200,?,'')")); q.addBindValue(f.compte); q.addBindValue(f.categorie); q.addBindValue(QDate::currentDate().toString(Qt::ISODate)); QVERIFY(q.exec());
  QWidget *v=Graphiques::creer_vue(&f.service,nullptr); QVERIFY(v); v->resize(960,600); v->show(); QTest::qWait(80);
  auto *vue=v->findChild<QChartView *>("graphique_mois"); QVERIFY(vue); auto *serie=qobject_cast<QBarSeries *>(vue->chart()->series().first()); QVERIFY(serie); int n=serie->barSets().first()->count(); QVERIFY(n>0);
  QRectF aire=vue->chart()->plotArea(); qreal bande=aire.width()/n, groupe=bande*serie->barWidth();
  QPointF c1(aire.left()+bande*(n-0.5)-groupe/4,aire.bottom()-aire.height()*(100.0/220.0));
  QPointF c2(aire.left()+bande*(n-0.5)+groupe/4,aire.bottom()-aire.height()*(50.0/220.0));
  const QPoint points[]={vue->mapFromScene(vue->chart()->mapToScene(c1)),vue->mapFromScene(vue->chart()->mapToScene(c2))};
  int evenements=0; connect(serie,&QBarSeries::hovered,v,[&evenements](bool,int,QBarSet *){++evenements;}); QElapsedTimer chrono; chrono.start(); qint64 maximum=0;
  for(int i=0;i<100;++i) { QElapsedTimer tour; tour.start(); QTest::mouseMove(vue->viewport(),points[i%2]); QCoreApplication::processEvents(); maximum=qMax(maximum,tour.nsecsElapsed()); }
  const qint64 total=chrono.elapsed(); QVERIFY(evenements>10); qInfo() << "Mesure barres offscreen sur 100 mouvements :" << total << "ms, maximum evenement :" << maximum/1000000.0 << "ms ; signaux" << evenements; delete v;
#else
  QSKIP("Qt Charts indisponible");
#endif
 }
 void capture_pie_normal() {
#ifdef CASHFLOOD_AVEC_GRAPHIQUES
  Fixture f; QVERIFY(f.initialiser()); QVERIFY(f.ajouter(12345)); QSqlQuery q(f.base.base()); QVERIFY(q.exec("INSERT INTO categories (nom,ordre) VALUES ('Autre pie',31)")); QVERIFY(f.ajouter(8000,q.lastInsertId().toInt()));
  QWidget *v=Graphiques::creer_vue(&f.service,nullptr); QVERIFY(v); v->resize(960,600); v->show(); QTest::qWait(80); auto *liste=v->findChild<QListWidget *>("legende_categories"); QVERIFY(liste); liste->setCurrentRow(0); QTest::qWait(30);
  if(!qEnvironmentVariableIsEmpty("PIE_NORMAL_CAPTURE")) QVERIFY(v->grab().save(qEnvironmentVariable("PIE_NORMAL_CAPTURE"))); delete v;
#else
  QSKIP("Qt Charts indisponible");
#endif
 }
};
DECLARER_TEST(TestSuiviPieSql)
#include "test_suivi_pie_sql.moc"
