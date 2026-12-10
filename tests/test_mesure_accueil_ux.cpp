#include <QtTest>
#include <QListWidget>
#include <QElapsedTimer>
#include <QCheckBox>
#include "ui/dialogues/dialogue_accueil.h"
class TestMesureAccueilUx : public QObject {
 Q_OBJECT
private slots:
 void survol_sans_animation() {
  DialogueAccueil d(nullptr); d.resize(960,600); d.show(); QTest::qWait(100);
  auto *liste=d.findChild<QListWidget *>("listeChoixAccueil"); auto *animation=d.findChild<QCheckBox *>("animationAccueil"); QVERIFY(liste); QVERIFY(animation); QVERIFY(!animation->isChecked()); QCOMPARE(liste->count(),5);
  animation->setChecked(true); // réduire les mouvements pour la mesure
  liste->setCurrentRow(1);
  QList<QPoint> points; for(int i=0;i<5;++i) { QRect rect=liste->visualItemRect(liste->item(i)); QVERIFY(rect.isValid()); points << rect.center(); }
  QElapsedTimer total; total.start(); qint64 maximum=0;
  for(int i=0;i<100;++i) { QElapsedTimer tour; tour.start(); QTest::mouseMove(liste->viewport(),points[i%5]); QCoreApplication::processEvents(); maximum=qMax(maximum,tour.nsecsElapsed()); }
  const qint64 duree=total.elapsed(); QCOMPARE(liste->currentRow(),1); qInfo() << "Mesure accueil offscreen sur 100 mouvements :" << duree << "ms, maximum evenement :" << maximum/1000000.0 << "ms";
 }
};
QTEST_MAIN(TestMesureAccueilUx)
#include "test_mesure_accueil_ux.moc"
