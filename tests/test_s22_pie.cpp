#include <QtTest>
#include <QListWidget>
#include <QLabel>
#include <QSqlQuery>
#include <QSqlError>
#include <limits>
#include "ui/graphiques/pourcentage_s22.h"
#include "ui/graphiques/graphiques.h"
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
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
QT_CHARTS_USE_NAMESPACE
#endif

class TestS22Pie : public QObject {
    Q_OBJECT
private slots:
    void pourcentages_sans_debordement() {
        const qint64 max=std::numeric_limits<qint64>::max();
        QCOMPARE(pourcentage_centiemes(1,3),3333);
        QCOMPARE(pourcentage_centiemes(2,3),6667);
        QCOMPARE(pourcentage_centiemes(max-1,max),10000);
        QCOMPARE(pourcentage_centiemes(max,max),10000);
        QCOMPARE(pourcentage_centiemes(0,max),0);
        QCOMPARE(pourcentage_centiemes(1,0),-1);
        QCOMPARE(pourcentage_centiemes(2,1),-1);
    }
    void legende_complete_et_clavier() {
#ifndef CASHFLOOD_AVEC_GRAPHIQUES
        QVERIFY(!Graphiques::disponibles());
        QVERIFY(!Graphiques::message_indisponible().isEmpty());
#else
        GestionnaireBase base; QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        QSqlQuery q(base.base()); QVERIFY(q.exec("INSERT INTO comptes (nom, ordre) VALUES ('Caisse', 1)"));
        const int compte=q.lastInsertId().toInt();
        for(int i=0;i<12;++i) {
            QVERIFY(q.prepare("INSERT INTO categories (nom, couleur, ordre) VALUES (?, '#ff375f', ?)"));
            q.addBindValue(QStringLiteral("Catégorie %1").arg(i)); q.addBindValue(i); QVERIFY2(q.exec(),qPrintable(q.lastError().text()));
            int id=q.lastInsertId().toInt();
            QVERIFY(q.prepare("INSERT INTO transactions (compte_id, categorie_id, type, montant, date_operation, description) VALUES (?, ?, 'depense', ?, ?, '')"));
            q.addBindValue(compte); q.addBindValue(id); q.addBindValue(100+i); q.addBindValue(QDate::currentDate().toString(Qt::ISODate)); QVERIFY2(q.exec(),qPrintable(q.lastError().text()));
        }
        DepotBudget db(&base); DepotTransaction dt(&base); DepotCategorie dc(&base); DepotParametre dp(&base);
        ServiceParametres params(&dp); ServiceBudget service(&db,&dt,&params,&base,&dc);
        QWidget *vue=Graphiques::creer_vue(&service,nullptr); QVERIFY(vue); vue->resize(1000,700); vue->show(); QTest::qWait(60);
        auto *liste=vue->findChild<QListWidget *>(QStringLiteral("legende_categories")); auto *detail=vue->findChild<QLabel *>(QStringLiteral("detail_categories"));
        QVERIFY(liste); QVERIFY(detail); QCOMPARE(liste->count(),12); QVERIFY(liste->item(11)->text().contains(QStringLiteral("Catégorie 0")));
        auto *chartView=vue->findChild<QChartView *>(QStringLiteral("graphique_categories")); QVERIFY(chartView);
        auto *serie=qobject_cast<QPieSeries *>(chartView->chart()->series().first()); QVERIFY(serie); QCOMPARE(serie->count(),12);
        QVERIFY(QMetaObject::invokeMethod(serie->slices().at(3),"hovered",Q_ARG(bool,true)));
        QCOMPARE(detail->text(),liste->item(3)->data(Qt::UserRole+1).toString());
        QVERIFY(QMetaObject::invokeMethod(serie->slices().at(3),"clicked")); QCOMPARE(liste->currentRow(),3);
        QVERIFY(QMetaObject::invokeMethod(serie->slices().at(3),"hovered",Q_ARG(bool,false)));
        liste->setFocus(); liste->setCurrentRow(0); QTest::keyClick(liste,Qt::Key_Down); QCOMPARE(liste->currentRow(),1); QCOMPARE(detail->text(),liste->currentItem()->data(Qt::UserRole+1).toString());
        const int id=liste->currentItem()->data(Qt::UserRole).toInt(); Graphiques::rafraichir(vue); QCOMPARE(liste->currentItem()->data(Qt::UserRole).toInt(),id);
        QVERIFY(q.exec("SELECT count(*) FROM transactions")); QVERIFY(q.next()); QCOMPARE(q.value(0).toInt(),12);
        if (!qEnvironmentVariableIsEmpty("S22_CAPTURE")) { vue->resize(960,600); QTest::qWait(100); vue->grab().save(qEnvironmentVariable("S22_CAPTURE")); }
        delete vue;
#endif
    }
};
DECLARER_TEST(TestS22Pie)
#include "test_s22_pie.moc"
