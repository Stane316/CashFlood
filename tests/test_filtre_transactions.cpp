// ----------------------------------------------------------------------------
// test_filtre_transactions.cpp
// Rôle    : les criteres de recherche : chaque critere seul, puis tous ensemble.
// Module  : M6 (recherche et filtres)
// Auteur  : Stane            Date : 26/11/2026
// ----------------------------------------------------------------------------
#include <QtTest>
#include "core/modele/filtre_transactions.h"
#include "registre_tests.h"

class TestFiltreTransactions : public QObject
{
    Q_OBJECT

private slots:
    void filtre_neuf_est_vide()
    {
        QVERIFY(FiltreTransactions().est_vide());
    }

    void texte_seul_n_est_pas_vide()
    {
        FiltreTransactions filtre;
        filtre.texte = QStringLiteral("cafe");
        QVERIFY(!filtre.est_vide());
    }

    void texte_fait_d_espaces_est_vide()
    {
        FiltreTransactions filtre;
        filtre.texte = QStringLiteral("   ");
        QVERIFY(filtre.est_vide());
    }

    void compte_seul_n_est_pas_vide()
    {
        FiltreTransactions filtre;
        filtre.compte_id = 3;
        QVERIFY(!filtre.est_vide());
    }

    void categorie_seule_n_est_pas_vide()
    {
        FiltreTransactions filtre;
        filtre.categorie_id = 2;
        QVERIFY(!filtre.est_vide());
    }

    void type_seul_n_est_pas_vide()
    {
        FiltreTransactions filtre;
        filtre.type = TypeFiltre::depense;
        QVERIFY(!filtre.est_vide());
    }

    void date_min_seule_n_est_pas_vide()
    {
        FiltreTransactions filtre;
        filtre.date_min = QDate(2026, 11, 1);
        QVERIFY(!filtre.est_vide());
    }

    void date_max_seule_n_est_pas_vide()
    {
        FiltreTransactions filtre;
        filtre.date_max = QDate(2026, 11, 30);
        QVERIFY(!filtre.est_vide());
    }

    void montant_min_seul_n_est_pas_vide()
    {
        FiltreTransactions filtre;
        filtre.montant_min = 1000;
        QVERIFY(!filtre.est_vide());
    }

    void montant_max_seul_n_est_pas_vide()
    {
        FiltreTransactions filtre;
        filtre.montant_max = 5000;
        QVERIFY(!filtre.est_vide());
    }
};

DECLARER_TEST(TestFiltreTransactions)
#include "test_filtre_transactions.moc"
