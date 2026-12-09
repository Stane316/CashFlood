// ----------------------------------------------------------------------------
// test_s12_ui.cpp
// Rôle : Tests d’intégration de la saisie rapide
// Module : S12 (N-5)   Auteur : équipe Ca$hfl00d
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QComboBox>
#include <QDateEdit>
#include <QDir>
#include <QLabel>
#include <QLineEdit>
#include <QRadioButton>
#include <QShortcut>
#include <QPushButton>
#include <QTimer>
#include <QApplication>
#include <QAction>
#include "ui/fenetre_principale.h"
#include "ui/widgets/palette_commandes.h"
#include "core/donnees/depot_budget.h"
#include "core/donnees/depot_parametre.h"
#include "core/donnees/depot_etiquette.h"
#include "core/services/service_budget.h"
#include "core/services/service_parametres.h"
#include "core/services/service_etiquette.h"
#include "core/services/service_donnees.h"
#include "core/services/service_demo.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_transaction.h"
#include "core/services/service_compte.h"
#include "core/services/service_categorie.h"
#include "core/services/service_transaction.h"
#include "core/modele/analyseur_saisie.h"
#include "ui/dialogues/dialogue_transaction.h"
#include "ui/pages/page_transactions.h"
#include "ui/widgets/dialogue_saisie_rapide.h"
#include "ui/theme.h"
class TestS12Ui : public QObject {
    Q_OBJECT
    GestionnaireBase *base=nullptr; DepotCompte *dc=nullptr; DepotCategorie *dk=nullptr; DepotTransaction *dt=nullptr;
    ServiceCompte *comptes=nullptr; ServiceCategorie *categories=nullptr; ServiceTransaction *transactions=nullptr;
    int nombre() { return dt->lister(FiltreTransactions()).size(); }
    SaisieAnalysee analyse(const QString &p) { return AnalyseurSaisie::analyser(p,categories->lister(),QDate(2026,11,30)); }
    void capture(QWidget *w, const QString &nom) { QString d=qEnvironmentVariable("S12_PREUVES"); if(!d.isEmpty()) { QDir().mkpath(d); w->grab().save(d+QLatin1Char('/')+nom); } }
private slots:
    void init() { base=new GestionnaireBase; QVERIFY(base->ouvrir(QStringLiteral(":memory:")).est_succes()); dc=new DepotCompte(base); dk=new DepotCategorie(base); dt=new DepotTransaction(base); comptes=new ServiceCompte(dc,dt,base); categories=new ServiceCategorie(dk,dt,base); transactions=new ServiceTransaction(dt,dc,dk); QVERIFY(comptes->creer(QStringLiteral("Compte test"),0).est_succes()); }
    void cleanup() { delete transactions; delete categories; delete comptes; delete dt; delete dk; delete dc; base->fermer(); delete base; }
    void validation_equivalente() {
        auto r=analyse(QStringLiteral("taxi 1500 hier")); QCOMPARE(nombre(),0);
        DialogueTransaction d(transactions,comptes,categories,Transaction()); d.appliquer_saisie_rapide(r);
        QCOMPARE(nombre(),0); QVERIFY(d.findChild<QLabel *>(QStringLiteral("bandeau_saisie_rapide"))->text().contains(QStringLiteral("probable")));
        auto *cat=d.findChild<QComboBox *>(QStringLiteral("liste_deroulante_categorie")); QVERIFY(cat); QCOMPARE(cat->currentData().toInt(),r.categorie_id); QVERIFY(cat->count()>1);
        d.accept(); QCOMPARE(d.result(),int(QDialog::Accepted)); QCOMPARE(nombre(),1);
        Transaction rapide=dt->trouver(d.id_enregistre());
        DialogueTransaction manuel(transactions,comptes,categories,Transaction());
        manuel.findChild<QLineEdit *>(QStringLiteral("champ_montant"))->setText(QStringLiteral("1500"));
        manuel.findChild<QDateEdit *>(QStringLiteral("selecteur_date_operation"))->setDate(QDate(2026,11,29));
        auto *cm=manuel.findChild<QComboBox *>(QStringLiteral("liste_deroulante_categorie")); cm->setCurrentIndex(cm->findData(r.categorie_id));
        manuel.accept(); QCOMPARE(manuel.result(),int(QDialog::Accepted)); QCOMPARE(nombre(),2);
        Transaction manuelle=dt->trouver(manuel.id_enregistre()); QCOMPARE(rapide.montant,manuelle.montant); QCOMPARE(rapide.date_operation,manuelle.date_operation); QCOMPARE(rapide.categorie_id,manuelle.categorie_id); QCOMPARE(rapide.compte_id,manuelle.compte_id); QCOMPARE(int(rapide.type),int(manuelle.type)); QCOMPARE(rapide.description,manuelle.description);
    }
    void annulation_et_champs_vides() {
        auto r=analyse(QStringLiteral("bonjour")); DialogueTransaction d(transactions,comptes,categories,Transaction()); d.appliquer_saisie_rapide(r);
        QCOMPARE(nombre(),0); QCOMPARE(d.findChild<QComboBox *>(QStringLiteral("liste_deroulante_categorie"))->currentIndex(),-1);
        QCOMPARE(d.findChild<QLineEdit *>(QStringLiteral("champ_montant"))->text(),QString()); d.accept(); QCOMPARE(nombre(),0); d.reject(); QCOMPARE(nombre(),0);
        DialogueTransaction m(transactions,comptes,categories,Transaction()); QVERIFY(m.findChild<QComboBox *>(QStringLiteral("liste_deroulante_categorie"))->currentIndex()>=0); QCOMPARE(m.findChild<QDateEdit *>(QStringLiteral("selecteur_date_operation"))->date(),QDate::currentDate());
    }
    void ambiguite_et_validation() {
        auto r=analyse(QStringLiteral("1500 2000 courses hier lundi")); DialogueTransaction d(transactions,comptes,categories,Transaction()); d.appliquer_saisie_rapide(r);
        QVERIFY(d.findChild<QLabel *>(QStringLiteral("bandeau_saisie_rapide"))->text().contains(QStringLiteral("2000")));
        QVERIFY(d.findChild<QLineEdit *>(QStringLiteral("champ_montant"))->text().isEmpty());
        d.findChild<QLineEdit *>(QStringLiteral("champ_montant"))->setText(QStringLiteral("1500")); d.accept(); QCOMPARE(nombre(),0);
        d.findChild<QDateEdit *>(QStringLiteral("selecteur_date_operation"))->setDate(QDate(2026,11,29)); d.accept(); QCOMPARE(nombre(),1);
    }
    void parcours_depuis_page() {
        PageTransactions p(transactions,comptes,categories); p.resize(960,600); p.show(); QTest::qWait(30);
        bool boite_vue=false, formulaire_vu=false;
        QTimer::singleShot(0, [&]() {
            auto *boite=dynamic_cast<DialogueSaisieRapide *>(QApplication::activeModalWidget());
            if (!boite) { return; } boite_vue=true;
            boite->findChild<QLineEdit *>(QStringLiteral("phrase_saisie_rapide"))->setText(QStringLiteral("taxi 1500 hier"));
            QTimer::singleShot(0, [&]() {
                auto *d=dynamic_cast<DialogueTransaction *>(QApplication::activeModalWidget());
                if (!d) { return; } formulaire_vu=true; d->reject();
            });
            boite->accept();
        });
        auto *b=p.findChild<QPushButton *>(QStringLiteral("bouton_saisie_rapide")); QVERIFY(b); QTest::mouseClick(b,Qt::LeftButton);
        QVERIFY(boite_vue); QVERIFY(formulaire_vu); QCOMPARE(nombre(),0);
    }
    void inventaire_fenetre_et_touche() {
        DepotBudget db(base); DepotParametre dp(base); DepotEtiquette de(base);
        ServiceParametres parametres(&dp); ServiceBudget budgets(&db,dt,&parametres,base,dk);
        ServiceEtiquette etiquettes(&de,base); ServiceDonnees donnees(base,dc,dt,&db,dk);
        ServiceDemo demo(base,comptes,categories,transactions,&budgets,&etiquettes,&parametres);
        ContexteApplication c; c.base=base; c.est_base_ouverte=true; c.version_schema=base->version_schema();
        c.comptes=comptes; c.categories=categories; c.transactions=transactions; c.budgets=&budgets;
        c.parametres=&parametres; c.etiquettes=&etiquettes; c.donnees=&donnees; c.demo=&demo;
        FenetrePrincipale f(c); f.resize(960,600); f.show(); QTest::qWait(50);
        const QKeySequence touche(QStringLiteral("Ctrl+Alt+R"));
        for (QAction *action : f.findChildren<QAction *>()) {
            for (const QKeySequence &key : action->shortcuts()) { QVERIFY2(key != touche, qPrintable(action->text())); }
        }
        auto raccourcis=f.findChildren<QShortcut *>(); int nombre=0;
        for (QShortcut *r : raccourcis) { if (r->key()==touche) ++nombre; }
        QCOMPARE(nombre,1);
        auto *action_palette=f.findChild<QAction *>(QStringLiteral("action_palette_commandes")); QVERIFY(action_palette);
        action_palette->trigger(); auto *palette=f.findChild<PaletteCommandes *>(); QVERIFY(palette && palette->isVisible());
        auto *recherche=palette->findChild<QLineEdit *>(QStringLiteral("recherche_commandes")); QVERIFY(recherche);
        recherche->setText(QStringLiteral("transactions")); QTest::keyClick(recherche,Qt::Key_Return); QTest::qWait(30);
        auto *page=f.findChild<PageTransactions *>(); QVERIFY(page && page->isVisible());
        bool ouverte=false;
        f.activateWindow(); auto *bouton=page->findChild<QPushButton *>(QStringLiteral("bouton_saisie_rapide")); QVERIFY(bouton); bouton->setFocus(); QTest::qWait(20);
        QTimer::singleShot(0,[&](){ auto *d=dynamic_cast<DialogueSaisieRapide *>(QApplication::activeModalWidget()); if(d) { ouverte=true; d->reject(); } });
        QTest::keyClick(bouton,Qt::Key_R,Qt::ControlModifier | Qt::AltModifier);
        QVERIFY(ouverte); QCOMPARE(this->nombre(),0);
    }
    void raccourci_et_captures() {
        PageTransactions p(transactions,comptes,categories); auto *r=p.findChild<QShortcut *>(QStringLiteral("raccourci_saisie_rapide")); QVERIFY(r); QCOMPARE(r->key(),QKeySequence(QStringLiteral("Ctrl+Alt+R"))); QCOMPARE(r->context(),Qt::WidgetWithChildrenShortcut);
        for (int i=0;i<2;++i) { Theme::appliquer(i ? Theme::Mode::Sombre : Theme::Mode::Clair); QString suffix=i ? QStringLiteral("sombre") : QStringLiteral("clair");
            DialogueSaisieRapide boite; boite.findChild<QLineEdit *>(QStringLiteral("phrase_saisie_rapide"))->setText(QStringLiteral("taxi 1500 hier")); boite.show(); QTest::qWait(30); capture(&boite,QStringLiteral("boite_")+suffix+QStringLiteral(".png")); boite.close();
            DialogueTransaction d(transactions,comptes,categories,Transaction()); d.appliquer_saisie_rapide(analyse(QStringLiteral("taxi 1500 hier"))); d.show(); QTest::qWait(30); capture(&d,QStringLiteral("dialogue_")+suffix+QStringLiteral(".png")); d.close();
            DialogueTransaction a(transactions,comptes,categories,Transaction()); a.appliquer_saisie_rapide(analyse(QStringLiteral("1500 2000 courses"))); a.show(); QTest::qWait(30); capture(&a,QStringLiteral("ambiguite_")+suffix+QStringLiteral(".png")); a.close();
        }
        QCOMPARE(nombre(),0);
    }
};
QTEST_MAIN(TestS12Ui)
#include "test_s12_ui.moc"
