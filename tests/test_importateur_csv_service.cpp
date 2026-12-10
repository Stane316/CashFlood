// ----------------------------------------------------------------------------
// test_importateur_csv_service.cpp
// Tests métier de l'aperçu et de l'import atomique S14.
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QFile>
#include <QTemporaryDir>

#include "bonus/export_csv/export_csv.h"
#include "bonus/import_csv/importateur_csv.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/modele/categorie.h"
#include "core/services/service_categorie.h"
#include "core/services/service_compte.h"
#include "core/services/service_transaction.h"
#include "registre_tests.h"

class TestImportateurCsvService : public QObject
{
    Q_OBJECT
private:
    GestionnaireBase *base = nullptr;
    DepotCompte *depot_compte = nullptr;
    DepotCategorie *depot_categorie = nullptr;
    DepotTransaction *depot_transaction = nullptr;
    ServiceCompte *comptes = nullptr;
    ServiceCategorie *categories = nullptr;
    ServiceTransaction *transactions = nullptr;
    ImportCsv::ImportateurCsv *importateur = nullptr;
    int compte_id = 0;

    QByteArray ligne(const QByteArray &lignes) const
    {
        return QByteArray("Date;Type;Catégorie;Compte;Montant;Description\n") + lignes;
    }

    int nombre_transactions() const
    {
        return depot_transaction->lister(FiltreTransactions()).size();
    }

private slots:
    void init()
    {
        base = new GestionnaireBase;
        QVERIFY(base->ouvrir(QStringLiteral(":memory:")).est_succes());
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
        compte_id = depot_compte->inserer(compte);
        QVERIFY(compte_id > 0);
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
    }

    void apercu_ne_modifie_pas_la_base_et_resout_les_noms_sans_casse()
    {
        const ImportCsv::ApercuImport apercu = importateur->previsualiser(
            ligne("2026-11-30;Dépense;alimentation;WAVE;250;Pain"));
        QVERIFY(apercu.erreur_fatale.isEmpty());
        QCOMPARE(apercu.valides.size(), 1);
        QCOMPARE(apercu.rejets.size(), 0);
        QCOMPARE(nombre_transactions(), 0);
        QCOMPARE(apercu.valides.first().transaction.compte_id, compte_id);
    }

    void rejette_motifs_metier_et_garde_les_lignes_valides()
    {
        const ImportCsv::ApercuImport apercu = importateur->previsualiser(
            ligne("2026-02-30;Revenu;Divers;Wave;10;date\n"
                  "2026-11-30;Revenu;Divers;Wave;0;montant\n"
                  "2026-11-30;Revenu;Divers;Absent;10;compte\n"
                  "2026-11-30;Revenu;Divers;Wave;10;valide"));
        QVERIFY(apercu.erreur_fatale.isEmpty());
        QCOMPARE(apercu.valides.size(), 1);
        QCOMPARE(apercu.rejets.size(), 3);
        QCOMPARE(nombre_transactions(), 0);
    }

    void import_confirme_commet_les_valides_en_lot()
    {
        const ImportCsv::ApercuImport apercu = importateur->previsualiser(
            ligne("2026-11-30;Dépense;Alimentation;Wave;250;Pain\n"
                  "2026-11-29;Revenu;Divers;Wave;500;Salaire"));
        QCOMPARE(apercu.valides.size(), 2);
        QSignalSpy spy(transactions, &ServiceTransaction::transactions_modifiees);
        const Resultat resultat = importateur->importer(
            apercu, ImportCsv::PolitiqueDoublons::conserver);
        QVERIFY(resultat.est_succes());
        QCOMPARE(resultat.id_cree(), qint64(2));
        QCOMPARE(nombre_transactions(), 2);
        QCOMPARE(spy.count(), 1);
    }

    void correspondance_doublon_est_signalee_et_peut_etre_ignoree()
    {
        Transaction existante;
        existante.compte_id = compte_id;
        existante.categorie_id = 1;
        existante.type = TypeTransaction::depense;
        existante.montant = 250;
        existante.date_operation = QDate(2026, 11, 30);
        existante.description = QStringLiteral("Pain");
        QVERIFY(transactions->ajouter(existante).est_succes());

        const ImportCsv::ApercuImport apercu = importateur->previsualiser(
            ligne("2026-11-30;Dépense;Alimentation;Wave;250;Pain"));
        QCOMPARE(apercu.valides.size(), 1);
        QCOMPARE(apercu.doublons_potentiels, 1);
        const Resultat resultat = importateur->importer(
            apercu, ImportCsv::PolitiqueDoublons::ignorer_correspondances_exactes);
        QVERIFY(resultat.est_succes());
        QCOMPARE(resultat.id_cree(), qint64(0));
        QCOMPARE(nombre_transactions(), 1);
    }

    void export_cashflood_se_reimporte_avec_les_six_champs()
    {
        Transaction originale;
        originale.compte_id = compte_id;
        int categorie_id = 0;
        for (const Categorie &categorie : categories->lister()) {
            if (categorie.nom == QStringLiteral("Alimentation")) categorie_id = categorie.id;
        }
        QVERIFY(categorie_id > 0);
        originale.categorie_id = categorie_id;
        originale.type = TypeTransaction::depense;
        originale.montant = 12345;
        originale.date_operation = QDate(2026, 11, 30);
        originale.description = QString::fromUtf8("Pain; \"bio\"\nmatin");
        QVERIFY(transactions->ajouter(originale).est_succes());
        const QList<Transaction> exportees = depot_transaction->lister(FiltreTransactions());
        QCOMPARE(exportees.size(), 1);

        QTemporaryDir temporaire;
        QVERIFY(temporaire.isValid());
        const QString chemin = temporaire.filePath(QStringLiteral("aller-retour.csv"));
        QHash<int, QString> noms_comptes;
        noms_comptes.insert(compte_id, QStringLiteral("Wave"));
        QHash<int, QString> noms_categories;
        noms_categories.insert(categorie_id, QStringLiteral("Alimentation"));
        QVERIFY(ExportCsv::ecrire(exportees, chemin, noms_comptes, noms_categories).est_succes());

        QFile fichier(chemin);
        QVERIFY(fichier.open(QIODevice::ReadOnly));
        const ImportCsv::ApercuImport apercu = importateur->previsualiser(fichier.readAll());
        QVERIFY(apercu.erreur_fatale.isEmpty());
        QCOMPARE(apercu.valides.size(), 1);
        const Transaction &importee = apercu.valides.first().transaction;
        QCOMPARE(importee.date_operation, originale.date_operation);
        QCOMPARE(importee.type, originale.type);
        QCOMPARE(importee.categorie_id, originale.categorie_id);
        QCOMPARE(importee.compte_id, originale.compte_id);
        QCOMPARE(importee.montant, originale.montant);
        QCOMPARE(importee.description, originale.description);
    }

    void mauvaise_entete_est_fatale_avant_ecriture()
    {
        const ImportCsv::ApercuImport apercu = importateur->previsualiser(
            QByteArray("date,type,category,account,amount,description\n"));
        QVERIFY(!apercu.erreur_fatale.isEmpty());
        QVERIFY(!importateur->importer(apercu, ImportCsv::PolitiqueDoublons::conserver).est_succes());
        QCOMPARE(nombre_transactions(), 0);
    }
};

DECLARER_TEST(TestImportateurCsvService)
#include "test_importateur_csv_service.moc"
