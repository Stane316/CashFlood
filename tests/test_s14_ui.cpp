#include <QtTest>

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QDialog>
#include <QFile>
#include <QFileDialog>
#include <QMessageBox>
#include <QProgressDialog>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTimer>

#include "core/contexte_application.h"
#include "core/donnees/depot_budget.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_etiquette.h"
#include "core/donnees/depot_parametre.h"
#include "core/donnees/depot_objectif_epargne.h"
#include "core/donnees/depot_recurrence.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/services/service_budget.h"
#include "core/services/service_categorie.h"
#include "core/services/service_compte.h"
#include "core/services/service_demo.h"
#include "core/services/service_donnees.h"
#include "core/services/service_etiquette.h"
#include "core/services/service_epargne.h"
#include "core/services/service_recurrence.h"
#include "core/services/service_parametres.h"
#include "core/services/service_restauration.h"
#include "core/services/service_transaction.h"
#include "ui/fenetre_principale.h"
#include "ui/theme.h"

class S14UiFixture
{
public:
    QTemporaryDir dossier;
    GestionnaireBase *base = nullptr;
    DepotCompte *depot_comptes = nullptr;
    DepotTransaction *depot_transactions = nullptr;
    DepotCategorie *depot_categories = nullptr;
    DepotBudget *depot_budgets = nullptr;
    DepotParametre *depot_parametres = nullptr;
    DepotEtiquette *depot_etiquettes = nullptr;
    DepotObjectifEpargne *depot_objectifs = nullptr;
    DepotRecurrence *depot_recurrences = nullptr;
    ServiceCompte *comptes = nullptr;
    ServiceCategorie *categories = nullptr;
    ServiceTransaction *transactions = nullptr;
    ServiceParametres *parametres = nullptr;
    ServiceEtiquette *etiquettes = nullptr;
    ServiceEpargne *epargne = nullptr;
    ServiceRecurrence *recurrences = nullptr;
    ServiceBudget *budgets = nullptr;
    ServiceDonnees *donnees = nullptr;
    ServiceRestauration *restauration = nullptr;
    ServiceDemo *demo = nullptr;
    ContexteApplication contexte;

    S14UiFixture()
    {
        base = new GestionnaireBase;
        const QString chemin = dossier.filePath(QStringLiteral("ui-test.db"));
        const Resultat ouverture = base->ouvrir(chemin);
        Q_ASSERT(ouverture.est_succes());
        depot_comptes = new DepotCompte(base);
        depot_transactions = new DepotTransaction(base);
        depot_categories = new DepotCategorie(base);
        depot_budgets = new DepotBudget(base);
        depot_parametres = new DepotParametre(base);
        depot_etiquettes = new DepotEtiquette(base);
        depot_objectifs = new DepotObjectifEpargne(base);
        depot_recurrences = new DepotRecurrence(base);
        comptes = new ServiceCompte(depot_comptes, depot_transactions, base);
        categories = new ServiceCategorie(depot_categories, depot_transactions, base);
        transactions = new ServiceTransaction(depot_transactions, depot_comptes,
                                              depot_categories, nullptr, base);
        parametres = new ServiceParametres(depot_parametres);
        etiquettes = new ServiceEtiquette(depot_etiquettes, base);
        epargne = new ServiceEpargne(depot_objectifs, base);
        recurrences = new ServiceRecurrence(depot_recurrences, depot_transactions,
                                             transactions, base);
        budgets = new ServiceBudget(depot_budgets, depot_transactions, parametres, base,
                                    depot_categories);
        donnees = new ServiceDonnees(base, depot_comptes, depot_transactions,
                                     depot_budgets, depot_categories);
        donnees->definir_depot_objectifs(depot_objectifs);
        donnees->definir_depot_recurrences(depot_recurrences);
        restauration = new ServiceRestauration(base, donnees, transactions, budgets);
        demo = new ServiceDemo(base, comptes, categories, transactions, budgets,
                               etiquettes, parametres, epargne, recurrences);

        contexte.chemin_base = chemin;
        contexte.base = base;
        contexte.est_base_ouverte = true;
        contexte.version_schema = base->version_schema();
        contexte.depot_comptes = depot_comptes;
        contexte.depot_transactions = depot_transactions;
        contexte.depot_categories = depot_categories;
        contexte.depot_budgets = depot_budgets;
        contexte.depot_parametres = depot_parametres;
        contexte.depot_etiquettes = depot_etiquettes;
        contexte.depot_objectifs_epargne = depot_objectifs;
        contexte.depot_recurrences = depot_recurrences;
        contexte.comptes = comptes;
        contexte.categories = categories;
        contexte.transactions = transactions;
        contexte.parametres = parametres;
        contexte.etiquettes = etiquettes;
        contexte.budgets = budgets;
        contexte.epargne = epargne;
        contexte.recurrences = recurrences;
        contexte.donnees = donnees;
        contexte.restauration = restauration;
        contexte.demo = demo;
    }

