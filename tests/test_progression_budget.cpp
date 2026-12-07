// ----------------------------------------------------------------------------
// test_progression_budget.cpp
// Rôle    : l'avancement d'un budget : pourcentage, reste, et les trois etats.
// Module  : M5 (budgets)
// Auteur  : Stane            Date : 26/11/2026
// ----------------------------------------------------------------------------
#include <QtTest>
#include "core/modele/progression_budget.h"
#include "registre_tests.h"

class TestProgressionBudget : public QObject
{
    Q_OBJECT

private:
    // Fabrique un suivi pour un plafond et une depense donnes. Ne contient aucun QCOMPARE :
    // un QCOMPARE dans une fonction auxiliaire ne ferait sortir que de cette fonction.
    static ProgressionBudget suivi(qint64 plafond, qint64 depense)
    {
        ProgressionBudget progression;
        progression.budget.plafond = plafond;
        progression.depense = depense;
        return progression;
    }

private slots:
    void reste_est_le_plafond_moins_la_depense()
    {
        QCOMPARE(suivi(50000, 12500).reste(), qint64(37500));
    }

    void reste_peut_etre_negatif()
    {
        QCOMPARE(suivi(50000, 55000).reste(), qint64(-5000));
    }

    void pourcentage_exemples_ronds()
    {
        QCOMPARE(suivi(50000, 12500).pourcentage(), 25);
        QCOMPARE(suivi(50000, 40000).pourcentage(), 80);
        QCOMPARE(suivi(50000, 55000).pourcentage(), 110);
        QCOMPARE(suivi(50000, 0).pourcentage(), 0);
    }

    void pourcentage_arrondit_au_plus_proche()
    {
        QCOMPARE(suivi(3, 1).pourcentage(), 33);
        QCOMPARE(suivi(3, 2).pourcentage(), 67);
    }

    void pourcentage_demi_arrondit_vers_le_haut()
    {
        QCOMPARE(suivi(200, 1).pourcentage(), 1);
    }

    void pourcentage_avec_plafond_nul_vaut_zero()
    {
        QCOMPARE(suivi(0, 100).pourcentage(), 0);
    }

    void depasse_seulement_au_dessus_du_plafond()
    {
        QVERIFY(!suivi(50000, 50000).est_depasse());
        QVERIFY(suivi(50000, 50001).est_depasse());
        QVERIFY(!suivi(50000, 49999).est_depasse());
    }
};

DECLARER_TEST(TestProgressionBudget)
#include "test_progression_budget.moc"
