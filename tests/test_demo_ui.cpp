// ----------------------------------------------------------------------------
// test_demo_ui.cpp
// Rôle : implémentation et vérification du sprint S09.
// Module : S09   Auteur : équipe Ca$hfl00d
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QMenu>
#include <QFileDialog>
#include <QInputDialog>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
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
#include "ui/theme.h"

class TestDemoUi : public QObject
{
    Q_OBJECT
    struct Services {
        GestionnaireBase base;
        DepotCompte dc{&base}; DepotCategorie dk{&base}; DepotTransaction dt{&base};
        DepotBudget db{&base}; DepotParametre dp{&base}; DepotEtiquette de{&base};
        ServiceCompte comptes{&dc, &dt, &base};
        ServiceCategorie categories{&dk, &dt, &base};
        ServiceTransaction transactions{&dt, &dc, &dk};
        ServiceParametres parametres{&dp};
        ServiceBudget budgets{&db, &dt, &parametres, &base, &dk};
        ServiceEtiquette etiquettes{&de, &base};
        ServiceDonnees donnees{&base, &dc, &dt, &db, &dk};
        ServiceDemo demo{&base, &comptes, &categories, &transactions, &budgets, &etiquettes, &parametres};
        Services() { base.ouvrir(QStringLiteral(":memory:")); }
        ContexteApplication contexte() {
            ContexteApplication c; c.base = &base; c.est_base_ouverte = true; c.version_schema = base.version_schema();
            c.comptes = &comptes; c.categories = &categories; c.transactions = &transactions;
            c.parametres = &parametres; c.budgets = &budgets; c.donnees = &donnees;
            c.etiquettes = &etiquettes; c.demo = &demo; return c;
        }
    };
    static void capture(QWidget *widget, const QString &nom) {
        const QString dossier = qEnvironmentVariable("S09_PREUVES");
        if (!dossier.isEmpty()) { QDir().mkpath(dossier); widget->grab().save(dossier + QLatin1Char('/') + nom); }
    }
private slots:
    void initTestCase() { Theme::appliquer(Theme::Mode::Clair); }
    void passer_esc_et_fermeture()
    {
        Services s;
        FenetrePrincipale fenetre(s.contexte()); fenetre.resize(960,600); fenetre.show();
        bool dialogue_vu = false;
        QTimer::singleShot(50, [&]() {
            DialogueAccueil *d = fenetre.findChild<DialogueAccueil *>();
            if (!d) {
                return;
            }
            dialogue_vu = fenetre.isVisible() && d->size().width() <= 960 && d->size().height() <= 600;
            capture(d, QStringLiteral("01_accueil_clair.png"));
            QTest::keyClick(d, Qt::Key_Escape);
        });
        fenetre.demarrer_accueil(); QTest::qWait(150);
        QVERIFY(dialogue_vu); QVERIFY(s.parametres.premier_lancement_fait());
        bool est_reapparu = false;
        QTimer::singleShot(20, [&]() { est_reapparu = fenetre.findChild<DialogueAccueil *>() != nullptr; });
        fenetre.demarrer_accueil(); QTest::qWait(40); QVERIFY(!est_reapparu);
        QVERIFY(s.donnees.reinitialiser_sans_sauvegarde().est_succes());
        // La réinitialisation complète réactive désormais explicitement l'accueil.
        QVERIFY(!s.parametres.premier_lancement_fait());
        QVERIFY(s.parametres.definir_premier_lancement_fait(false).est_succes());
        Theme::appliquer(Theme::Mode::Sombre);
        QTimer::singleShot(50, [&]() {
            DialogueAccueil *d = fenetre.findChild<DialogueAccueil *>();
            if (d) { capture(d, QStringLiteral("02_accueil_sombre.png")); d->close(); }
        });
        fenetre.demarrer_accueil(); QTest::qWait(150); QVERIFY(s.parametres.premier_lancement_fait());
        Theme::appliquer(Theme::Mode::Clair);
    }
    void base_remplie_sauvegarde_annulee()
    {
        Services s;
        QVERIFY(s.comptes.creer(QStringLiteral("Personnel"), 12345).est_succes());
        FenetrePrincipale fenetre(s.contexte()); fenetre.resize(960,600); fenetre.show();
        fenetre.demarrer_accueil();
        QVERIFY(!s.parametres.premier_lancement_fait());
        QAction *action = nullptr;
        for (QAction *m : fenetre.menuBar()->actions()) {
            if (m->menu()) {
                for (QAction *a : m->menu()->actions()) {
                    if (a->text().contains(QStringLiteral("Charger un exemple"))) {
                        action = a;
                    }
                }
            }
        }
        QVERIFY(action);
        bool confirmation_vue = false, sauvegarde_vue = false;
        QTimer::singleShot(40, [&]() {
            QInputDialog *d = qobject_cast<QInputDialog *>(QApplication::activeModalWidget());
            if (!d) {
                return;
            }
            QTimer::singleShot(40, [&]() {
                QMessageBox *q = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
                if (!q) {
                    return;
                }
                confirmation_vue = q->text().contains(QStringLiteral("déjà des données"));
                QTimer::singleShot(40, [&]() {
                    QFileDialog *f = qobject_cast<QFileDialog *>(QApplication::activeModalWidget());
                    if (f) { sauvegarde_vue = true; f->reject(); }
                });
                for (QAbstractButton *b : q->buttons()) {
                    if (b->text().contains(QStringLiteral("Sauvegarder puis ajouter"))) { b->click(); break; }
                }
            });
            d->accept();
        });
        action->trigger();
        QVERIFY(confirmation_vue); QVERIFY(sauvegarde_vue);
        QCOMPARE(s.comptes.lister().size(), 1);
        QCOMPARE(s.comptes.lister().first().solde_initial, qint64(12345));
        QCOMPARE(s.budgets.lister().size(), 0);
    }
    void exemple_et_menu()
    {
        Services s; FenetrePrincipale fenetre(s.contexte()); fenetre.resize(960,600); fenetre.show();
        bool vu = false;
        QTimer::singleShot(50, [&]() {
            DialogueAccueil *d = fenetre.findChild<DialogueAccueil *>();
            if (!d) {
                return;
            }
            vu = true;
            QComboBox *profil = d->findChild<QComboBox *>(QStringLiteral("liste_deroulante_profil"));
            if (profil) {
                profil->setCurrentIndex(1);
            }
            QSpinBox *jour = d->findChild<QSpinBox *>(QStringLiteral("compteur_jour"));
            if (jour) {
                jour->setValue(15);
            }
            QTimer::singleShot(50, []() {
                QMessageBox *q = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
                if (!q) {
                    return;
                }
                for (QAbstractButton *b : q->buttons()) {
                    if (b->text().contains(QStringLiteral("Ajouter l'exemple"))) { b->click(); break; }
                }
            });
            QPushButton *bouton = d->findChild<QPushButton *>(QStringLiteral("bouton_exemple"));
            if (bouton) {
                bouton->click();
            }
        });
        fenetre.demarrer_accueil(); QTest::qWait(200);
        QVERIFY(vu); QCOMPARE(s.comptes.lister().size(), 2);
        QVERIFY(s.parametres.premier_lancement_fait());
        QCOMPARE(s.parametres.profil_demo(), QStringLiteral("dépensier"));
        QCOMPARE(s.parametres.jour_debut_mois(), 15);
        QCOMPARE(s.budgets.total_depenses(QDate::currentDate()), qint64(265000));
        QVERIFY(fenetre.pile_toasts()->nombre_visibles() >= 2);
        QVERIFY(fenetre.windowTitle().contains(QStringLiteral("dépensier")));
        Compte renommable = s.comptes.lister().first();
        renommable.nom = QStringLiteral("Compte exemple renommé");
        QVERIFY(s.comptes.modifier(renommable).est_succes());
        QVERIFY(fenetre.windowTitle().contains(QStringLiteral("dépensier")));
        QTest::qWait(100); capture(&fenetre, QStringLiteral("03_tableau_de_bord_clair.png"));
        Theme::appliquer(Theme::Mode::Sombre); QTest::qWait(50);
        capture(&fenetre, QStringLiteral("04_tableau_de_bord_sombre.png"));
        QMenu *aide = nullptr;
        for (QAction *a : fenetre.menuBar()->actions()) {
            if (a->menu() && a->text().contains(QStringLiteral("Aide"))) { aide = a->menu(); }
        }
        QVERIFY(aide);
        bool trouve = false;
        for (QAction *a : aide->actions()) {
            if (a->text().contains(QStringLiteral("Charger un exemple"))) { trouve = true; }
        }
        QVERIFY(trouve); aide->popup(fenetre.mapToGlobal(QPoint(250,30))); QTest::qWait(50);
        capture(aide, QStringLiteral("05_menu_aide.png")); aide->close();
        QVERIFY(s.donnees.reinitialiser_sans_sauvegarde().est_succes());
        QVERIFY(!fenetre.windowTitle().contains(QStringLiteral("dépensier")));
        QVERIFY(!s.parametres.premier_lancement_fait());
        Theme::appliquer(Theme::Mode::Clair);
    }
};
QTEST_MAIN(TestDemoUi)
#include "test_demo_ui.moc"