    ~S14UiFixture()
    {
        delete demo;
        delete restauration;
        delete donnees;
        delete budgets;
        delete recurrences;
        delete epargne;
        delete etiquettes;
        delete parametres;
        delete transactions;
        delete categories;
        delete comptes;
        delete depot_recurrences;
        delete depot_objectifs;
        delete depot_etiquettes;
        delete depot_parametres;
        delete depot_budgets;
        delete depot_categories;
        delete depot_transactions;
        delete depot_comptes;
        delete base;
    }
};

class TestS14Ui : public QObject
{
    Q_OBJECT
private:
    static QAction *action_import(FenetrePrincipale *fenetre)
    {
        const QList<QAction *> actions = fenetre->findChildren<QAction *>();
        for (QAction *action : actions) {
            if (action->text().contains(QStringLiteral("Importer des transactions CSV")))
                return action;
        }
        return nullptr;
    }

    static QTimer *piloter_dialogues(const QString &fichier,
                                     const QString &bouton_confirmation = QString(),
                                     bool annuler_apres_premier_lot = false,
                                     bool *annulation_effective = nullptr)
    {
        QTimer *pilote = new QTimer(qApp);
        pilote->setInterval(5);
        QObject::connect(pilote, &QTimer::timeout, qApp, [=]() {
            QWidget *modal = QApplication::activeModalWidget();
            if (QProgressDialog *progression = qobject_cast<QProgressDialog *>(modal)) {
                if (annuler_apres_premier_lot && progression->value() >= 500) {
                    const QList<QPushButton *> boutons = progression->findChildren<QPushButton *>();
                    for (QPushButton *bouton : boutons) {
                        if (bouton->text().contains(QStringLiteral("Annuler"), Qt::CaseInsensitive)
                            || bouton->text().contains(QStringLiteral("Cancel"), Qt::CaseInsensitive)) {
                            if (annulation_effective != nullptr) *annulation_effective = true;
                            bouton->click();
                            break;
                        }
                    }
                }
                return;
            }
            if (QFileDialog *selection = qobject_cast<QFileDialog *>(modal)) {
                selection->selectFile(fichier);
                QMetaObject::invokeMethod(selection, "accept");
                return;
            }
            if (QMessageBox *message = qobject_cast<QMessageBox *>(modal)) {
                for (QAbstractButton *button : message->buttons()) {
                    if (!bouton_confirmation.isEmpty()
                        && button->text().contains(bouton_confirmation)) {
                        button->click();
                        return;
                    }
                }
                if (QAbstractButton *ok = message->button(QMessageBox::Ok)) {
                    ok->click();
                    return;
                }
            }
            if (QDialog *dialogue = qobject_cast<QDialog *>(modal)) {
                const QList<QPushButton *> boutons = dialogue->findChildren<QPushButton *>();
                for (QPushButton *button : boutons) {
                    if (button->text() == QStringLiteral("Continuer")
                        && button->isEnabled()) {
                        button->click();
                        return;
                    }
                }
            }
        });
        pilote->start();
        return pilote;
    }

private slots:
    void initTestCase()
    {
        QCoreApplication::setOrganizationName(QStringLiteral("CashFlood-S14-Test"));
        QCoreApplication::setApplicationName(QStringLiteral("S14-UI"));
        Theme::appliquer(Theme::Mode::Clair);
    }

