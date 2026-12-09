// ----------------------------------------------------------------------------
// test_plan_demo.cpp
// Rôle : implémentation et vérification du sprint S09.
// Module : S09   Auteur : équipe Ca$hfl00d
// ----------------------------------------------------------------------------
// S09 : contrat du plan déterministe, avant toute écriture en base.
#include <QtTest>
#include "core/services/plan_demo.h"
#include "registre_tests.h"

class TestPlanDemo : public QObject
{
    Q_OBJECT
private slots:
    void profils_et_totaux()
    {
        const PlanDemo::Profil profils[] = {PlanDemo::Profil::Equilibre,
            PlanDemo::Profil::Depensier, PlanDemo::Profil::Epargnant};
        const qint64 revenus[] = {250000, 180000, 400000};
        const qint64 depenses[] = {235000, 265000, 210000};
        for (int p = 0; p < 3; ++p) {
            const QDate date(2026, 12, 13);
            const PlanDemo::Jeu jeu = PlanDemo::creer(profils[p], date, PlanDemo::graine_par_defaut(profils[p]));
            QCOMPARE(jeu.operations.size(), 90);
            qint64 total_revenu[3] = {}, total_depense[3] = {};
            bool comptes[2] = {}, etiquettes[4] = {};
            for (const PlanDemo::Operation &op : jeu.operations) {
                QVERIFY(op.date.isValid());
                QVERIFY(op.date <= date);
                QVERIFY(op.montant > 0);
                QVERIFY(op.compte >= 0 && op.compte < 2);
                QVERIFY(op.etiquette >= 0 && op.etiquette < 4);
                comptes[op.compte] = true; etiquettes[op.etiquette] = true;
                const int mois = op.date.month() - 10;
                QVERIFY(mois >= 0 && mois < 3);
                if (op.type == TypeTransaction::revenu) {
                    total_revenu[mois] += op.montant;
                }
                else total_depense[mois] += op.montant;
            }
            QVERIFY(comptes[0] && comptes[1]);
            for (bool utilisee : etiquettes) {
                QVERIFY(utilisee);
            }
            for (int m = 0; m < 3; ++m) {
                QCOMPARE(total_revenu[m], revenus[p]);
                QCOMPARE(total_depense[m], depenses[p]);
            }
        }
    }
    void determinisme_et_graine()
    {
        const QDate date(2027, 1, 1);
        const PlanDemo::Jeu a = PlanDemo::creer(PlanDemo::Profil::Equilibre, date, 161);
        const PlanDemo::Jeu b = PlanDemo::creer(PlanDemo::Profil::Equilibre, date, 161);
        const PlanDemo::Jeu c = PlanDemo::creer(PlanDemo::Profil::Equilibre, date, 162);
        QCOMPARE(a.operations.size(), b.operations.size());
        bool different = false;
        for (int i = 0; i < a.operations.size(); ++i) {
            const PlanDemo::Operation &x = a.operations[i], &y = b.operations[i];
            QCOMPARE(x.compte, y.compte); QCOMPARE(x.categorie, y.categorie);
            QCOMPARE(int(x.type), int(y.type)); QCOMPARE(x.montant, y.montant);
            QCOMPARE(x.date, y.date); QCOMPARE(x.description, y.description);
            QCOMPARE(x.etiquette, y.etiquette);
            if (x.montant != c.operations[i].montant) {
                different = true;
            }
            QVERIFY(x.date <= date);
        }
        QVERIFY(different);
        QVERIFY(PlanDemo::creer(PlanDemo::Profil::Equilibre, QDate(), 1).operations.isEmpty());
        QVERIFY(PlanDemo::creer(static_cast<PlanDemo::Profil>(99), date, 1).operations.isEmpty());
    }
};
DECLARER_TEST(TestPlanDemo)
#include "test_plan_demo.moc"
