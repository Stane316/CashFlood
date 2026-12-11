// ----------------------------------------------------------------------------
// test_plan_demo.cpp — contrat pur et déterministe des fixtures de démonstration.
// ----------------------------------------------------------------------------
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
            PlanDemo::Profil::Depensier, PlanDemo::Profil::Epargnant,
            PlanDemo::Profil::EpargneIntensive};
        const qint64 revenus[] = {250000, 180000, 400000, 400000};
        const qint64 depenses[] = {235000, 265000, 210000, 80000};
        const qint64 cibles[] = {150000, 300000, 600000, 1200000};
        const qint64 versement_unitaire[] = {5000, 2000, 50000, 120000};
        const QDate date(2026, 12, 13);
        QDate debut_courant(date.year(), date.month(), 1);
        if (debut_courant > date) debut_courant = debut_courant.addMonths(-1);

        for (int p = 0; p < 4; ++p) {
            const PlanDemo::Jeu jeu = PlanDemo::creer(
                profils[p], date, PlanDemo::graine_par_defaut(profils[p]));
            QCOMPARE(jeu.operations.size(), 90);
            QCOMPARE(jeu.objectifs.size(), 1);
            QCOMPARE(jeu.recurrences.size(), 2);
            QCOMPARE(jeu.revenus_mensuels, revenus[p]);
            QCOMPARE(jeu.depenses_mensuelles, depenses[p]);

            bool comptes[2] = {}, etiquettes[4] = {};
            qint64 total_revenu[3] = {}, total_depense[3] = {};
            for (const PlanDemo::Operation &op : jeu.operations) {
                QVERIFY(op.date.isValid());
                QVERIFY(op.date <= date);
                QVERIFY(op.montant > 0);
                QVERIFY(op.compte >= 0 && op.compte < 2);
                QVERIFY(op.etiquette >= 0 && op.etiquette < 4);
                comptes[op.compte] = true;
                etiquettes[op.etiquette] = true;
                int periode = -1;
                for (int m = -2; m <= 0; ++m) {
                    const QDate debut = debut_courant.addMonths(m);
                    const QDate fin = m == 0 ? date : debut.addMonths(1).addDays(-1);
                    if (op.date >= debut && op.date <= fin) periode = m + 2;
                }
                QVERIFY(periode >= 0 && periode < 3);
                if (op.type == TypeTransaction::revenu) total_revenu[periode] += op.montant;
                else total_depense[periode] += op.montant;
            }
            QVERIFY(comptes[0] && comptes[1]);
            for (bool utilisee : etiquettes) QVERIFY(utilisee);
            for (int m = 0; m < 3; ++m) {
                QCOMPARE(total_revenu[m], revenus[p]);
                QCOMPARE(total_depense[m], depenses[p]);
            }

            const PlanDemo::Objectif &objectif = jeu.objectifs.first();
            QCOMPARE(objectif.montant_cible, cibles[p]);
            QCOMPARE(objectif.date_creation, date);
            QCOMPARE(objectif.versements.size(), 3);
            qint64 total_verse = 0;
            for (const PlanDemo::Versement &versement : objectif.versements) {
                QVERIFY(versement.montant > 0);
                QVERIFY(versement.date.isValid());
                QVERIFY(versement.date <= date);
                total_verse += versement.montant;
            }
            QCOMPARE(total_verse, versement_unitaire[p] * 3);
            QVERIFY(total_verse < objectif.montant_cible);

            const PlanDemo::ModeleRecurrence &revenu = jeu.recurrences.at(0);
            QCOMPARE(int(revenu.type), int(TypeTransaction::revenu));
            QCOMPARE(revenu.montant, revenus[p]);
            QCOMPARE(int(revenu.periode), int(PeriodeRecurrence::Mensuelle));
            QCOMPARE(revenu.categorie, 3);
            QVERIFY(revenu.date_debut > date);

            const PlanDemo::ModeleRecurrence &charge = jeu.recurrences.at(1);
            QCOMPARE(int(charge.type), int(TypeTransaction::depense));
            QVERIFY(charge.montant > 0);
            QCOMPARE(int(charge.periode), int(PeriodeRecurrence::Hebdomadaire));
            QCOMPARE(charge.date_debut, date.addDays(1));
            QCOMPARE(charge.jour_de_semaine, charge.date_debut.dayOfWeek());
        }
    }

    void determinisme_et_graine()
    {
        const QDate date(2027, 1, 1);
        const PlanDemo::Jeu a = PlanDemo::creer(PlanDemo::Profil::Equilibre, date, 161);
        const PlanDemo::Jeu b = PlanDemo::creer(PlanDemo::Profil::Equilibre, date, 161);
        const PlanDemo::Jeu c = PlanDemo::creer(PlanDemo::Profil::Equilibre, date, 162);
        QCOMPARE(a.operations.size(), b.operations.size());
        QCOMPARE(a.objectifs.first().versements.size(), b.objectifs.first().versements.size());
        QCOMPARE(a.recurrences.size(), b.recurrences.size());
        bool different = false;
        for (int i = 0; i < a.operations.size(); ++i) {
            const PlanDemo::Operation &x = a.operations[i], &y = b.operations[i];
            QCOMPARE(x.compte, y.compte);
            QCOMPARE(x.categorie, y.categorie);
            QCOMPARE(int(x.type), int(y.type));
            QCOMPARE(x.montant, y.montant);
            QCOMPARE(x.date, y.date);
            QCOMPARE(x.description, y.description);
            QCOMPARE(x.etiquette, y.etiquette);
            if (x.montant != c.operations[i].montant) different = true;
            QVERIFY(x.date <= date);
        }
        for (int i = 0; i < 3; ++i) {
            QCOMPARE(a.objectifs.first().versements[i].montant,
                     b.objectifs.first().versements[i].montant);
            QCOMPARE(a.objectifs.first().versements[i].date,
                     b.objectifs.first().versements[i].date);
        }
        QCOMPARE(a.recurrences.first().date_debut, b.recurrences.first().date_debut);
        QVERIFY(different);
        QVERIFY(PlanDemo::creer(PlanDemo::Profil::Equilibre, QDate(), 1).operations.isEmpty());
        QVERIFY(PlanDemo::creer(static_cast<PlanDemo::Profil>(99), date, 1).operations.isEmpty());
        QVERIFY(PlanDemo::creer(PlanDemo::Profil::Equilibre, date, 1, 0).operations.isEmpty());
    }
};
DECLARER_TEST(TestPlanDemo)
#include "test_plan_demo.moc"
