// ----------------------------------------------------------------------------
// test_service_demo.cpp
// Rôle : implémentation et vérification du sprint S09.
// Module : S09   Auteur : équipe Ca$hfl00d
// ----------------------------------------------------------------------------
// S09 : vérifications du chargement réel par les services, sur SQLite en mémoire.
#include <QtTest>
#include <QElapsedTimer>
#include <QTemporaryDir>
#include <QSqlQuery>
#include <QSignalSpy>
#include "registre_tests.h"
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
#include "core/services/service_parametres.h"
#include "core/services/service_etiquette.h"
#include "core/services/service_epargne.h"
#include "core/services/service_recurrence.h"
#include "core/services/service_demo.h"
#include "core/modele/filtre_transactions.h"

class TestServiceDemo : public QObject
{
    Q_OBJECT
    struct Services {
        GestionnaireBase base;
        DepotCompte dc{&base};
        DepotCategorie dk{&base};
        DepotTransaction dt{&base};
        DepotBudget db{&base};
        DepotParametre dp{&base};
        DepotEtiquette de{&base};
        DepotObjectifEpargne doe{&base};
        DepotRecurrence dr{&base};
        ServiceCompte comptes{&dc, &dt, &base};
        ServiceCategorie categories{&dk, &dt, &base};
        ServiceTransaction transactions{&dt, &dc, &dk};
        ServiceParametres parametres{&dp};
        ServiceBudget budgets{&db, &dt, &parametres, &base, &dk};
        ServiceEtiquette etiquettes{&de, &base};
        ServiceEpargne epargne{&doe, &base};
        ServiceRecurrence recurrences{&dr, &dt, &transactions, &base};
        ServiceDemo demo{&base, &comptes, &categories, &transactions, &budgets, &etiquettes,
                         &parametres, &epargne, &recurrences};
        explicit Services(const QString &chemin = QStringLiteral(":memory:")) { base.ouvrir(chemin); }
    };
private slots:
    void charger_quatre_profils_et_totaux()
    {
        const PlanDemo::Profil profils[] = {PlanDemo::Profil::Equilibre, PlanDemo::Profil::Depensier,
            PlanDemo::Profil::Epargnant, PlanDemo::Profil::EpargneIntensive};
        const qint64 revenus[] = {750000, 540000, 1200000, 1200000};
        const qint64 depenses[] = {705000, 795000, 630000, 240000};
        const qint64 cibles[] = {150000, 300000, 600000, 1200000};
        const qint64 versements[] = {15000, 6000, 150000, 360000};
        for (int p = 0; p < 4; ++p) {
            Services s;
            const QDate date = QDate::currentDate();
            const int version = s.base.version_schema();
            ServiceDemo::Bilan bilan;
            QSignalSpy objectifs_modifies(&s.epargne, &ServiceEpargne::objectifs_modifies);
            QSignalSpy recurrences_modifiees(&s.recurrences, &ServiceRecurrence::recurrences_modifiees);
            QElapsedTimer chrono; chrono.start();
            Resultat r = s.demo.charger(profils[p], date, PlanDemo::graine_par_defaut(profils[p]), false, &bilan);
            QVERIFY2(r.est_succes(), qPrintable(r.message()));
            QCOMPARE(bilan.comptes, 2); QCOMPARE(bilan.categories_creees, 1);
            QCOMPARE(bilan.categories_utilisees, 10); QCOMPARE(bilan.transactions, 90);
            QCOMPARE(bilan.budgets, 3); QCOMPARE(bilan.etiquettes, 4);
            QCOMPARE(bilan.revenus, revenus[p]); QCOMPARE(bilan.depenses, depenses[p]);
            QCOMPARE(s.base.version_schema(), version);
            QCOMPARE(s.comptes.lister().size(), 2); QCOMPARE(s.categories.lister().size(), 10);
            QCOMPARE(s.transactions.rechercher(FiltreTransactions()).size(), 90);
            QCOMPARE(s.budgets.lister().size(), 3); QCOMPARE(s.etiquettes.lister().size(), 4);
            QCOMPARE(bilan.objectifs, 1); QCOMPARE(bilan.versements, 3); QCOMPARE(bilan.recurrences, 2);
            QCOMPARE(objectifs_modifies.count(), 1); QCOMPARE(recurrences_modifiees.count(), 1);
            QCOMPARE(s.epargne.lister().size(), 1); QCOMPARE(s.recurrences.lister().size(), 2);
            const QList<ObjectifEpargne> objectifs = s.epargne.lister();
            QCOMPARE(objectifs.first().montant_cible_cents, cibles[p]);
            QCOMPARE(objectifs.first().montant_epargne_cents, versements[p]);
            QCOMPARE(s.epargne.versements(objectifs.first().id).size(), 3);
            for (const VersementEpargne &versement : s.epargne.versements(objectifs.first().id)) {
                QVERIFY(versement.date <= date);
            }
            QVERIFY(s.recurrences.compter_dans_les_jours(date, 7) >= 1);
            for (const Recurrence &recurrence : s.recurrences.lister()) {
                QVERIFY(recurrence.actif);
                QVERIFY(s.recurrences.prochaine_echeance(recurrence.id, date) > date);
            }
            QCOMPARE(s.transactions.rechercher(FiltreTransactions()).size(), 90);
            QCOMPARE(s.budgets.total_depenses(date), depenses[p] / 3);
            const QList<ProgressionBudget> progressions = s.budgets.progressions(date);
            QCOMPARE(progressions.size(), 3);
            for (const ProgressionBudget &progression : progressions) {
                if (p == 0) {
                    QVERIFY(progression.pourcentage() >= 85 && progression.pourcentage() <= 95);
                }
                if (p == 1) {
                    QVERIFY(progression.est_depasse());
                }
                if (p == 2 || p == 3) {
                    QVERIFY(progression.pourcentage() < 80);
                }
            }
            qint64 total = 0;
            for (const Compte &c : s.comptes.lister()) {
                total += s.comptes.solde(c);
            }
            QCOMPARE(total, qint64(1000000) + revenus[p] - depenses[p]);
            QVERIFY(!s.demo.charger(profils[p], date, 1, false).est_succes());
            QVERIFY(!s.demo.charger(profils[p], date, 1, true).est_succes());
            QCOMPARE(s.transactions.rechercher(FiltreTransactions()).size(), 90);
            QCOMPARE(objectifs_modifies.count(), 1); QCOMPARE(recurrences_modifiees.count(), 1);
            QCOMPARE(s.epargne.lister().size(), 1);
            QCOMPARE(s.recurrences.lister().size(), 2);
        }
    }
    void periode_debut_decalee()
    {
        Services s;
        QVERIFY(s.parametres.definir_jour_debut_mois(15).est_succes());
        const QDate date = QDate::currentDate();
        QVERIFY(s.demo.charger(PlanDemo::Profil::Equilibre, date, 0xA1, false).est_succes());
        QCOMPARE(s.budgets.total_depenses(date), qint64(235000));
        const QList<ProgressionBudget> progressions = s.budgets.progressions(date);
        QCOMPARE(progressions.size(), 3);
        for (const ProgressionBudget &progression : progressions) {
            QVERIFY(progression.pourcentage() >= 85 && progression.pourcentage() <= 95);
        }
    }
    void chargement_sur_fichier_dans_la_limite_locale()
    {
        QTemporaryDir dossier; QVERIFY(dossier.isValid());
        Services s(dossier.filePath(QStringLiteral("base.db")));
        QElapsedTimer chrono; chrono.start();
        const Resultat r = s.demo.charger(PlanDemo::Profil::Equilibre, QDate::currentDate(), 0xA1, false);
        QVERIFY2(r.est_succes(), qPrintable(r.message()));
        qInfo() << "Performance S09 sur fichier (ms) :" << chrono.elapsed();
        QVERIFY2(chrono.elapsed() < 2000, "Chargement sur fichier >= 2 secondes");
    }
    void deux_bases_donnent_le_meme_jeu()
    {
        Services a; Services b;
        const QDate date = QDate::currentDate();
        QVERIFY(a.demo.charger(PlanDemo::Profil::Epargnant, date, 0xC3, false).est_succes());
        QVERIFY(b.demo.charger(PlanDemo::Profil::Epargnant, date, 0xC3, false).est_succes());
        const QList<Transaction> ta = a.transactions.rechercher(FiltreTransactions());
        const QList<Transaction> tb = b.transactions.rechercher(FiltreTransactions());
        QCOMPARE(ta.size(), tb.size());
        for (int i = 0; i < ta.size(); ++i) {
            QCOMPARE(ta[i].compte_id, tb[i].compte_id);
            QCOMPARE(ta[i].categorie_id, tb[i].categorie_id);
            QCOMPARE(int(ta[i].type), int(tb[i].type));
            QCOMPARE(ta[i].montant, tb[i].montant);
            QCOMPARE(ta[i].date_operation, tb[i].date_operation);
            QCOMPARE(ta[i].description, tb[i].description);
            QCOMPARE(a.etiquettes.etiquettes_de(ta[i].id), b.etiquettes.etiquettes_de(tb[i].id));
        }
    }
    void refus_et_rollback_en_cas_de_collision()
    {
        Services s;
        QVERIFY(s.comptes.creer(QStringLiteral("Compte personnel"), 12345).est_succes());
        QVERIFY(!s.demo.charger(PlanDemo::Profil::Equilibre, QDate::currentDate(), 0xA1, false).est_succes());
        QCOMPARE(s.comptes.lister().size(), 1);
        // La création de l'étiquette échoue APRÈS création des comptes et catégorie ;
        // toutes les écritures du lot doivent disparaître, sans effacer l'étiquette initiale.
        QVERIFY(s.etiquettes.creer(QStringLiteral("Exemple maison")).est_succes());
        ServiceDemo::Bilan bilan;
        const Resultat r = s.demo.charger(PlanDemo::Profil::Equilibre, QDate::currentDate(), 0xA1, true, &bilan);
        QVERIFY(!r.est_succes());
        QCOMPARE(bilan.comptes, 0); QCOMPARE(s.comptes.lister().size(), 1);
        QCOMPARE(s.categories.lister().size(), 9); QCOMPARE(s.budgets.lister().size(), 0);
        QCOMPARE(s.transactions.rechercher(FiltreTransactions()).size(), 0);
        QCOMPARE(s.etiquettes.lister().size(), 1);
        QCOMPARE(s.comptes.lister().first().solde_initial, qint64(12345));
    }
    void echec_d_une_transaction_annule_tout_le_lot()
    {
        Services s;
        QSqlQuery q(s.base.base());
        QVERIFY(q.exec(QStringLiteral("CREATE TRIGGER echec_demo BEFORE INSERT ON transactions "
                                      "WHEN NEW.description = 'Transport quotidien' "
                                      "BEGIN SELECT RAISE(ABORT, 'refus test'); END")));
        QSignalSpy transactions(&s.transactions, &ServiceTransaction::transactions_modifiees);
        QSignalSpy comptes(&s.comptes, &ServiceCompte::comptes_modifies);
        QSignalSpy objectifs(&s.epargne, &ServiceEpargne::objectifs_modifies);
        QSignalSpy recurrences(&s.recurrences, &ServiceRecurrence::recurrences_modifiees);
        const Resultat resultat = s.demo.charger(PlanDemo::Profil::Equilibre,
                                                  QDate::currentDate(), 0xA1, false);
        QVERIFY(!resultat.est_succes());
        QCOMPARE(s.comptes.lister().size(), 0);
        QCOMPARE(s.categories.lister().size(), 9);
        QCOMPARE(s.etiquettes.lister().size(), 0);
        QCOMPARE(s.budgets.lister().size(), 0);
        QCOMPARE(s.transactions.rechercher(FiltreTransactions()).size(), 0);
        QVERIFY(s.parametres.profil_demo().isEmpty());
        QCOMPARE(transactions.count(), 0);
        QCOMPARE(comptes.count(), 0);
        QCOMPARE(objectifs.count(), 0);
        QCOMPARE(recurrences.count(), 0);
        QCOMPARE(s.epargne.lister().size(), 0);
        QCOMPARE(s.recurrences.lister().size(), 0);
    }
    void echec_apres_objectif_annule_tout_le_lot()
    {
        Services s;
        QSqlQuery q(s.base.base());
        QVERIFY(q.exec(QStringLiteral("CREATE TRIGGER echec_versement BEFORE INSERT ON versements_epargne "
                                      "WHEN (SELECT COUNT(*) FROM versements_epargne) >= 1 "
                                      "BEGIN SELECT RAISE(ABORT, 'refus versement'); END")));
        QSignalSpy objectifs(&s.epargne, &ServiceEpargne::objectifs_modifies);
        QSignalSpy recurrences(&s.recurrences, &ServiceRecurrence::recurrences_modifiees);
        ServiceDemo::Bilan bilan;
        const QDate date = QDate::currentDate();
        const Resultat resultat = s.demo.charger(PlanDemo::Profil::Equilibre, date, 0xA1,
                                                  false, &bilan);
        QVERIFY(!resultat.est_succes());
        QCOMPARE(bilan.comptes, 0); QCOMPARE(bilan.transactions, 0);
        QCOMPARE(bilan.objectifs, 0); QCOMPARE(bilan.versements, 0); QCOMPARE(bilan.recurrences, 0);
        QCOMPARE(s.comptes.lister().size(), 0);
        QCOMPARE(s.transactions.rechercher(FiltreTransactions()).size(), 0);
        QCOMPARE(s.epargne.lister().size(), 0);
        QCOMPARE(s.recurrences.lister().size(), 0);
        QCOMPARE(objectifs.count(), 0); QCOMPARE(recurrences.count(), 0);
    }

