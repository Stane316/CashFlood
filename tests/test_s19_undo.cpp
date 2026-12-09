#include <QtTest>
#include <QApplication>
#include <QMessageBox>
#include <QPushButton>
#include <QTableView>
#include <QTimer>
#include "core/donnees/gestionnaire_base.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_transaction.h"
#include "core/services/service_compte.h"
#include "core/services/service_categorie.h"
#include "core/services/service_transaction.h"
#include "ui/pages/page_transactions.h"
#include "ui/widgets/toast.h"

class TestS19Undo : public QObject {
    Q_OBJECT
    GestionnaireBase *base = nullptr;
    DepotCompte *dc = nullptr; DepotCategorie *dk = nullptr; DepotTransaction *dt = nullptr;
    ServiceCompte *comptes = nullptr; ServiceCategorie *categories = nullptr; ServiceTransaction *transactions = nullptr;
    int compte = 0, categorie = 0;
    int ajouter(const QString &nom) {
        Transaction t; t.compte_id=compte; t.categorie_id=categorie; t.type=TypeTransaction::depense;
        t.date_operation=QDate::currentDate(); t.montant=1000; t.description=nom;
        Resultat r=transactions->ajouter(t); return r.est_succes() ? int(r.id_cree()) : 0;
    }
    void supprimer_premiere(PageTransactions &page) {
        QTableView *vue=page.findChild<QTableView *>(); QVERIFY(vue); QVERIFY(vue->model()->rowCount()>0);
        vue->selectRow(0); QVERIFY(page.transaction_selectionnee());
        QTimer::singleShot(0, [](){
            QMessageBox *b=qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            if (!b) return;
            for (QAbstractButton *a : b->buttons()) {
                if (b->buttonRole(a)==QMessageBox::DestructiveRole) { a->click(); return; }
            }
        });
        page.supprimer_ligne();
    }
private slots:
    void init() {
        base=new GestionnaireBase; QVERIFY(base->ouvrir(QStringLiteral(":memory:")).est_succes());
        dc=new DepotCompte(base); dk=new DepotCategorie(base); dt=new DepotTransaction(base);
        comptes=new ServiceCompte(dc,dt,base); categories=new ServiceCategorie(dk,dt,base);
        transactions=new ServiceTransaction(dt,dc,dk);
        Resultat r=comptes->creer(QStringLiteral("Compte test"),0); QVERIFY(r.est_succes()); compte=int(r.id_cree());
        QVERIFY(!categories->lister().isEmpty()); categorie=categories->lister().first().id;
    }
    void cleanup() {
        delete transactions; delete categories; delete comptes; delete dt; delete dk; delete dc; base->fermer(); delete base;
    }
    void pile_pleine_la_suppression_est_annulable() {
        const int id=ajouter(QStringLiteral("premiere")); QVERIFY(id);
        QWidget zone; zone.resize(960,600); zone.show(); PileToasts pile(&zone);
        PageTransactions page(transactions,comptes,categories,&zone); page.installer_notifications(&pile); page.resize(800,500); page.show();
        pile.notifier(QStringLiteral("une"),Toast::Type::info,QString(),20000);
        pile.notifier(QStringLiteral("deux"),Toast::Type::info,QString(),20000);
        pile.notifier(QStringLiteral("trois"),Toast::Type::info,QString(),20000);
        supprimer_premiere(page); QCOMPARE(dt->trouver(id).id,0);
        Toast *undo=nullptr; for (Toast *t : pile.toasts_visibles()) if (t->bouton_action()->text()==QStringLiteral("Annuler")) undo=t;
        QVERIFY(undo); QCOMPARE(pile.nombre_visibles(),3); QCOMPARE(pile.nombre_en_attente(),1);
        undo->bouton_action()->click(); QCOMPARE(dt->trouver(id).id,id);
    }
    void suppressions_rapprochees_ne_restaure_que_la_derniere_une_fois() {
        const int id1=ajouter(QStringLiteral("premiere")), id2=ajouter(QStringLiteral("seconde")); QVERIFY(id1 && id2);
        QWidget zone; zone.resize(960,600); zone.show(); PileToasts pile(&zone);
        PageTransactions page(transactions,comptes,categories,&zone); page.installer_notifications(&pile); page.resize(800,500); page.show();
        supprimer_premiere(page);
        const QList<Transaction> restant = dt->lister(FiltreTransactions());
        QCOMPARE(restant.size(),1); const int dernier_supprime = restant.first().id;
        supprimer_premiere(page);
        QCOMPARE(dt->lister(FiltreTransactions()).size(),0);
        Toast *undo=nullptr; for (Toast *t : pile.toasts_visibles()) if (t->bouton_action()->text()==QStringLiteral("Annuler")) undo=t;
        QVERIFY(undo); QSignalSpy action(undo,&Toast::action_demandee); undo->bouton_action()->click();
        QCOMPARE(action.count(),1); QCOMPARE(dt->lister(FiltreTransactions()).size(),1);
        QCOMPARE(dt->trouver(dernier_supprime).id, dernier_supprime);
        QVERIFY(!transactions->peut_restaurer());
    }
    void suppression_definitive_invalide_l_ancien_bouton() {
        const int id1=ajouter(QStringLiteral("premiere")), id2=ajouter(QStringLiteral("seconde")); QVERIFY(id1 && id2);
        QWidget zone; zone.resize(960,600); zone.show(); PileToasts pile(&zone);
        PageTransactions page(transactions,comptes,categories,&zone); page.installer_notifications(&pile); page.resize(800,500); page.show();
        supprimer_premiere(page); Toast *undo=nullptr;
        for (Toast *t : pile.toasts_visibles()) if (t->bouton_action()->text()==QStringLiteral("Annuler")) undo=t;
        QVERIFY(undo); const QList<Transaction> reste=dt->lister(FiltreTransactions()); QCOMPARE(reste.size(),1);
        QVERIFY(transactions->supprimer(reste.first().id).est_succes());
        QVERIFY(!transactions->peut_restaurer()); QVERIFY(!undo->bouton_action()->isEnabled());
    }

};
QTEST_MAIN(TestS19Undo)
#include "test_s19_undo.moc"
