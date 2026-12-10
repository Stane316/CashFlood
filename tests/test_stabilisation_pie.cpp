#include <QtTest>
#include <QListWidget>
#include <QLabel>
#include <QCheckBox>
#include <QSqlQuery>
#include "ui/graphiques/graphiques.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/donnees/depot_budget.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/depot_parametre.h"
#include "core/services/service_parametres.h"
#include "core/services/service_budget.h"
#include "registre_tests.h"
#include "core/modele/palette_categories.h"
#include "ui/theme.h"
#ifdef CASHFLOOD_AVEC_GRAPHIQUES
#include <QtCharts/QChartView>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
QT_CHARTS_USE_NAMESPACE
#endif
class TestStabilisationPie : public QObject {
 Q_OBJECT
private slots:
 void contraste_palette_clair_sombre() {
  QStringList couleurs=PaletteCategories::couleurs(); couleurs << QStringLiteral("#ffffff") << QStringLiteral("#000000") << QStringLiteral("#ffff00");
  const QStringList fonds=QStringList() << QStringLiteral("#ffffff") << QStringLiteral("#191d25");
  for(const QString &fond : fonds) for(const QString &couleur : couleurs) {
   const QString peinte=PaletteCategories::teinte_lisible(couleur,fond);
   QVERIFY2(PaletteCategories::contraste(peinte,fond)>=3.0,qPrintable(couleur + QStringLiteral(" sur ") + fond));
  }
 }
 void survol_et_selection_ne_deplacent_pas_les_parts() {
#ifndef CASHFLOOD_AVEC_GRAPHIQUES
 QSKIP("Qt Charts indisponible");
#else
 GestionnaireBase b; QVERIFY(b.ouvrir(":memory:").est_succes()); QSqlQuery q(b.base());
 QVERIFY(q.exec("INSERT INTO comptes (nom, ordre) VALUES ('Caisse',1)")); const int compte=q.lastInsertId().toInt();
 QVERIFY(q.exec("SELECT id FROM categories ORDER BY id LIMIT 2")); QList<int> ids; while(q.next()) ids<<q.value(0).toInt(); QCOMPARE(ids.size(),2);
 for(int i=0;i<2;++i) { QVERIFY(q.prepare("INSERT INTO transactions (compte_id,categorie_id,type,montant,date_operation,description) VALUES (?,?,'depense',?,?,'')")); q.addBindValue(compte); q.addBindValue(ids[i]); q.addBindValue(100+i); q.addBindValue(QDate::currentDate().toString(Qt::ISODate)); QVERIFY(q.exec()); }
 DepotBudget db(&b); DepotTransaction dt(&b); DepotCategorie dc(&b); DepotParametre dp(&b); ServiceParametres params(&dp); ServiceBudget service(&db,&dt,&params,&b,&dc);
 QWidget *v=Graphiques::creer_vue(&service,nullptr); QVERIFY(v); v->resize(960,600); v->show(); QTest::qWait(70);
 auto *chart=v->findChild<QChartView *>("graphique_categories"); auto *liste=v->findChild<QListWidget *>("legende_categories"); QVERIFY(chart); QVERIFY(liste);
 auto *s=qobject_cast<QPieSeries *>(chart->chart()->series().first()); QVERIFY(s); QCOMPARE(s->count(),2);
 // Événements souris Qt sur le viewport : localiser un point qui survole une tranche,
 // puis vérifier que le pointeur immobile ne déclenche pas un cycle enter/leave.
 QSignalSpy espion0(s->slices()[0], SIGNAL(hovered(bool)));
 QSignalSpy espion1(s->slices()[1], SIGNAL(hovered(bool)));
 bool touche=false; QPoint point;
 for (int y=5; y<chart->viewport()->height()-5 && !touche; y+=8) {
  for (int x=5; x<chart->viewport()->width()-5 && !touche; x+=8) {
   const int avant=espion0.count()+espion1.count(); QTest::mouseMove(chart->viewport(),QPoint(x,y)); QCoreApplication::processEvents();
   if (espion0.count()+espion1.count()>avant &&
       ((!espion0.isEmpty() && espion0.last().at(0).toBool()) || (!espion1.isEmpty() && espion1.last().at(0).toBool()))) { touche=true; point=QPoint(x,y); }
  }
 }
 QVERIFY2(touche,"Aucune tranche atteinte par les événements souris du banc offscreen");
 const int tranche=chart->chart()->property("survol_categorie").toInt(); QVERIFY(tranche>=0); QVERIFY(tranche<liste->count());
 auto *detail=v->findChild<QLabel *>("detail_categories"); QVERIFY(detail); QCOMPARE(detail->text(),liste->item(tranche)->data(Qt::UserRole+1).toString());
 QVERIFY(detail->text().contains("FCFA")); QVERIFY(detail->text().contains("%")); QVERIFY(detail->text().contains("du "));
 QCOMPARE(chart->chart()->animationOptions(),QChart::NoAnimation);
 for (auto *part : s->slices()) { QCOMPARE(part->brush().color().alpha(),255); QVERIFY(PaletteCategories::contraste(part->brush().color().name(),Theme::fondSurface())>=3.0); }
 QTest::qWait(50); const int immobile=espion0.count()+espion1.count(); QTest::qWait(300);
 QCOMPARE(espion0.count()+espion1.count(),immobile);
 for(int repetition=0;repetition<20;++repetition) { QTest::mouseMove(chart->viewport(),point); QCoreApplication::processEvents(); }
 QCOMPARE(espion0.count()+espion1.count(),immobile);
 // Signaux explicites : la géométrie ne doit jamais changer entre entrée et sortie.
 for(int cycle=0;cycle<100;++cycle) { s->slices()[0]->hovered(true); QVERIFY(!s->slices()[0]->isExploded()); s->slices()[0]->hovered(false); QVERIFY(!s->slices()[0]->isExploded()); }
 liste->setCurrentRow(1); QVERIFY(!s->slices()[0]->isExploded()); QVERIFY(!s->slices()[1]->isExploded());
 auto *animation=v->findChild<QCheckBox *>("animation_barres"); QVERIFY(animation); QVERIFY(!animation->isChecked());
 animation->setChecked(true); QCOMPARE(chart->chart()->animationOptions(),QChart::SeriesAnimations);
 animation->setChecked(false); QCOMPARE(chart->chart()->animationOptions(),QChart::NoAnimation);
 delete v;
#endif
 }
};
DECLARER_TEST(TestStabilisationPie)
#include "test_stabilisation_pie.moc"
