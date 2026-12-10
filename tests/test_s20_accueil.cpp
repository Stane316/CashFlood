#include <QtTest>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QInputDialog>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTimer>
#include "core/donnees/gestionnaire_base.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/depot_budget.h"
#include "core/donnees/depot_parametre.h"
#include "core/donnees/depot_etiquette.h"
#include "core/services/service_compte.h"
#include "core/services/service_categorie.h"
#include "core/services/service_transaction.h"
#include "core/services/service_budget.h"
#include "core/services/service_donnees.h"
#include "core/services/service_parametres.h"
#include "core/services/service_etiquette.h"
#include "core/services/service_demo.h"
#include "ui/fenetre_principale.h"
#include "ui/dialogues/dialogue_accueil.h"
#include "ui/dialogues/dialogue_compte.h"
#include "ui/theme.h"
class TestS20Accueil : public QObject {
    Q_OBJECT
    struct Services {
        GestionnaireBase base;
        DepotCompte dc{&base}; DepotCategorie dk{&base}; DepotTransaction dt{&base};
        DepotBudget db{&base}; DepotParametre dp{&base}; DepotEtiquette de{&base};
        ServiceCompte comptes{&dc,&dt,&base}; ServiceCategorie categories{&dk,&dt,&base};
        ServiceTransaction transactions{&dt,&dc,&dk}; ServiceParametres parametres{&dp};
        ServiceBudget budgets{&db,&dt,&parametres,&base,&dk}; ServiceEtiquette etiquettes{&de,&base};
        ServiceDonnees donnees{&base,&dc,&dt,&db,&dk};
        ServiceDemo demo{&base,&comptes,&categories,&transactions,&budgets,&etiquettes,&parametres};
        Services(){ base.ouvrir(QStringLiteral(":memory:")); }
        ContexteApplication contexte(){ ContexteApplication c; c.base=&base; c.est_base_ouverte=true;
            c.version_schema=base.version_schema(); c.comptes=&comptes; c.categories=&categories;
            c.transactions=&transactions; c.budgets=&budgets; c.parametres=&parametres;
            c.etiquettes=&etiquettes; c.donnees=&donnees; c.demo=&demo; return c; }
    };
    static void clic_confirmation(const QString &texte) {
        QMessageBox *box=qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        if (!box) return;
        for (QAbstractButton *b: box->buttons()) if (b->text().contains(texte)) { b->click(); return; }
    }
    static void capture(QWidget *w,const QString &nom) {
        const QString d=qEnvironmentVariable("S20_PREUVES");
        if (!d.isEmpty()) { QDir().mkpath(d); w->grab().save(d + QLatin1Char('/') + nom); }
    }
private slots:
    void initTestCase() { Theme::appliquer(Theme::Mode::Clair); }
    void choix_sans_ecriture_navigation_retour_et_animation() {
        Services s; DialogueAccueil d(&s.parametres); d.show(); QTest::qWait(40);
        auto *liste=d.findChild<QListWidget *>(QStringLiteral("listeChoixAccueil")); QVERIFY(liste); QCOMPARE(liste->count(),5);
        auto *suite=d.findChild<QPushButton *>(QStringLiteral("continuerAccueil")); QVERIFY(suite); QVERIFY(!suite->isEnabled());
        auto *retour=d.findChild<QPushButton *>(QStringLiteral("retourAccueil")); QVERIFY(retour);
        auto *etapes=d.findChild<QStackedWidget *>(QStringLiteral("etapesAccueil")); QVERIFY(etapes);
        auto *anime=d.findChild<QCheckBox *>(QStringLiteral("animationAccueil")); QVERIFY(anime); QVERIFY(!anime->isChecked());
        QVERIFY(!liste->item(0)->data(Qt::AccessibleTextRole).toString().isEmpty());
        QTest::mouseMove(liste->viewport(), liste->visualItemRect(liste->item(0)).center());
        QTest::mouseMove(liste->viewport(), liste->visualItemRect(liste->item(1)).center()); QCOMPARE(liste->currentRow(),-1);
        QTest::mouseClick(liste->viewport(), Qt::LeftButton, Qt::NoModifier, liste->visualItemRect(liste->item(2)).center()); QCOMPARE(liste->currentRow(),2);
        QTest::mouseMove(liste->viewport(), liste->visualItemRect(liste->item(3)).center()); QCOMPARE(liste->currentRow(),2);
        liste->setFocus(); QTest::keyClick(liste,Qt::Key_Home); QCOMPARE(liste->currentRow(),0);
        QTest::keyClick(liste,Qt::Key_End); QCOMPARE(liste->currentRow(),4);
        QCOMPARE(s.comptes.lister().size(),0); QCOMPARE(s.transactions.rechercher(FiltreTransactions()).size(),0);
        QVERIFY(!s.parametres.premier_lancement_fait()); QCOMPARE(etapes->currentIndex(),0);
        anime->setChecked(true); liste->setCurrentRow(2); anime->setChecked(false);
        suite->click(); QCOMPARE(etapes->currentIndex(),1); capture(&d,QStringLiteral("reglages_accueil.png")); retour->click(); QCOMPARE(etapes->currentIndex(),0);
        QCOMPARE(liste->currentRow(),2); QCOMPARE(s.comptes.lister().size(),0); QVERIFY(!s.parametres.premier_lancement_fait());
        d.reject(); QCOMPARE(s.comptes.lister().size(),0);
    }
    void tailles_et_themes() {
        Services s; DialogueAccueil d(&s.parametres); d.resize(820,510); d.show(); QTest::qWait(40);
        auto *liste=d.findChild<QListWidget *>(QStringLiteral("listeChoixAccueil")); QVERIFY(liste); liste->setCurrentRow(1);
        QVERIFY(d.width() <= 960 && d.height() <= 600); capture(&d,QStringLiteral("accueil_clair_820.png"));
        Theme::appliquer(Theme::Mode::Sombre); QTest::qWait(40); capture(&d,QStringLiteral("accueil_sombre_820.png"));
        d.resize(600,510); QTest::qWait(40); QVERIFY(d.width() <= 960 && d.height() <= 600);
        capture(&d,QStringLiteral("accueil_etroit_600.png")); Theme::appliquer(Theme::Mode::Clair);
    }
    void trois_profils_confirmation_et_premier_lancement() {
        const qint64 depenses[]={235000,265000,210000};
        for(int i=0;i<3;++i) {
            Services s; FenetrePrincipale f(s.contexte()); f.resize(960,600); f.show(); bool vu=false, confirmation=false;
            QTimer::singleShot(40,[&](){
                auto *d=f.findChild<DialogueAccueil *>(); if(!d || !d->isVisible())return; vu=true;
                auto *liste=d->findChild<QListWidget *>(QStringLiteral("listeChoixAccueil")); if(!liste)return;
                liste->setCurrentRow(i); auto *bouton=d->findChild<QPushButton *>(QStringLiteral("continuerAccueil"));
                bouton->click(); d->findChild<QSpinBox *>(QStringLiteral("compteur_jour"))->setValue(15);
                QTimer::singleShot(40,[&](){ confirmation=qobject_cast<QMessageBox *>(QApplication::activeModalWidget()) != nullptr; clic_confirmation(QStringLiteral("Ajouter l'exemple")); });
                bouton->click();
            });
            f.demarrer_accueil(); QTest::qWait(180); QVERIFY(vu); QVERIFY(confirmation); QCOMPARE(s.comptes.lister().size(),2);
            QCOMPARE(s.transactions.rechercher(FiltreTransactions()).size(),90); QCOMPARE(s.budgets.lister().size(),3);
            QCOMPARE(s.parametres.jour_debut_mois(),15); QVERIFY(s.parametres.premier_lancement_fait());
            QCOMPARE(s.budgets.total_depenses(QDate::currentDate()),depenses[i]);
            bool reouvert=false; QTimer::singleShot(20,[&](){ reouvert=f.findChild<DialogueAccueil *>()!=nullptr; });
            f.demarrer_accueil(); QTest::qWait(40); QVERIFY(!reouvert);
        }
    }
    void annulation_exemple_ne_charge_rien() {
        Services s; FenetrePrincipale f(s.contexte()); f.resize(960,600); f.show(); bool annule=false, revenu=false;
        QTimer::singleShot(40,[&](){ auto *d=f.findChild<DialogueAccueil *>(); if(!d || !d->isVisible())return;
            d->findChild<QListWidget *>(QStringLiteral("listeChoixAccueil"))->setCurrentRow(0);
            auto *b=d->findChild<QPushButton *>(QStringLiteral("continuerAccueil")); b->click();
            QTimer::singleShot(40,[&](){ annule=qobject_cast<QMessageBox *>(QApplication::activeModalWidget())!=nullptr;
                QTimer::singleShot(60,[&](){ auto *a=f.findChild<DialogueAccueil *>(); if(a && a->isVisible()){revenu=true;a->reject();} });
                clic_confirmation(QStringLiteral("Annuler")); }); b->click(); });
        f.demarrer_accueil(); QTest::qWait(220); QVERIFY(annule); QVERIFY(revenu); QCOMPARE(s.comptes.lister().size(),0);
        QCOMPARE(s.transactions.rechercher(FiltreTransactions()).size(),0); QCOMPARE(s.etiquettes.lister().size(),0);
    }
    void parcours_personnel_n_ajoute_aucun_exemple() {
        Services s; FenetrePrincipale f(s.contexte()); f.resize(960,600); f.show(); bool dialogueCompte=false;
        QTimer::singleShot(40,[&](){ auto *d=f.findChild<DialogueAccueil *>(); if(!d || !d->isVisible())return;
            d->findChild<QListWidget *>(QStringLiteral("listeChoixAccueil"))->setCurrentRow(4);
            auto *b=d->findChild<QPushButton *>(QStringLiteral("continuerAccueil")); b->click();
            QTimer::singleShot(60,[&](){ auto *c=qobject_cast<DialogueCompte *>(QApplication::activeModalWidget()); if(c){dialogueCompte=true;c->reject();} });
            b->click(); });
        f.demarrer_accueil(); QTest::qWait(180); QVERIFY(dialogueCompte); QVERIFY(s.parametres.premier_lancement_fait());
        QCOMPARE(s.comptes.lister().size(),0); QCOMPARE(s.transactions.rechercher(FiltreTransactions()).size(),0);
    }
    void menu_avertit_si_seulement_etiquettes_personnelles() {
        Services s; QVERIFY(s.etiquettes.creer(QStringLiteral("Privée")).est_succes());
        FenetrePrincipale f(s.contexte()); f.resize(960,600); f.show(); QAction *action=nullptr;
        for(QAction *a : f.menuBar()->actions()) if(a->menu()) for(QAction *x:a->menu()->actions())
            if(x->text().contains(QStringLiteral("Charger un exemple"))) action=x;
        QVERIFY(action); bool averti=false;
        QTimer::singleShot(40,[&](){ auto *d=qobject_cast<QInputDialog *>(QApplication::activeModalWidget()); if(!d)return;
            QTimer::singleShot(40,[&](){ auto *b=qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
                if(b) averti=b->text().contains(QStringLiteral("catégories/étiquettes personnalisées"));
                clic_confirmation(QStringLiteral("Annuler")); }); d->accept(); });
        action->trigger(); QVERIFY(averti); QCOMPARE(s.etiquettes.lister().size(),1); QCOMPARE(s.comptes.lister().size(),0);
    }
    void metadonnees_personnelles_protegees() {
        for(int choix=0;choix<3;++choix) {
            Services s;
            if(choix==0) QVERIFY(s.categories.creer(QStringLiteral("Personnel")).est_succes());
            if(choix==1) QVERIFY(s.etiquettes.creer(QStringLiteral("Personnelle")).est_succes());
            if(choix==2) { auto cat=s.categories.lister().first(); QVERIFY(s.categories.renommer(cat.id,cat.nom,QStringLiteral("#123456")).est_succes()); }
            FenetrePrincipale f(s.contexte()); f.resize(960,600); f.show(); bool accueil=false;
            QTimer::singleShot(50,[&](){ auto *d=f.findChild<DialogueAccueil *>(); if(d){accueil=true;d->reject();} });
            f.demarrer_accueil(); QTest::qWait(80); QVERIFY(!accueil); QVERIFY(!s.parametres.premier_lancement_fait());
            QCOMPARE(s.comptes.lister().size(),0);
        }
    }
};
QTEST_MAIN(TestS20Accueil)
#include "test_s20_accueil.moc"
