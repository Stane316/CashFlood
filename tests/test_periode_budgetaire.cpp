// ----------------------------------------------------------------------------
// test_periode_budgetaire.cpp
// Rôle    : les six exemples du tableau de la fiche M1, calcules a la main puis controles.
// Module  : M5 (budgets)
// Auteur  : Stane            Date : 26/11/2026
// ----------------------------------------------------------------------------
#include <QtTest>
#include "core/modele/periode_budgetaire.h"
#include "registre_tests.h"

// Les six exemples viennent du tableau de la fiche M1 (calcules a la main puis controles).
class TestPeriodeBudgetaire : public QObject
{
    Q_OBJECT

private slots:
    void jour_1_donne_le_mois_calendaire()
    {
        const PeriodeBudgetaire p = PeriodeBudgetaire::contenant(QDate(2026, 12, 10), 1);
        QCOMPARE(p.debut(), QDate(2026, 12, 1));
        QCOMPARE(p.fin(), QDate(2026, 12, 31));
    }

    void jour_25_avant_le_25_remonte_d_un_mois()
    {
        const PeriodeBudgetaire p = PeriodeBudgetaire::contenant(QDate(2026, 12, 10), 25);
        QCOMPARE(p.debut(), QDate(2026, 11, 25));
        QCOMPARE(p.fin(), QDate(2026, 12, 24));
    }

    void jour_25_le_25_ouvre_une_nouvelle_periode()
    {
        const PeriodeBudgetaire p = PeriodeBudgetaire::contenant(QDate(2026, 12, 25), 25);
        QCOMPARE(p.debut(), QDate(2026, 12, 25));
        QCOMPARE(p.fin(), QDate(2027, 1, 24));
    }

    void periode_a_cheval_sur_deux_annees()
    {
        const PeriodeBudgetaire p = PeriodeBudgetaire::contenant(QDate(2027, 1, 3), 25);
        QCOMPARE(p.debut(), QDate(2026, 12, 25));
        QCOMPARE(p.fin(), QDate(2027, 1, 24));
    }

    void fevrier_bissextile_finit_le_29()
    {
        const PeriodeBudgetaire p = PeriodeBudgetaire::contenant(QDate(2028, 2, 15), 1);
        QCOMPARE(p.debut(), QDate(2028, 2, 1));
        QCOMPARE(p.fin(), QDate(2028, 2, 29));
    }

    void jour_28_valeur_limite()
    {
        const PeriodeBudgetaire p = PeriodeBudgetaire::contenant(QDate(2027, 3, 1), 28);
        QCOMPARE(p.debut(), QDate(2027, 2, 28));
        QCOMPARE(p.fin(), QDate(2027, 3, 27));
    }

    void suivante_commence_le_lendemain_de_la_fin()
    {
        const PeriodeBudgetaire p = PeriodeBudgetaire::contenant(QDate(2026, 12, 10), 25);
        const PeriodeBudgetaire suivante = p.suivante();
        QCOMPARE(suivante.debut(), QDate(2026, 12, 25));
        QCOMPARE(suivante.fin(), QDate(2027, 1, 24));
    }

    void precedente_finit_la_veille_du_debut()
    {
        const PeriodeBudgetaire p = PeriodeBudgetaire::contenant(QDate(2026, 12, 10), 25);
        const PeriodeBudgetaire precedente = p.precedente();
        QCOMPARE(precedente.debut(), QDate(2026, 10, 25));
        QCOMPARE(precedente.fin(), QDate(2026, 11, 24));
    }

    void contient_inclut_les_deux_bornes()
    {
        const PeriodeBudgetaire p = PeriodeBudgetaire::contenant(QDate(2026, 12, 10), 25);
        QVERIFY(p.contient(QDate(2026, 11, 25)));
        QVERIFY(p.contient(QDate(2026, 12, 24)));
        QVERIFY(!p.contient(QDate(2026, 11, 24)));
        QVERIFY(!p.contient(QDate(2026, 12, 25)));
    }

    void jour_hors_plage_ramene_au_mois_calendaire()
    {
        const PeriodeBudgetaire zero = PeriodeBudgetaire::contenant(QDate(2026, 12, 10), 0);
        const PeriodeBudgetaire trente = PeriodeBudgetaire::contenant(QDate(2026, 12, 10), 30);
        QCOMPARE(zero.debut(), QDate(2026, 12, 1));
        QCOMPARE(trente.debut(), QDate(2026, 12, 1));
    }

    void date_invalide_donne_une_periode_invalide()
    {
        const PeriodeBudgetaire p = PeriodeBudgetaire::contenant(QDate(), 1);
        QVERIFY(!p.est_valide());
        QVERIFY(!p.contient(QDate(2026, 12, 10)));
    }
};

DECLARER_TEST(TestPeriodeBudgetaire)
#include "test_periode_budgetaire.moc"
