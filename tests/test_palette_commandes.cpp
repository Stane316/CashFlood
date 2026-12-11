// Rôle : tests du catalogue et de la palette S11.
// Module : S11   Auteur : équipe Ca$hfl00d
#include <QtTest>
#include <QElapsedTimer>
#include <QLineEdit>
#include <QListWidget>
#include <QMenuBar>
#include <QDialog>
#include <QSet>
#include "ui/widgets/palette_commandes.h"
#include <QApplication>
#include <QElapsedTimer>
#include <QSqlQuery>
#include <QDir>
#include <QLabel>
#include <QPushButton>
#include <QTabWidget>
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
#include "ui/pages/page_analyses.h"
#include "ui/widgets/barre_filtres.h"
#include "ui/widgets/calendrier_thermique.h"
#include "ui/theme.h"

class TestPaletteCommandes : public QObject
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
private slots:
    void catalogue_et_filtrage()
    {
        const auto commandes = CatalogueCommandes::construire();
        QSet<QString> ids;
        for (const CommandePalette &c : commandes) { QVERIFY(!ids.contains(c.id)); QVERIFY(c.icone != Icones::Nom::Aucune); ids.insert(c.id); }
        QVERIFY(ids.contains(QStringLiteral("tableau"))); QVERIFY(ids.contains(QStringLiteral("exemple")));
        QCOMPARE(CatalogueCommandes::filtrer(commandes, QStringLiteral("REGLAGES")).first().id, QStringLiteral("reglages"));
        QVERIFY(CatalogueCommandes::filtrer(commandes, QStringLiteral("xyzxyz")).isEmpty());
        const auto trans = CatalogueCommandes::filtrer(commandes, QStringLiteral("trans"));
        bool page = false, nouvelle = false;
        for (const auto &c : trans) { page |= c.id == QStringLiteral("transactions"); nouvelle |= c.id == QStringLiteral("nouvelle_transaction"); }
        QVERIFY(page && nouvelle);
    }
    void sans_base_commandes_indisponibles()
    {
        ContexteApplication contexte;
        contexte.est_base_ouverte = false;
        FenetrePrincipale fenetre(contexte); fenetre.resize(960, 600); fenetre.show(); QTest::qWait(30);
        QAction *ouvrir = fenetre.findChild<QAction *>(QStringLiteral("action_palette_commandes")); QVERIFY(ouvrir);
        ouvrir->trigger();
        PaletteCommandes *palette = fenetre.findChild<PaletteCommandes *>(); QVERIFY(palette && palette->isVisible());
        QLineEdit *recherche = palette->findChild<QLineEdit *>(QStringLiteral("recherche_commandes")); QVERIFY(recherche);
        recherche->setText(QStringLiteral("transactions"));
        QListWidget *liste = palette->findChild<QListWidget *>(QStringLiteral("liste_commandes")); QVERIFY(liste);
        QVERIFY(liste->count() > 0); QVERIFY(!(liste->item(0)->flags() & Qt::ItemIsEnabled));
        QVERIFY(liste->item(0)->toolTip().contains(QStringLiteral("base")));
        palette->reject();
    }
    void raccourcis_saisie_navigation_et_modale()
    {
        Services s; FenetrePrincipale f(s.contexte()); f.resize(960,600); f.show(); QTest::qWait(100);
        QSet<QString> raccourcis;
        for (QAction *a : f.findChildren<QAction *>()) {
            if (a->shortcut().isEmpty()) { continue; }
            const QString key = a->shortcut().toString(QKeySequence::PortableText);
            QVERIFY2(!raccourcis.contains(key), qPrintable(key)); raccourcis.insert(key);
        }
        QVERIFY(raccourcis.contains(QStringLiteral("Ctrl+K")));
        QVERIFY(raccourcis.contains(QStringLiteral("Ctrl+S")));
        QVERIFY(raccourcis.contains(QStringLiteral("Ctrl+E")));
        QVERIFY(raccourcis.contains(QStringLiteral("Ctrl+N")));
        QVERIFY(raccourcis.contains(QStringLiteral("F5")));
        QVERIFY(raccourcis.contains(QStringLiteral("Ctrl+Shift+T")));
        qInfo() << "Raccourcis plateforme :" << raccourcis;
        const QString quitter = QKeySequence(QKeySequence::Quit).toString(QKeySequence::PortableText);
        if (!quitter.isEmpty()) { QVERIFY(raccourcis.contains(quitter)); }
        QVERIFY(raccourcis.contains(QStringLiteral("Del")));
        QVERIFY(raccourcis.contains(QStringLiteral("Esc")));
        QLineEdit champ(&f); champ.setText(QStringLiteral("texte conservé")); champ.show(); champ.setFocus();
        QElapsedTimer t; t.start(); QTest::keyClick(&champ, Qt::Key_K, Qt::ControlModifier);
        PaletteCommandes *p = f.findChild<PaletteCommandes *>(); QVERIFY(p && p->isVisible());
        QVERIFY2(f.frameGeometry().contains(p->frameGeometry()), "La palette dépasse la fenêtre 960×600");
        QLineEdit *recherche = p->findChild<QLineEdit *>(QStringLiteral("recherche_commandes")); QVERIFY(recherche);
        QTRY_VERIFY(recherche->hasFocus());
        qInfo() << "Ouverture et focus palette (ms) :" << t.elapsed(); QVERIFY(t.elapsed() < 100);
        QCOMPARE(recherche->text(), QString());
        const QString preuves = qEnvironmentVariable("S11_PREUVES");
        if (!preuves.isEmpty()) { QDir().mkpath(preuves); p->grab().save(preuves + QStringLiteral("/01_palette_clair.png")); }
        QTest::keyClick(recherche, Qt::Key_Down);
        QListWidget *liste_clavier = p->findChild<QListWidget *>(QStringLiteral("liste_commandes"));
        QCOMPARE(liste_clavier->currentRow(), 1);
        recherche->setText(QStringLiteral("regl"));
        if (!preuves.isEmpty()) { p->grab().save(preuves + QStringLiteral("/02_filtre.png")); }
        recherche->setText(QStringLiteral("xyzxyz"));
        QVERIFY(p->findChild<QLabel *>(QStringLiteral("commandes_vides"))->isVisible());
        if (!preuves.isEmpty()) { p->grab().save(preuves + QStringLiteral("/03_aucun_resultat.png")); }
        recherche->clear();
        QTest::keyClick(recherche, Qt::Key_Escape); QVERIFY(!p->isVisible()); QCOMPARE(champ.text(), QStringLiteral("texte conservé")); QTRY_VERIFY(champ.hasFocus()); QTest::qWait(20);
        QAction *action_palette = f.findChild<QAction *>(QStringLiteral("action_palette_commandes")); QVERIFY(action_palette);
        const QStringList pages = {QStringLiteral("comptes"), QStringLiteral("transactions"), QStringLiteral("budgets"), QStringLiteral("categories"), QStringLiteral("reglages")};
        const QStringList noms = {QStringLiteral("PageComptes"), QStringLiteral("PageTransactions"), QStringLiteral("PageBudgets"), QStringLiteral("PageCategories"), QStringLiteral("PageReglages")};
        for (int i = 0; i < pages.size(); ++i) {
            action_palette->trigger(); QVERIFY(p->isVisible());
            recherche->setText(pages[i]); QTest::keyClick(recherche, Qt::Key_Return); QVERIFY(!p->isVisible()); QTest::qWait(20);
            QWidget *page = i == 1 ? static_cast<QWidget *>(f.findChild<PageTransactions *>()) : f.findChild<QWidget *>(noms[i]); QVERIFY2(page && page->isVisible(), qPrintable(noms[i]));
        }
        action_palette->trigger(); recherche->setText(QStringLiteral("supprimer la transaction"));
        QListWidget *liste = p->findChild<QListWidget *>(QStringLiteral("liste_commandes")); QVERIFY(liste);
        QVERIFY(liste->count() >= 1); QVERIFY(!(liste->item(0)->flags() & Qt::ItemIsEnabled));
        QVERIFY(!liste->item(0)->toolTip().isEmpty());
        if (!preuves.isEmpty()) { p->grab().save(preuves + QStringLiteral("/04_commande_grisee.png")); }
        Theme::appliquer(Theme::Mode::Sombre); QTest::qWait(30);
        if (!preuves.isEmpty()) { p->grab().save(preuves + QStringLiteral("/05_palette_sombre.png")); }
        QTest::keyClick(recherche, Qt::Key_Escape); Theme::appliquer(Theme::Mode::Clair);
        action_palette->trigger(); QVERIFY(p->isVisible());
        QAction *theme_action = nullptr;
        for (QAction *a : f.findChildren<QAction *>()) { if (a->shortcut() == QKeySequence(Qt::CTRL + Qt::SHIFT + Qt::Key_T)) { theme_action = a; break; } }
        QVERIFY(theme_action); QSignalSpy theme_spy(theme_action, &QAction::triggered);
        recherche->setText(QStringLiteral("theme")); QTest::keyClick(recherche, Qt::Key_Return);
        QCOMPARE(theme_spy.count(), 1); QCOMPARE(Theme::mode_courant(), Theme::Mode::Sombre);
        Theme::appliquer(Theme::Mode::Clair); QTest::qWait(20);
        QDialog modale(&f); modale.setWindowModality(Qt::WindowModal);
        QLineEdit saisie_modale(&modale); saisie_modale.show(); modale.show(); QTest::qWait(30);
        saisie_modale.setFocus(); QTest::keyClick(&saisie_modale, Qt::Key_K, Qt::ControlModifier);
        QVERIFY(!p->isVisible()); action_palette->trigger(); QVERIFY(!p->isVisible());
        QTest::keyClicks(&saisie_modale, QStringLiteral("abc")); QCOMPARE(saisie_modale.text(), QStringLiteral("abc"));
        modale.close();
    }
};
QTEST_MAIN(TestPaletteCommandes)
#include "test_palette_commandes.moc"