    void echec_apres_premier_modele_annule_tout_le_lot()
    {
        Services s;
        QSqlQuery q(s.base.base());
        QVERIFY(q.exec(QStringLiteral("CREATE TRIGGER echec_recurrence BEFORE INSERT ON recurrences "
                                      "WHEN NEW.type = 'depense' "
                                      "BEGIN SELECT RAISE(ABORT, 'refus recurrence'); END")));
        QSignalSpy objectifs(&s.epargne, &ServiceEpargne::objectifs_modifies);
        QSignalSpy recurrences(&s.recurrences, &ServiceRecurrence::recurrences_modifiees);
        ServiceDemo::Bilan bilan;
        const QDate date = QDate::currentDate();
        const Resultat resultat = s.demo.charger(PlanDemo::Profil::Epargnant, date, 0xC3,
                                                  false, &bilan);
        QVERIFY(!resultat.est_succes());
        QCOMPARE(bilan.comptes, 0); QCOMPARE(bilan.transactions, 0);
        QCOMPARE(bilan.objectifs, 0); QCOMPARE(bilan.versements, 0); QCOMPARE(bilan.recurrences, 0);
        QCOMPARE(s.comptes.lister().size(), 0);
        QCOMPARE(s.transactions.rechercher(FiltreTransactions()).size(), 0);
        QCOMPARE(s.epargne.lister().size(), 0);
        QCOMPARE(s.recurrences.lister().size(), 0);
        QCOMPARE(objectifs.count(), 0); QCOMPARE(recurrences.count(), 0);
    }

    void date_future_refusee_avant_ecriture()
    {
        Services s;
        const QDate future = QDate::currentDate().addDays(1);
        QVERIFY(!s.demo.charger(PlanDemo::Profil::Equilibre, future, 0xA1, false).est_succes());
        QCOMPARE(s.comptes.lister().size(), 0);
        QCOMPARE(s.transactions.rechercher(FiltreTransactions()).size(), 0);
        QCOMPARE(s.epargne.lister().size(), 0);
        QCOMPARE(s.recurrences.lister().size(), 0);
    }

    void invalidite_refusee_sans_ecriture()
    {
        Services s;
        QVERIFY(!s.demo.charger(PlanDemo::Profil::Equilibre, QDate(), 1, false).est_succes());
        QCOMPARE(s.comptes.lister().size(), 0); QCOMPARE(s.categories.lister().size(), 9);
        Transaction invalide; invalide.montant = 0;
        QVERIFY(!s.transactions.ajouter(invalide).est_succes());
        QCOMPARE(s.transactions.rechercher(FiltreTransactions()).size(), 0);
    }
};
DECLARER_TEST(TestServiceDemo)
#include "test_service_demo.moc"
