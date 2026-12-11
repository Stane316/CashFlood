// ----------------------------------------------------------------------------
// test_s10_ui.cpp
// Rôle : intégration calendrier, tableau de bord, navigation et filtre exact.
// Module : S10 (N-3, N-4)   Auteur : équipe Ca$hfl00d
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QApplication>
#include <QElapsedTimer>
#include <QSqlQuery>
#include <QDir>
#include <QLabel>
#include <QPushButton>
#include <QTabWidget>
#include <QTableView>
#include "core/formatage_montant.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/depot_budget.h"
#include "core/donnees/depot_parametre.h"
#include "core/donnees/depot_etiquette.h"
#include "core/donnees/depot_objectif_epargne.h"
#include "core/donnees/depot_recurrence.h"
#include "core/services/service_compte.h"
#include "core/services/service_categorie.h"
#include "core/services/service_transaction.h"
#include "core/services/service_budget.h"
#include "core/services/service_donnees.h"
#include "core/services/service_parametres.h"
#include "core/services/service_etiquette.h"
#include "core/services/service_epargne.h"
#include "core/services/service_recurrence.h"
#include "core/services/service_demo.h"
#include "ui/fenetre_principale.h"
#include "ui/pages/page_transactions.h"
#include "ui/modeles/modele_transactions.h"
#include "ui/pages/page_analyses.h"
#include "ui/widgets/barre_filtres.h"
#include "ui/widgets/calendrier_thermique.h"
#include "ui/theme.h"

