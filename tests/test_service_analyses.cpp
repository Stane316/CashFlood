// ----------------------------------------------------------------------------
// test_service_analyses.cpp
// Rôle : cas limites des calculs purs de S10, y compris le seuil de fiabilité.
// Module : S10 (N-4)   Auteur : équipe Ca$hfl00d
// ----------------------------------------------------------------------------
#include <QtTest>
#include <limits>
#include "core/services/service_analyses.h"
#include "registre_tests.h"

class TestServiceAnalyses : public QObject
{
    Q_OBJECT
    static Transaction depense(QDate date, qint64 montant, int categorie = 1)
    {
        Transaction t;
        t.date_operation = date; t.montant = montant; t.categorie_id = categorie;
        t.type = TypeTransaction::depense; return t;
    }
    static QList<Transaction> echantillon()
    {
        QList<Transaction> liste;
        for (int i = 0; i < 10; ++i) {
            liste.append(depense(QDate(2026,10,1).addDays(i * 2), 100));
        }
        return liste;
    }
private slots:
    void seuil_et_futur()
    {
        const QDate reference(2026,11,29);
        QList<Transaction> donnees = echantillon();
        QVERIFY(ServiceAnalyses::donnees_suffisantes(donnees, reference));
        donnees.removeLast();
        QVERIFY(!ServiceAnalyses::donnees_suffisantes(donnees, reference));
        donnees.append(depense(reference.addDays(1), 999));
        QVERIFY(!ServiceAnalyses::donnees_suffisantes(donnees, reference));
        donnees.clear();
        for (int i = 0; i < 10; ++i) {
            donnees.append(depense(QDate(2026,11,1).addDays(i), 100));
        }
        QVERIFY(!ServiceAnalyses::donnees_suffisantes(donnees, reference));
        QVERIFY(!ServiceAnalyses::comparer_mois(donnees, reference).disponible);
        QVERIFY(!ServiceAnalyses::jour_plus_depensier(donnees, reference).disponible);
        QVERIFY(!ServiceAnalyses::categorie_en_hausse(donnees, reference).disponible);
        QVERIFY(!ServiceAnalyses::projection_mensuelle(donnees, reference).disponible);
    }
    void comparaison_et_mois_precedent_vide()
    {
        QList<Transaction> donnees = echantillon();
        donnees.append(depense(QDate(2026,11,2), 1500));
        donnees.append(depense(QDate(2026,11,30), 999999));
        const auto r = ServiceAnalyses::comparer_mois(donnees, QDate(2026,11,29));
        QVERIFY(r.disponible); QCOMPARE(r.precedent, qint64(1000));
        QCOMPARE(r.actuel, qint64(1500)); QCOMPARE(r.difference, qint64(500));
        QCOMPARE(r.pourcentage, qint64(50));
        QVERIFY(!ServiceAnalyses::comparer_mois(donnees, QDate(2027,1,29)).disponible);
    }
    void comparaison_ne_compte_pas_la_fin_du_mois_precedent()
    {
        QList<Transaction> donnees = echantillon();
        donnees.append(depense(QDate(2026,10,30), 100000));
        donnees.append(depense(QDate(2026,11,2), 100));
        const auto r = ServiceAnalyses::comparer_mois(donnees, QDate(2026,11,2));
        QVERIFY(r.disponible);
        QCOMPARE(r.precedent, qint64(100));
        QCOMPARE(r.actuel, qint64(100));
        QCOMPARE(r.pourcentage, qint64(0));
    }
    void jour_et_egalite()
    {
        QList<Transaction> donnees = echantillon();
        donnees.append(depense(QDate(2026,11,7), 10000)); // samedi
        const auto jour = ServiceAnalyses::jour_plus_depensier(donnees, QDate(2026,11,29));
        QVERIFY(jour.disponible); QCOMPARE(jour.jour_semaine, 6);
        QVERIFY(jour.total >= 10000);
    }
    void categorie_hausse_et_categorie_unique()
    {
        QList<Transaction> donnees = echantillon();
        donnees.append(depense(QDate(2026,11,2), 1500));
        QVERIFY(!ServiceAnalyses::categorie_en_hausse(donnees, QDate(2026,11,29)).disponible);
        donnees.append(depense(QDate(2026,10,4), 200, 2));
        donnees.append(depense(QDate(2026,11,4), 300, 2));
        const auto c = ServiceAnalyses::categorie_en_hausse(donnees, QDate(2026,11,29));
        QVERIFY(c.disponible); QCOMPARE(c.id, 1);
        QCOMPARE(c.variation.difference, qint64(500)); QCOMPARE(c.variation.pourcentage, qint64(50));
    }
    void projection_29_fevrier_et_exclusion_future()
    {
        QList<Transaction> donnees;
        for (int i = 0; i < 10; ++i) {
            donnees.append(depense(QDate(2028,2,1).addDays(i * 2), 100));
        }
        donnees.append(depense(QDate(2028,3,1), 999999));
        const auto p = ServiceAnalyses::projection_mensuelle(donnees, QDate(2028,2,29));
        QVERIFY(p.disponible); QCOMPARE(p.jours_mois, 29);
        QCOMPARE(p.jours_ecoules, 29); QCOMPARE(p.montant, qint64(1000));
        const auto p2 = ServiceAnalyses::projection_mensuelle(donnees, QDate(2028,2,20));
        QVERIFY(p2.disponible); QCOMPARE(p2.montant, qint64(1450));
    }
    void debordement_ne_produit_pas_d_analyse_trompeuse()
    {
        QList<Transaction> donnees = echantillon();
        donnees.append(depense(QDate(2026,11,1), std::numeric_limits<qint64>::max()));
        donnees.append(depense(QDate(2026,11,1), 1));
        const QDate ref(2026,11,29);
        QVERIFY(!ServiceAnalyses::comparer_mois(donnees, ref).disponible);
        QVERIFY(!ServiceAnalyses::projection_mensuelle(donnees, ref).disponible);
        QVERIFY(!ServiceAnalyses::jour_plus_depensier(donnees, ref).disponible);
    }
    void quartiles_et_ex_aequo()
    {
        QList<DepenseJour> jours;
        for (int i = 1; i <= 4; ++i) {
            DepenseJour j; j.montant = i * 100; jours.append(j);
        }
        QCOMPARE(ServiceAnalyses::niveau(0, jours), 0);
        QCOMPARE(ServiceAnalyses::niveau(100, jours), 1);
        QCOMPARE(ServiceAnalyses::niveau(200, jours), 2);
        QCOMPARE(ServiceAnalyses::niveau(300, jours), 3);
        QCOMPARE(ServiceAnalyses::niveau(400, jours), 4);
        jours.clear();
        for (int i = 0; i < 4; ++i) { DepenseJour j; j.montant = 100; jours.append(j); }
        QCOMPARE(ServiceAnalyses::niveau(100, jours), 1);
    }
};
DECLARER_TEST(TestServiceAnalyses)
#include "test_service_analyses.moc"
