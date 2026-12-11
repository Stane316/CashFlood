#include <QtTest>
#include <QListWidget>
#include <QMenuBar>
#include <QMessageBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QIcon>
#include <QFile>
#include "core/modele/filtre_transactions.h"
#include <QPushButton>
#include <QStackedWidget>
#include <QTimer>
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
#include "ui/dialogues/dialogue_accueil.h"
#include "ui/dialogues/dialogue_compte.h"
class TestFinalisationAccueil : public QObject {
 Q_OBJECT
 struct Services {
  GestionnaireBase base; DepotCompte dc{&base}; DepotCategorie dk{&base}; DepotTransaction dt{&base}; DepotBudget db{&base}; DepotParametre dp{&base}; DepotEtiquette de{&base}; DepotObjectifEpargne doe{&base}; DepotRecurrence dr{&base};
  ServiceCompte comptes{&dc,&dt,&base}; ServiceCategorie categories{&dk,&dt,&base}; ServiceTransaction transactions{&dt,&dc,&dk}; ServiceParametres parametres{&dp}; ServiceBudget budgets{&db,&dt,&parametres,&base,&dk}; ServiceEtiquette etiquettes{&de,&base};
  ServiceEpargne epargne{&doe,&base}; ServiceRecurrence recurrences{&dr,&dt,&transactions,&base}; ServiceDonnees donnees{&base,&dc,&dt,&db,&dk}; ServiceDemo demo{&base,&comptes,&categories,&transactions,&budgets,&etiquettes,
                         &parametres,&epargne,&recurrences};
  Services(){ base.ouvrir(":memory:"); donnees.definir_depot_objectifs(&doe);
    donnees.definir_depot_recurrences(&dr); }
  ContexteApplication contexte(){ ContexteApplication c; c.base=&base; c.est_base_ouverte=true; c.version_schema=base.version_schema(); c.comptes=&comptes; c.categories=&categories; c.transactions=&transactions; c.budgets=&budgets; c.parametres=&parametres; c.etiquettes=&etiquettes; c.donnees=&donnees; c.demo=&demo;
            c.epargne=&epargne; c.recurrences=&recurrences; return c; }
 };
private slots:
 void accueil_integre_avant_affichage() {
  Services s; FenetrePrincipale f(s.contexte()); f.demarrer_accueil(); auto *d=f.findChild<DialogueAccueil *>(); QVERIFY(d); QVERIFY(!d->isWindow()); auto *pile=qobject_cast<QStackedWidget *>(d->parentWidget()); QVERIFY(pile); QCOMPARE(pile->currentWidget(),static_cast<QWidget *>(d));
  auto *liste=d->findChild<ListeProfilsAnimee *>("listeChoixAccueil"); QVERIFY(liste); QCOMPARE(liste->count(),5); QCOMPARE(liste->currentRow(),-1); QCOMPARE(s.comptes.lister().size(),0); QVERIFY(!s.parametres.premier_lancement_fait()); QVERIFY(!f.menuBar()->isEnabled());
  f.show(); QTest::qWait(50); QVERIFY(d->isVisible());
  const QString capture=qEnvironmentVariable("MISSION_CAPTURE"); if(!capture.isEmpty()) { liste->setCurrentRow(3); f.grab().save(capture); }
  d->reject(); QTest::qWait(20); QVERIFY(s.parametres.premier_lancement_fait()); QVERIFY(f.menuBar()->isEnabled());
  f.demarrer_accueil(); QTest::qWait(20); QVERIFY(!f.findChild<DialogueAccueil *>());
 }
 void profils_financiers_distincts() {
  const QDate date(2026,11,15); const auto r=PlanDemo::creer(PlanDemo::Profil::Epargnant,date,1); const auto i=PlanDemo::creer(PlanDemo::Profil::EpargneIntensive,date,1);
  QCOMPARE(r.revenus_mensuels,qint64(400000)); QCOMPARE(r.depenses_mensuelles,qint64(210000)); QCOMPARE(i.revenus_mensuels,qint64(400000)); QCOMPARE(i.depenses_mensuelles,qint64(80000)); QCOMPARE(i.operations.size(),90);
 }
 void confirmation_quatre_profils() {
  const qint64 depenses[] = {235000,265000,210000,80000};
  for (int i=0;i<4;++i) {
   Services s; FenetrePrincipale f(s.contexte()); f.resize(960,600); f.demarrer_accueil(); f.show(); QTest::qWait(20);
   auto *d=f.findChild<DialogueAccueil *>(); QVERIFY(d); auto *liste=d->findChild<ListeProfilsAnimee *>("listeChoixAccueil");
   auto *bouton=d->findChild<QPushButton *>("continuerAccueil"); QVERIFY(liste); QVERIFY(bouton); liste->setCurrentRow(i);
   QCOMPARE(s.comptes.lister().size(),0); QCOMPARE(s.transactions.rechercher(FiltreTransactions()).size(),0);
   bouton->click(); d->findChild<QSpinBox *>("compteur_jour")->setValue(15); bool confirme=false;
   QTimer::singleShot(30,[&](){ auto *boite=qobject_cast<QMessageBox *>(QApplication::activeModalWidget()); if(!boite)return; for(auto *b:boite->buttons()) if(b->text().contains("Ajouter l'exemple")) { confirme=true; b->click(); break; } });
   bouton->click(); QVERIFY(confirme); QCOMPARE(s.comptes.lister().size(),2); QCOMPARE(s.transactions.rechercher(FiltreTransactions()).size(),90); QCOMPARE(s.budgets.lister().size(),3); QCOMPARE(s.budgets.total_depenses(QDate::currentDate()),depenses[i]); QCOMPARE(s.parametres.jour_debut_mois(),15); QVERIFY(s.parametres.premier_lancement_fait());
  }
 }
 void annulation_exemple_reste_sans_ecriture() {
  Services s; FenetrePrincipale f(s.contexte()); f.demarrer_accueil(); f.show(); QTest::qWait(20);
  auto *d=f.findChild<DialogueAccueil *>(); QVERIFY(d); auto *liste=d->findChild<ListeProfilsAnimee *>("listeChoixAccueil"); auto *bouton=d->findChild<QPushButton *>("continuerAccueil"); QVERIFY(liste); QVERIFY(bouton);
  liste->setCurrentRow(0); bouton->click(); bool annule=false;
  QTimer::singleShot(30,[&](){ auto *boite=qobject_cast<QMessageBox *>(QApplication::activeModalWidget()); if(!boite)return; for(auto *b:boite->buttons()) if(b->text().contains("Annuler")) { annule=true; b->click(); break; } });
  bouton->click(); QVERIFY(annule); QVERIFY(d->isVisible()); QVERIFY(!s.parametres.premier_lancement_fait()); QCOMPARE(s.comptes.lister().size(),0); QCOMPARE(s.transactions.rechercher(FiltreTransactions()).size(),0); QCOMPARE(s.etiquettes.lister().size(),0);
 }
 void navigation_et_parcours_personnel() {
  Services s; FenetrePrincipale f(s.contexte()); f.demarrer_accueil(); f.show(); QTest::qWait(20);
  auto *d=f.findChild<DialogueAccueil *>(); QVERIFY(d); auto *liste=d->findChild<ListeProfilsAnimee *>("listeChoixAccueil"); auto *bouton=d->findChild<QPushButton *>("continuerAccueil"); auto *retour=d->findChild<QPushButton *>("retourAccueil");
  QVERIFY(liste); QVERIFY(bouton); QVERIFY(retour); liste->setFocus(); QTest::keyClick(liste,Qt::Key_End); QCOMPARE(liste->currentRow(),4); QCOMPARE(s.comptes.lister().size(),0);
  bouton->click(); retour->click(); QCOMPARE(liste->currentRow(),4); bouton->click(); bool compte=false;
  QTimer::singleShot(30,[&](){ auto *c=qobject_cast<DialogueCompte *>(QApplication::activeModalWidget()); if(c){compte=true; c->reject();} });
  bouton->click(); QVERIFY(compte); QVERIFY(s.parametres.premier_lancement_fait()); QCOMPARE(s.comptes.lister().size(),0); QCOMPARE(s.transactions.rechercher(FiltreTransactions()).size(),0);
 }
 void raccourcis_ne_contournent_pas_accueil() {
  Services s; FenetrePrincipale f(s.contexte()); f.demarrer_accueil(); f.show(); QTest::qWait(50);
  auto *d=f.findChild<DialogueAccueil *>(); QVERIFY(d); auto *liste=d->findChild<ListeProfilsAnimee *>("listeChoixAccueil"); QVERIFY(liste); liste->setFocus(); bool modal=false;
  QTimer::singleShot(80,[&](){ auto *dlg=qobject_cast<QDialog *>(QApplication::activeModalWidget()); if(dlg){modal=true;dlg->reject();} });
  QTest::keyClick(liste,Qt::Key_K,Qt::ControlModifier); QTest::qWait(120); QVERIFY(!modal); QVERIFY(d->isVisible()); QCOMPARE(s.comptes.lister().size(),0); QVERIFY(!s.parametres.premier_lancement_fait());
 }
 void metadonnees_personnelles_sans_accueil() {
  for(int cas=0;cas<3;++cas) {
   Services s;
   if(cas==0) QVERIFY(s.categories.creer(QStringLiteral("Personnel")).est_succes());
   if(cas==1) QVERIFY(s.etiquettes.creer(QStringLiteral("Privée")).est_succes());
   if(cas==2) { auto cat=s.categories.lister().first(); QVERIFY(s.categories.renommer(cat.id,cat.nom,QStringLiteral("#123456")).est_succes()); }
   FenetrePrincipale f(s.contexte()); f.demarrer_accueil(); f.show(); QTest::qWait(30);
   QVERIFY(!f.findChild<DialogueAccueil *>()); QVERIFY(f.menuBar()->isEnabled()); QVERIFY(!s.parametres.premier_lancement_fait()); QCOMPARE(s.comptes.lister().size(),0);
  }
 }
 void icone_qt_embarquee() {
  const QIcon icone(QStringLiteral(":/identite/cashflood.png")); QVERIFY(!icone.isNull()); QVERIFY(!icone.pixmap(32,32).isNull()); QVERIFY(QFile::exists(QStringLiteral(":/identite/cashflood.svg")));
  const QIcon ancienne=QApplication::windowIcon(); QApplication::setWindowIcon(icone); Services s; FenetrePrincipale f(s.contexte()); QVERIFY(!f.windowIcon().isNull()); QApplication::setWindowIcon(ancienne);
 }
 void base_existante_preservee() {
  Services s; QVERIFY(s.comptes.creer(QStringLiteral("Personnel"),0).est_succes()); FenetrePrincipale f(s.contexte()); f.demarrer_accueil(); QVERIFY(!f.findChild<DialogueAccueil *>()); QCOMPARE(s.comptes.lister().size(),1); QVERIFY(!s.parametres.premier_lancement_fait());
 }
};
QTEST_MAIN(TestFinalisationAccueil)
#include "test_finalisation_accueil.moc"
