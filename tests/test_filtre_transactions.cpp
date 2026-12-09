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

    // Sprint 08 (BO-3) : le critere etiquette (cas AJOUTE, les autres sont intacts).
    void etiquette_seule_n_est_pas_vide()
    {
        FiltreTransactions filtre;
        filtre.etiquette_id = 7;
        QVERIFY(!filtre.est_vide());
    }

    // Le retour a la valeur neutre rend le filtre vide : c'est ce qui fait que
    // « Reinitialiser » retrouve la liste complete, et que le compteur repasse a zero.
    void etiquette_neutre_laisse_le_filtre_vide()
    {
        FiltreTransactions filtre;
        filtre.etiquette_id = 7;
        QVERIFY(!filtre.est_vide());
        filtre.etiquette_id = 0;
        QVERIFY(filtre.est_vide());
    }

    // Le critere etiquette s'ajoute aux autres sans les remplacer : un filtre combine
    // etiquette + categorie + type n'est jamais « vide ».
    void etiquette_combinee_aux_autres_criteres()
    {
        FiltreTransactions filtre;
        filtre.etiquette_id = 3;
        filtre.categorie_id = 2;
        filtre.type = TypeFiltre::depense;
        QVERIFY(!filtre.est_vide());

        filtre.categorie_id = 0;
        filtre.type = TypeFiltre::tous;
        QVERIFY(!filtre.est_vide());   // l'etiquette suffit a elle seule
    }
};

DECLARER_TEST(TestFiltreTransactions)
#include "test_filtre_transactions.moc"