    void reglages_exposent_import_et_restauration()
    {
        S14UiFixture fixture;
        FenetrePrincipale fenetre(fixture.contexte);
        QVERIFY(fenetre.findChild<QPushButton *>(QStringLiteral("bouton_importer_csv")) != nullptr);
        QVERIFY(fenetre.findChild<QPushButton *>(QStringLiteral("bouton_restaurer_sauvegarde")) != nullptr);
        QVERIFY(action_import(&fenetre) != nullptr);
    }

    void menu_import_csv_execute_le_parcours_modal()
    {
        S14UiFixture fixture;
        Compte compte;
        compte.nom = QStringLiteral("Wave");
        compte.ordre = 1;
        QVERIFY(fixture.depot_comptes->inserer(compte) > 0);
        QFile csv(fixture.dossier.filePath(QStringLiteral("transactions.csv")));
        QVERIFY(csv.open(QIODevice::WriteOnly));
        csv.write("Date;Type;Catégorie;Compte;Montant;Description\n"
                  "2026-11-30;Dépense;Divers;Wave;250;Pain\n");
        csv.close();

        FenetrePrincipale fenetre(fixture.contexte);
        QAction *action = action_import(&fenetre);
        QVERIFY(action != nullptr);
        QTimer *pilote = piloter_dialogues(csv.fileName());
        action->trigger();
        pilote->stop();
        pilote->deleteLater();
        QCOMPARE(fixture.depot_transactions->lister(FiltreTransactions()).size(), 1);
    }

    void annulation_ui_apres_un_lot_sql_ne_persiste_aucune_transaction()
    {
        S14UiFixture fixture;
        Compte compte;
        compte.nom = QStringLiteral("Wave");
        compte.ordre = 1;
        QVERIFY(fixture.depot_comptes->inserer(compte) > 0);
        QFile csv(fixture.dossier.filePath(QStringLiteral("transactions_5000.csv")));
        QVERIFY(csv.open(QIODevice::WriteOnly));
        csv.write("Date;Type;Catégorie;Compte;Montant;Description\n");
        for (int i = 0; i < 5000; ++i) {
            csv.write("2026-11-30;Dépense;Alimentation;Wave;250;item-");
            csv.write(QByteArray::number(i));
            csv.write("\n");
        }
        csv.close();

        FenetrePrincipale fenetre(fixture.contexte);
        QAction *action = action_import(&fenetre);
        QVERIFY(action != nullptr);
        bool annulation_effective = false;
        QTimer *pilote = piloter_dialogues(csv.fileName(), QString(), true,
                                            &annulation_effective);
        action->trigger();
        pilote->stop();
        pilote->deleteLater();
        QVERIFY(annulation_effective);
        QCOMPARE(fixture.depot_transactions->lister(FiltreTransactions()).size(), 0);
    }

    void restauration_ui_recharge_la_base_apres_confirmation()
    {
        S14UiFixture fixture;
        Compte compte;
        compte.nom = QStringLiteral("Wave");
        compte.ordre = 1;
        QVERIFY(fixture.depot_comptes->inserer(compte) > 0);
        const QString copie = fixture.dossier.filePath(QStringLiteral("restore.db"));
        QVERIFY(fixture.donnees->sauvegarder(copie).est_succes());
        QFile copie_fichier(copie);
        QVERIFY(copie_fichier.open(QIODevice::ReadWrite));
        QVERIFY(copie_fichier.setFileTime(QDateTime::currentDateTime().addDays(-1),
                                          QFileDevice::FileModificationTime));
        copie_fichier.close();
        compte.nom = QStringLiteral("Cash");
        compte.ordre = 2;
        QVERIFY(fixture.depot_comptes->inserer(compte) > 0);
        QCOMPARE(fixture.depot_comptes->lister().size(), 2);

        FenetrePrincipale fenetre(fixture.contexte);
        QTimer *pilote = piloter_dialogues(copie, QStringLiteral("Restaurer cette sauvegarde"));
        const bool invoque = QMetaObject::invokeMethod(&fenetre, "restaurer_sauvegarde");
        pilote->stop();
        pilote->deleteLater();
        QVERIFY(invoque);
        QCOMPARE(fixture.depot_comptes->lister().size(), 1);
        QCOMPARE(fixture.depot_comptes->lister().first().nom, QStringLiteral("Wave"));
    }
};

QTEST_MAIN(TestS14Ui)
#include "test_s14_ui.moc"
