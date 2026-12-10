#include <QtTest>
#include "core/modele/recurrence.h"
#include "registre_tests.h"

class TestRecurrence : public QObject
{
    Q_OBJECT
private slots:
    void mensuelle_31_retourne_au_jour_ancre()
    {
        Recurrence r; r.periode = PeriodeRecurrence::Mensuelle; r.jour_du_mois = 31; r.date_debut = QDate(2026,1,1);
        QCOMPARE(CalculRecurrence::premiere_echeance(r), QDate(2026,1,31));
        QCOMPARE(CalculRecurrence::echeance_suivante(r,QDate(2026,1,31)), QDate(2026,2,28));
        QCOMPARE(CalculRecurrence::echeance_suivante(r,QDate(2026,2,28)), QDate(2026,3,31));
        QCOMPARE(CalculRecurrence::echeance_suivante(r,QDate(2026,3,31)), QDate(2026,4,30));
        QCOMPARE(CalculRecurrence::echeance_suivante(r,QDate(2026,4,30)), QDate(2026,5,31));
    }
    void fevrier_bissextile_et_debut_posterieur()
    {
        Recurrence r; r.periode=PeriodeRecurrence::Mensuelle; r.jour_du_mois=29; r.date_debut=QDate(2024,2,1);
        QCOMPARE(CalculRecurrence::premiere_echeance(r),QDate(2024,2,29));
        r.date_debut=QDate(2026,2,1); QCOMPARE(CalculRecurrence::premiere_echeance(r),QDate(2026,2,28));
        r.date_debut=QDate(2026,2,28); r.jour_du_mois=15; QCOMPARE(CalculRecurrence::premiere_echeance(r),QDate(2026,3,15));
    }
    void hebdomadaire_choisit_premier_jour_egal_ou_apres()
    {
        Recurrence r; r.periode=PeriodeRecurrence::Hebdomadaire; r.jour_de_semaine=5; r.date_debut=QDate(2026,11,30); // lundi
        QCOMPARE(CalculRecurrence::premiere_echeance(r),QDate(2026,12,4));
        QCOMPARE(CalculRecurrence::echeances_jusqua(r,QDate(2026,12,20),QDate(2026,12,3)).size(),3);
        QCOMPARE(CalculRecurrence::echeances_jusqua(r,QDate(2026,12,20),QDate(2026,12,11)).first(),QDate(2026,12,18));
    }
    void fin_inclusive_et_aucune_occurrence_hors_periode()
    {
        Recurrence r; r.periode=PeriodeRecurrence::Mensuelle; r.jour_du_mois=1; r.date_debut=QDate(2026,1,1); r.date_fin=QDate(2026,3,1);
        QCOMPARE(CalculRecurrence::echeances_jusqua(r,QDate(2026,3,1)).size(),3);
        QCOMPARE(CalculRecurrence::echeance_suivante(r,QDate(2026,3,1)),QDate(2026,4,1));
        QCOMPARE(CalculRecurrence::echeances_jusqua(r,QDate(2026,4,1)).size(),3);
    }
};

DECLARER_TEST(TestRecurrence)
#include "test_recurrence.moc"
