// ----------------------------------------------------------------------------
// test_demo_ui.cpp
// Rôle : implémentation et vérification du sprint S09.
// Module : S09   Auteur : équipe Ca$hfl00d
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QApplication>
#include <QAbstractButton>
#include <QLabel>
#include <QComboBox>
#include <QDir>
#include <QMenu>
#include <QFileDialog>
#include <QInputDialog>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QProgressBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QStackedWidget>
#include <QSpinBox>
#include <QTimer>
#include "core/donnees/gestionnaire_base.h"
#include "core/modele/filtre_transactions.h"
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
#include "core/modele/recurrence.h"
#include "ui/fenetre_principale.h"
#include "ui/dialogues/dialogue_accueil.h"
#include "ui/theme.h"
#include "ui/pages/page_budgets.h"

class TestDemoUi : public QObject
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
            ContexteApplication c; c.base = &base; c.est_base_ouverte = true; c.version_schema = base.version_schema();
            c.comptes = &comptes; c.categories = &categories; c.transactions = &transactions;
            c.parametres = &parametres; c.budgets = &budgets; c.donnees = &donnees;
            c.etiquettes = &etiquettes; c.demo = &demo;
            c.epargne = &epargne; c.recurrences = &recurrences; return c;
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
        QCOMPARE(s.epargne.lister().size(), 1);
        QCOMPARE(s.epargne.versements(s.epargne.lister().first().id).size(), 3);
        QCOMPARE(s.recurrences.lister().size(), 2);
        QVERIFY(s.recurrences.compter_dans_les_jours(QDate::currentDate(), 7) >= 1);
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
    void objectifs_et_recurrences_sont_visibles_et_generer_est_explicite()
    {
        Services s;
        FenetrePrincipale fenetre(s.contexte());
        fenetre.resize(960, 600);
        fenetre.show();

        // Le chargement survient APRÈS la création des pages et de leurs abonnements :
        // on vérifie ce que l'utilisateur voit, pas seulement le contenu des dépôts.
        const Resultat charge = s.demo.charger(PlanDemo::Profil::Equilibre,
                                                QDate::currentDate(), 0xA1, false);
        QVERIFY2(charge.est_succes(), qPrintable(charge.message()));
        QStackedWidget *pile = fenetre.findChild<QStackedWidget *>();
        QVERIFY(pile != nullptr);
        pile->setCurrentIndex(PagesFenetre::Budgets);
        QCoreApplication::processEvents();

        PageBudgets *page = fenetre.findChild<PageBudgets *>();
        QVERIFY(page != nullptr);
        QTabWidget *onglets = page->findChild<QTabWidget *>();
        QVERIFY(onglets != nullptr);
        int index_objectifs = -1;
        int index_recurrences = -1;
        for (int i = 0; i < onglets->count(); ++i) {
            if (onglets->tabText(i) == QStringLiteral("Objectifs")) index_objectifs = i;
            if (onglets->tabText(i) == QStringLiteral("Récurrences")) index_recurrences = i;
        }
        QVERIFY(index_objectifs >= 0);
        QVERIFY(index_recurrences >= 0);

        onglets->setCurrentIndex(index_objectifs);
        QCOMPARE(onglets->widget(index_objectifs)->findChildren<QProgressBar *>().size(), 1);
        bool nom_objectif_visible = false;
        const QString nom_objectif = s.epargne.lister().first().nom;
        const QList<QLabel *> etiquettes_objectif =
            onglets->widget(index_objectifs)->findChildren<QLabel *>();
        for (QLabel *etiquette : etiquettes_objectif) {
            if (etiquette->text().contains(nom_objectif)) nom_objectif_visible = true;
        }
        QVERIFY(nom_objectif_visible);

        onglets->setCurrentIndex(index_recurrences);
        QTableWidget *tableau = onglets->widget(index_recurrences)
                                    ->findChild<QTableWidget *>(QStringLiteral("tableau_recurrences"));
        QVERIFY(tableau != nullptr);
        QCOMPARE(tableau->rowCount(), 2);
        QCOMPARE(s.transactions.rechercher(FiltreTransactions()).size(), 90);

        // Les deux modèles du profil sont futurs : le clic n'invente pas d'occurrence et
        // annonce explicitement pourquoi aucune transaction n'a été créée.
        QPushButton *generer = page->findChild<QPushButton *>(
            QStringLiteral("bouton_generer_recurrences"));
        QVERIFY(generer != nullptr);
        QVERIFY(generer->toolTip().contains(QStringLiteral("échéance")));
        QString retour_aucune_echeance;
        QTimer::singleShot(40, [&]() {
            QMessageBox *message = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            if (message != nullptr) {
                retour_aucune_echeance = message->text();
                message->accept();
            }
        });
        generer->click();
        QVERIFY(retour_aucune_echeance.contains(QStringLiteral("Aucune occurrence")));
        QCOMPARE(s.transactions.rechercher(FiltreTransactions()).size(), 90);

        // Une échéance due est réellement matérialisée en transaction au clic.
        const QList<Compte> comptes = s.comptes.lister();
        QVERIFY(!comptes.isEmpty());
        int categorie_alimentation = 0;
        const QList<Categorie> categories = s.categories.lister();
        for (const Categorie &categorie : categories) {
            if (categorie.nom == QStringLiteral("Alimentation")) categorie_alimentation = categorie.id;
        }
        QVERIFY(categorie_alimentation > 0);
        Recurrence due;
        due.nom = QStringLiteral("Échéance de recette UI");
        due.type = TypeTransaction::depense;
        due.montant_cents = 12500;
        due.compte_id = comptes.first().id;
        due.categorie_id = categorie_alimentation;
        due.periode = PeriodeRecurrence::Hebdomadaire;
        due.date_debut = QDate::currentDate();
        due.jour_de_semaine = due.date_debut.dayOfWeek();
        QVERIFY(s.recurrences.creer(due).est_succes());
        QCoreApplication::processEvents();
        QCOMPARE(tableau->rowCount(), 3);

        QString retour_generation;
        QTimer::singleShot(40, [&]() {
            QMessageBox *message = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            if (message != nullptr) {
                retour_generation = message->text();
                message->accept();
            }
        });
        generer->click();
        QVERIFY(retour_generation.contains(QStringLiteral("1 transaction")));
        QCOMPARE(s.transactions.rechercher(FiltreTransactions()).size(), 91);
        QCOMPARE(s.recurrences.compter_dues(), 0);
    }


    void les_quatre_profils_sont_rendus_dans_les_deux_onglets()
    {
        const PlanDemo::Profil profils[] = {
            PlanDemo::Profil::Equilibre, PlanDemo::Profil::Depensier,
            PlanDemo::Profil::Epargnant, PlanDemo::Profil::EpargneIntensive
        };
        for (int i = 0; i < 4; ++i) {
            Services s;
            FenetrePrincipale fenetre(s.contexte());
            fenetre.resize(960, 600);
            fenetre.show();
            const Resultat charge = s.demo.charger(profils[i], QDate::currentDate(),
                                                    quint32(0xA1 + i), false);
            QVERIFY2(charge.est_succes(), qPrintable(charge.message()));
            QStackedWidget *pile = fenetre.findChild<QStackedWidget *>();
            QVERIFY(pile != nullptr);
            pile->setCurrentIndex(PagesFenetre::Budgets);
            QCoreApplication::processEvents();

            PageBudgets *page = fenetre.findChild<PageBudgets *>();
            QVERIFY(page != nullptr);
            QTabWidget *onglets = page->findChild<QTabWidget *>();
            QVERIFY(onglets != nullptr);
            int index_objectifs = -1;
            int index_recurrences = -1;
            for (int onglet = 0; onglet < onglets->count(); ++onglet) {
                if (onglets->tabText(onglet) == QStringLiteral("Objectifs")) index_objectifs = onglet;
                if (onglets->tabText(onglet) == QStringLiteral("Récurrences")) index_recurrences = onglet;
            }
            QVERIFY(index_objectifs >= 0);
            QVERIFY(index_recurrences >= 0);
            onglets->setCurrentIndex(index_objectifs);
            QCOMPARE(onglets->widget(index_objectifs)->findChildren<QProgressBar *>().size(), 1);
            onglets->setCurrentIndex(index_recurrences);
            QTableWidget *tableau = onglets->widget(index_recurrences)
                                        ->findChild<QTableWidget *>(QStringLiteral("tableau_recurrences"));
            QVERIFY(tableau != nullptr);
            QCOMPARE(tableau->rowCount(), 2);
            QCOMPARE(s.epargne.lister().size(), 1);
            QCOMPARE(s.recurrences.lister().size(), 2);
        }
    }

    void reinitialisation_permet_un_autre_profil_des_le_nouvel_accueil()
    {
        Services s;
        FenetrePrincipale fenetre(s.contexte());
        fenetre.resize(960, 600);
        fenetre.show();
        QVERIFY(s.demo.charger(PlanDemo::Profil::Equilibre, QDate::currentDate(),
                               0xA1, false).est_succes());
        QVERIFY(s.parametres.definir_premier_lancement_fait(true).est_succes());

        QVERIFY(s.donnees.reinitialiser_sans_sauvegarde().est_succes());
        QVERIFY(s.parametres.profil_demo().isEmpty());
        QVERIFY(s.parametres.comptes_demo().isEmpty());
        QTRY_VERIFY(fenetre.findChild<DialogueAccueil *>() != nullptr);
        DialogueAccueil *accueil = fenetre.findChild<DialogueAccueil *>();
        QVERIFY(accueil->isVisible());
        QComboBox *profil = accueil->findChild<QComboBox *>(
            QStringLiteral("liste_deroulante_profil"));
        QVERIFY(profil != nullptr);
        profil->setCurrentIndex(1); // choix différent du profil équilibré précédent
        QPushButton *bouton_exemple = accueil->findChild<QPushButton *>(
            QStringLiteral("bouton_exemple"));
        QVERIFY(bouton_exemple != nullptr);

        QTimer::singleShot(40, [&]() {
            QMessageBox *message = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            if (message == nullptr) return;
            for (QAbstractButton *bouton : message->buttons()) {
                if (bouton->text().contains(QStringLiteral("Ajouter l'exemple"))) {
                    bouton->click();
                    return;
                }
            }
        });
        bouton_exemple->click();
        QTRY_COMPARE(s.parametres.profil_demo(), QStringLiteral("dépensier"));
        QCOMPARE(s.epargne.lister().size(), 1);
        QCOMPARE(s.recurrences.lister().size(), 2);
        QCOMPARE(s.transactions.rechercher(FiltreTransactions()).size(), 90);
    }

};
QTEST_MAIN(TestDemoUi)
#include "test_demo_ui.moc"