class TestS10Ui : public QObject
{
    Q_OBJECT
    struct Services {
        GestionnaireBase base;
        DepotCompte dc{&base}; DepotCategorie dk{&base}; DepotTransaction dt{&base};
        DepotBudget db{&base}; DepotParametre dp{&base}; DepotEtiquette de{&base};
        DepotObjectifEpargne doe{&base}; DepotRecurrence dr{&base};
        ServiceCompte comptes{&dc, &dt, &base};
        ServiceCategorie categories{&dk, &dt, &base};
        ServiceTransaction transactions{&dt, &dc, &dk};
        ServiceParametres parametres{&dp};
        ServiceBudget budgets{&db, &dt, &parametres, &base, &dk};
        ServiceEtiquette etiquettes{&de, &base};
        ServiceEpargne epargne{&doe, &base};
        ServiceRecurrence recurrences{&dr, &dt, &transactions, &base};
        ServiceDonnees donnees{&base, &dc, &dt, &db, &dk};
        ServiceDemo demo{&base, &comptes, &categories, &transactions, &budgets, &etiquettes,
                         &parametres, &epargne, &recurrences};
        Services() {
            base.ouvrir(QStringLiteral(":memory:"));
            donnees.definir_depot_objectifs(&doe);
            donnees.definir_depot_recurrences(&dr);
        }
        ContexteApplication contexte() {
            ContexteApplication c; c.base = &base; c.est_base_ouverte = true;
            c.version_schema = base.version_schema(); c.comptes = &comptes;
            c.categories = &categories; c.transactions = &transactions; c.parametres = &parametres;
            c.budgets = &budgets; c.donnees = &donnees; c.etiquettes = &etiquettes; c.demo = &demo;
            c.epargne = &epargne; c.recurrences = &recurrences;
            return c;
        }
    };
    static void capture(QWidget *widget, const QString &nom) {
        const QString dir = qEnvironmentVariable("S10_PREUVES");
        if (!dir.isEmpty()) { QDir().mkpath(dir); widget->grab().save(dir + QLatin1Char('/') + nom); }
    }
private slots:
    void clic_exact_donnees_et_rafraichissement()
    {
        Theme::appliquer(Theme::Mode::Clair);
        Services s;
        const QDate date = QDate::currentDate();
        QVERIFY(s.demo.charger(PlanDemo::Profil::Depensier, date, 0xB2, false).est_succes());
        FenetrePrincipale fenetre(s.contexte()); fenetre.resize(960,600); fenetre.show(); QTest::qWait(100);
        QTabWidget *onglets = fenetre.findChild<QTabWidget *>(QStringLiteral("onglets_tableau_de_bord"));
        QVERIFY(onglets);
        int index = -1;
        for (int i = 0; i < onglets->count(); ++i) {
            if (onglets->tabText(i) == QStringLiteral("Analyses")) { index = i; }
        }
        QVERIFY(index >= 0); onglets->setCurrentIndex(index); QTest::qWait(100);
        CalendrierThermique *cal = fenetre.findChild<CalendrierThermique *>(); QVERIFY(cal);
        QVERIFY(cal->isVisible()); QVERIFY(!cal->synthese().isEmpty());
        QCOMPARE(cal->mois_visibles(), 6);
        for (QDate date_jour = cal->debut_visible(); date_jour <= cal->fin_visible(); date_jour = date_jour.addDays(1)) {
            QVERIFY2(cal->rect().contains(cal->rectangle_jour(date_jour)), qPrintable(date_jour.toString(Qt::ISODate)));
        }

        QWidget *contenu = onglets->currentWidget();
        QVERIFY(!cal->geometry().intersects(fenetre.findChild<QLabel *>(QStringLiteral("etiquette_synthese_calendrier"))->geometry()));
        qInfo() << "Géométrie calendrier" << cal->geometry() << "hauteur parent" << contenu->height();
        qInfo() << "Géométrie synthèse" << fenetre.findChild<QLabel *>(QStringLiteral("etiquette_synthese_calendrier"))->geometry();
        for (QWidget *w : contenu->findChildren<QWidget *>()) {
            if (w->isVisible() && w->parentWidget()) {
                QVERIFY2(w->parentWidget()->rect().contains(w->geometry()), qPrintable(w->objectName()));
            }
        }
        QPushButton *precedent = fenetre.findChild<QPushButton *>(QStringLiteral("calendrier_precedent"));
        QPushButton *suivant = fenetre.findChild<QPushButton *>(QStringLiteral("calendrier_suivant"));
        QVERIFY(precedent && suivant && precedent->isEnabled());
        QTest::mouseClick(precedent, Qt::LeftButton);
        QCOMPARE(cal->debut_visible(), cal->debut());
        QVERIFY(suivant->isEnabled());
        QTest::mouseClick(suivant, Qt::LeftButton);
        QCOMPARE(cal->fin_visible(), cal->fin());
        capture(&fenetre, QStringLiteral("01_analyses_clair_960.png"));
        Theme::appliquer(Theme::Mode::Sombre); QTest::qWait(30);
        capture(&fenetre, QStringLiteral("02_analyses_sombre_960.png"));
        fenetre.resize(1440,900); QTest::qWait(80);
        capture(&fenetre, QStringLiteral("03_analyses_sombre_1440.png"));
        Theme::appliquer(Theme::Mode::Clair); QTest::qWait(30);
        capture(&fenetre, QStringLiteral("05_analyses_clair_1440.png"));
        const QDate jour = date.addDays(-1);
        BarreFiltres *barre = fenetre.findChild<BarreFiltres *>(); QVERIFY(barre);
        QSignalSpy signaux_filtre(barre, &BarreFiltres::filtre_modifie);
        QTest::mouseClick(cal, Qt::LeftButton, Qt::NoModifier, cal->rectangle_jour(jour).center());
        QCOMPARE(signaux_filtre.count(), 1);
        PageTransactions *page = fenetre.findChild<PageTransactions *>(); QVERIFY(page);
        QVERIFY(page->isVisible()); QCOMPARE(barre->filtre().date_min, jour);
        QCOMPARE(barre->filtre().date_max, jour); QCOMPARE(barre->nombre_criteres_avances(), 1);
        QCOMPARE(barre->bouton_filtres()->text(), QStringLiteral("Filtres · 1"));
        for (const Transaction &t : page->transactions_affichees()) { QCOMPARE(t.date_operation, jour); }
        page->effacer_filtres(); QCOMPARE(barre->nombre_criteres_avances(), 0);
        QCOMPARE(page->transactions_affichees().size(), 90);
        Theme::appliquer(Theme::Mode::Clair);
    }
    void plusieurs_transactions_date_exacte()
    {
        Services s; const QDate maintenant=QDate::currentDate();
        QVERIFY(s.demo.charger(PlanDemo::Profil::Depensier, maintenant, 0xB2, false).est_succes());
        QSqlQuery q(s.base.base()); QVERIFY(q.exec(QStringLiteral("DELETE FROM transactions")));
        QVERIFY(q.exec(QStringLiteral("SELECT id FROM comptes ORDER BY id LIMIT 1"))); QVERIFY(q.next()); const int compte=q.value(0).toInt();
        QVERIFY(q.exec(QStringLiteral("SELECT id FROM categories ORDER BY id LIMIT 1"))); QVERIFY(q.next()); const int cat=q.value(0).toInt();
        const QDate jour=maintenant.addDays(-2);
        for (int i=0;i<3;++i) {
            QVERIFY(q.prepare(QStringLiteral("INSERT INTO transactions (compte_id,categorie_id,type,montant,date_operation,description) VALUES (?,?,?,?,?,?)")));
            q.addBindValue(compte); q.addBindValue(cat); q.addBindValue(i==1 ? QStringLiteral("revenu") : QStringLiteral("depense"));
            q.addBindValue(100+i); q.addBindValue((i==2 ? jour.addDays(1) : jour).toString(Qt::ISODate)); q.addBindValue(QStringLiteral("date-test")); QVERIFY(q.exec());
        }
        FenetrePrincipale fenetre(s.contexte()); fenetre.resize(960,600); fenetre.show(); QTest::qWait(100);
        QTabWidget *onglets=fenetre.findChild<QTabWidget *>(QStringLiteral("onglets_tableau_de_bord")); QVERIFY(onglets);
        int analyses=-1; for(int i=0;i<onglets->count();++i) if(onglets->tabText(i)==QStringLiteral("Analyses")) analyses=i;
        QVERIFY(analyses>=0); onglets->setCurrentIndex(analyses); QTest::qWait(100);
        CalendrierThermique *cal=fenetre.findChild<CalendrierThermique *>(); QVERIFY(cal);
        QVERIFY(cal->rectangle_jour(jour).isValid());
        const QString info=cal->texte_jour(jour);
        QVERIFY(info.contains(QStringLiteral("2 opération")));
        QVERIFY(info.contains(formater_montant(100))); QVERIFY(info.contains(formater_montant(101)));
        QVERIFY(info.contains(formater_montant(1)));
        QTest::mouseClick(cal,Qt::LeftButton,Qt::NoModifier,cal->rectangle_jour(jour).center());
        PageTransactions *page=fenetre.findChild<PageTransactions *>(); QVERIFY(page); QVERIFY(page->isVisible());
        QCOMPARE(page->transactions_affichees().size(),2);
        for (const Transaction &t : page->transactions_affichees()) QCOMPARE(t.date_operation,jour);
        auto *modele=page->findChild<ModeleTransactions *>(); QVERIFY(modele); QCOMPARE(modele->rowCount(),2);
        QVERIFY(modele->data(modele->index(0,0),Qt::BackgroundRole).isValid());
        QVERIFY(modele->data(modele->index(1,0),Qt::BackgroundRole).isValid());
        QVERIFY(!page->transaction_selectionnee()); // aucune opération choisie arbitrairement
        capture(&fenetre,QStringLiteral("06_transactions_jour_exact.png"));
        auto *table=page->findChild<QTableView *>(); QVERIFY(table); QVERIFY(!table->styleSheet().isEmpty());
        QTRY_VERIFY_WITH_TIMEOUT(table->styleSheet().isEmpty(),7000);
        for(int i=0;i<modele->rowCount();++i) QVERIFY(!modele->data(modele->index(i,0),Qt::BackgroundRole).isValid());
        page->filtrer_sur_jour(jour); QVERIFY(!table->styleSheet().isEmpty());
        page->effacer_filtres(); QVERIFY(table->styleSheet().isEmpty());
        for(int i=0;i<modele->rowCount();++i) QVERIFY(!modele->data(modele->index(i,0),Qt::BackgroundRole).isValid());
    }
    void cache_erreur_et_performance()
    {
        Services s;
        QSqlQuery sql(s.base.base());
        QVERIFY(sql.exec(QStringLiteral("INSERT INTO comptes (nom, ordre) VALUES ('Test', 1)")));
        QVERIFY(s.base.commencer());
        QVERIFY(sql.prepare(QStringLiteral("INSERT INTO transactions (compte_id, categorie_id, type, montant, date_operation, description) VALUES (1, 1, 'depense', 100, ?, '')")));
        const QDate maintenant = QDate::currentDate();
        for (int i = 0; i < 5000; ++i) {
            sql.bindValue(0, maintenant.addDays(-(i % 365)).toString(Qt::ISODate));
            QVERIFY(sql.exec());
        }
        sql.finish(); QVERIFY(s.base.valider());
        PageAnalyses page(&s.transactions, &s.categories);
        page.resize(900, 310);
        QElapsedTimer chrono; chrono.start(); page.rafraichir_si_necessaire();
        const qint64 duree = chrono.elapsed();
        qInfo() << "Chargement complet analyses 5000 opérations en mémoire (ms) :" << duree;
        QVERIFY(duree < 100);
        QLabel *synthese = page.findChild<QLabel *>(QStringLiteral("etiquette_synthese_calendrier"));
        QLabel *explication = page.findChild<QLabel *>(QStringLiteral("etiquette_analyses_vides"));
        QVERIFY(synthese && explication);
        QVERIFY(!synthese->text().contains(QStringLiteral("indisponibles")));
        QVERIFY(sql.exec(QStringLiteral("ALTER TABLE transactions RENAME TO transactions_cache_test")));
        page.rafraichir_si_necessaire();
        QVERIFY(!synthese->text().contains(QStringLiteral("indisponibles")));
        page.invalider(); page.rafraichir_si_necessaire();
        QVERIFY(synthese->text().contains(QStringLiteral("indisponibles")));
        QVERIFY(explication->text().contains(QStringLiteral("Impossible")));
        QVERIFY(sql.exec(QStringLiteral("ALTER TABLE transactions_cache_test RENAME TO transactions")));
        page.rafraichir_si_necessaire();
        QVERIFY(!synthese->text().contains(QStringLiteral("indisponibles")));
    }
    void base_vide_et_analyses_insuffisantes()
    {
        Services s; FenetrePrincipale fenetre(s.contexte()); fenetre.resize(960,600); fenetre.show(); QTest::qWait(80);
        QTabWidget *onglets = fenetre.findChild<QTabWidget *>(QStringLiteral("onglets_tableau_de_bord")); QVERIFY(onglets);
        for (int i = 0; i < onglets->count(); ++i) {
            if (onglets->tabText(i) == QStringLiteral("Analyses")) { onglets->setCurrentIndex(i); }
        }
        QTest::qWait(80);
        QLabel *vide = fenetre.findChild<QLabel *>(QStringLiteral("etiquette_analyses_vides"));
        QVERIFY(vide && vide->isVisible()); QVERIFY(vide->text().contains(QStringLiteral("10")));
        CalendrierThermique *cal = fenetre.findChild<CalendrierThermique *>(); QVERIFY(cal);
        QVERIFY(cal->synthese().contains(QStringLiteral("Aucune dépense")));
        capture(&fenetre, QStringLiteral("04_etat_vide_960.png"));
    }
};
QTEST_MAIN(TestS10Ui)
#include "test_s10_ui.moc"
