// S14 : charge fonctionnelle sur SQLite et découpage progressif sans bloquer la boucle Qt.
// Les temps sont diagnostiques, pas des seuils Windows : la machine de référence de recette
// est Windows 11 / Qt 5.12.12 et doit produire ses propres chiffres.
#include <QtTest>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QTemporaryDir>
#include <QTimer>

#include "bonus/import_csv/importateur_csv.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/services/service_categorie.h"
#include "core/services/service_compte.h"
#include "core/services/service_transaction.h"
#include "registre_tests.h"

class TestPerformanceImportS14 : public QObject
{
    Q_OBJECT
private:
    QTemporaryDir *dossier = nullptr;
    GestionnaireBase *base = nullptr;
    DepotCompte *depot_compte = nullptr;
    DepotCategorie *depot_categorie = nullptr;
    DepotTransaction *depot_transaction = nullptr;
    ServiceCompte *comptes = nullptr;
    ServiceCategorie *categories = nullptr;
    ServiceTransaction *transactions = nullptr;
    ImportCsv::ImportateurCsv *importateur = nullptr;
    int nombre_enregistrements() const
    {
        return depot_transaction->lister(FiltreTransactions()).size();
    }

    QByteArray creer_csv(int n) const
    {
        QByteArray csv("Date;Type;Catégorie;Compte;Montant;Description\r\n");
        for (int i = 0; i < n; ++i) {
            csv += "2026-11-30;Dépense;Divers;Wave;100;ligne-";
            csv += QByteArray::number(i);
            csv += "\r\n";
        }
        return csv;
    }

    Resultat inserer_progressivement(const ImportCsv::ApercuImport &apercu,
                                    int taille_etape, int *battements)
    {
        Resultat resultat = importateur->commencer_import(
            apercu, ImportCsv::PolitiqueDoublons::conserver);
        if (!resultat.est_succes()) return resultat;
        bool termine = false;
        QTimer travail;
        travail.setInterval(0);
        QTimer pulse;
        pulse.setInterval(1);
        QEventLoop boucle;
        QObject::connect(&travail, &QTimer::timeout, &boucle, [&]() {
            resultat = importateur->continuer_import(taille_etape, &termine);
            if (!resultat.est_succes() || termine) {
                travail.stop();
                boucle.quit();
            }
        });
        QObject::connect(&pulse, &QTimer::timeout, &boucle, [&]() { ++(*battements); });
        travail.start();
        pulse.start();
        boucle.exec();
        pulse.stop();
        return resultat;
    }

private slots:
    void init()
    {
        dossier = new QTemporaryDir;
        QVERIFY(dossier->isValid());
        base = new GestionnaireBase;
        QVERIFY(base->ouvrir(dossier->filePath(QStringLiteral("performance.db"))).est_succes());
        depot_compte = new DepotCompte(base);
        depot_categorie = new DepotCategorie(base);
        depot_transaction = new DepotTransaction(base);
        comptes = new ServiceCompte(depot_compte, depot_transaction, base);
        categories = new ServiceCategorie(depot_categorie, depot_transaction, base);
        transactions = new ServiceTransaction(depot_transaction, depot_compte,
                                              depot_categorie, nullptr, base);
        Compte compte;
        compte.nom = QStringLiteral("Wave");
        compte.ordre = 1;
        QVERIFY(depot_compte->inserer(compte) > 0);
        importateur = new ImportCsv::ImportateurCsv(transactions, comptes, categories);
    }

    void cleanup()
    {
        delete importateur;
        delete transactions;
        delete categories;
        delete comptes;
        delete depot_transaction;
        delete depot_categorie;
        delete depot_compte;
        delete base;
        delete dossier;
    }

    void import_5000_mesure_sur_base_jetable()
    {
        QElapsedTimer total;
        total.start();
        const QByteArray csv = creer_csv(5000);
        QElapsedTimer apercu_timer;
        apercu_timer.start();
        const ImportCsv::ApercuImport apercu = importateur->previsualiser(csv);
        const qint64 ms_apercu = apercu_timer.elapsed();
        QVERIFY2(apercu.erreur_fatale.isEmpty(), qPrintable(apercu.erreur_fatale));
        QCOMPARE(apercu.valides.size(), 5000);
        QVERIFY(apercu.rejets.isEmpty());
        QElapsedTimer import_timer;
        import_timer.start();
        const Resultat resultat = importateur->importer(
            apercu, ImportCsv::PolitiqueDoublons::conserver);
        const qint64 ms_import = import_timer.elapsed();
        QVERIFY2(resultat.est_succes(), qPrintable(resultat.message()));
        QCOMPARE(resultat.id_cree(), qint64(5000));
        QCOMPARE(nombre_enregistrements(), 5000);
        qInfo() << "S14_PERF_5000 Qt" << qVersion() << "rows=5000"
                << "preview_ms=" << ms_apercu << "write_ms=" << ms_import
                << "total_ms=" << total.elapsed();
    }

    void import_50000_mesure_et_boucle_evenements_active()
    {
        QElapsedTimer total;
        total.start();
        const QByteArray csv = creer_csv(50000);
        QElapsedTimer apercu_timer;
        apercu_timer.start();
        const ImportCsv::ApercuImport apercu = importateur->previsualiser(csv);
        const qint64 ms_apercu = apercu_timer.elapsed();
        QVERIFY2(apercu.erreur_fatale.isEmpty(), qPrintable(apercu.erreur_fatale));
        QCOMPARE(apercu.valides.size(), 50000);
        QVERIFY(apercu.rejets.isEmpty());
        QElapsedTimer import_timer;
        import_timer.start();
        int battements = 0;
        const Resultat resultat = inserer_progressivement(apercu, 500, &battements);
        const qint64 ms_import = import_timer.elapsed();
        QVERIFY2(resultat.est_succes(), qPrintable(resultat.message()));
        QCOMPARE(resultat.id_cree(), qint64(50000));
        QCOMPARE(nombre_enregistrements(), 50000);
        QVERIFY2(battements > 0, "La boucle Qt n'a pas été rendue à l'interface entre les étapes.");
        qInfo() << "S14_PERF_50000 Qt" << qVersion() << "rows=50000"
                << "preview_ms=" << ms_apercu << "write_progressive_ms=" << ms_import
                << "heartbeat_ticks=" << battements << "total_ms=" << total.elapsed();
    }
};

DECLARER_TEST(TestPerformanceImportS14)
#include "test_performance_import_s14.moc"
