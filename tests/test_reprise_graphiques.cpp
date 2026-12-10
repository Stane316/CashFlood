#include <QtTest>
#include <QSqlQuery>
#include <QListWidget>
#include <QCheckBox>
#include <QPushButton>
#include <QDir>
#include "registre_tests.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/donnees/depot_budget.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/depot_parametre.h"
#include "core/services/service_parametres.h"
#include "core/services/service_budget.h"
#include "ui/graphiques/graphiques.h"
#ifdef CASHFLOOD_AVEC_GRAPHIQUES
#include <QtCharts/QChartView>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
QT_CHARTS_USE_NAMESPACE
#endif
class TestRepriseGraphiques : public QObject {
 Q_OBJECT
private slots:
 void entree_rejeu_decompte_et_mouvement_reduit() {
#ifndef CASHFLOOD_AVEC_GRAPHIQUES
  QSKIP("Qt Charts indisponible");
#else
  GestionnaireBase base; QVERIFY(base.ouvrir(":memory:").est_succes()); QSqlQuery q(base.base());
  QVERIFY(q.exec("INSERT INTO comptes (nom,ordre) VALUES ('Caisse',1)")); int compte=q.lastInsertId().toInt();
  QVERIFY(q.exec("INSERT INTO categories (nom,couleur,ordre) VALUES ('A','#ff375f',101)")); int a=q.lastInsertId().toInt();
  QVERIFY(q.exec("INSERT INTO categories (nom,couleur,ordre) VALUES ('B','#ff375f',102)")); int b=q.lastInsertId().toInt();
  const qint64 montants[]={94000,146000}; const int cats[]={a,b};
  for(int i=0;i<2;i++) { QVERIFY(q.prepare("INSERT INTO transactions (compte_id,categorie_id,type,montant,date_operation,description) VALUES (?,?,'depense',?,?,'')")); q.addBindValue(compte); q.addBindValue(cats[i]); q.addBindValue(montants[i]); q.addBindValue(QDate::currentDate().toString(Qt::ISODate)); QVERIFY(q.exec()); }
  DepotBudget db(&base); DepotTransaction dt(&base); DepotCategorie dc(&base); DepotParametre dp(&base); ServiceParametres params(&dp); ServiceBudget service(&db,&dt,&params,&base,&dc);
  QWidget *v=Graphiques::creer_vue(&service,nullptr); QVERIFY(v); v->resize(960,600); v->show(); QTest::qWait(100);
  auto *pie=v->findChild<QChartView *>("graphique_categories"); auto *bar=v->findChild<QChartView *>("graphique_mois"); auto *liste=v->findChild<QListWidget *>("legende_categories");
  auto *rejouer=v->findChild<QPushButton *>("rejouer_graphiques"); auto *reduire=v->findChild<QCheckBox *>("reduire_mouvements_graphiques"); QVERIFY(pie && bar && liste && rejouer && reduire);
  QVERIFY(pie->chart()->property("progression_radiale").toDouble()<1.0); QTest::qWait(700);
  QCOMPARE(pie->chart()->property("progression_radiale").toDouble(),1.0);
  QCOMPARE(bar->chart()->property("progression_barres").toDouble(),1.0);
  auto *serie=qobject_cast<QPieSeries *>(pie->chart()->series().first()); QVERIFY(serie); QCOMPARE(serie->count(),2);
  QVERIFY(serie->slices()[0]->brush().color()!=serie->slices()[1]->brush().color());
  int choix=-1; for(int i=0;i<liste->count();++i) if(liste->item(i)->data(Qt::UserRole).toInt()==a) choix=i; QVERIFY(choix>=0);
  QCOMPARE(pie->chart()->property("montant_courant").toLongLong(),qint64(240000));
  liste->setCurrentRow(choix); QTest::qWait(150); qint64 inter=pie->chart()->property("montant_courant").toLongLong(); QVERIFY(inter<240000 && inter>94000);
  QTest::qWait(500); QCOMPARE(pie->chart()->property("montant_courant").toLongLong(),qint64(94000));
  QString dir=qEnvironmentVariable("REPRISE_PREUVES"); if(!dir.isEmpty()) {QDir().mkpath(dir); QVERIFY(v->grab().save(dir+"/graphiques_final.png"));}
  liste->setCurrentRow(-1); QTest::qWait(550); QCOMPARE(pie->chart()->property("montant_courant").toLongLong(),qint64(240000));
  rejouer->click(); QVERIFY(pie->chart()->property("progression_radiale").toDouble()<1); QTest::qWait(750); QCOMPARE(pie->chart()->property("progression_radiale").toDouble(),1.0);
  QTest::qWait(800); QCOMPARE(bar->chart()->property("progression_barres").toDouble(),1.0);
  reduire->setChecked(true); QVERIFY(!rejouer->isEnabled()); liste->setCurrentRow(choix); QCOMPARE(pie->chart()->property("montant_courant").toLongLong(),qint64(94000));
  delete v;
#endif
 }
};
DECLARER_TEST(TestRepriseGraphiques)
#include "test_reprise_graphiques.moc"
