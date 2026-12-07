// ----------------------------------------------------------------------------
// test_resultat.cpp
// Rôle    : le type Resultat : succes, erreur, message, et le refus des etats incoherents.
// Module  : M1 (modele), RT-07
// Auteur  : Stane            Date : 26/11/2026
// ----------------------------------------------------------------------------
#include <QtTest>
#include "core/modele/resultat.h"
#include "registre_tests.h"

class TestResultat : public QObject
{
    Q_OBJECT

private slots:
    void ok_porte_l_identifiant_cree()
    {
        const Resultat resultat = Resultat::ok(42);
        QVERIFY(resultat.est_succes());
        QCOMPARE(resultat.id_cree(), qint64(42));
        QVERIFY(resultat.message().isEmpty());
    }

    void ok_sans_identifiant_vaut_zero()
    {
        const Resultat resultat = Resultat::ok();
        QVERIFY(resultat.est_succes());
        QCOMPARE(resultat.id_cree(), qint64(0));
    }

    void erreur_porte_le_message()
    {
        const Resultat resultat = Resultat::erreur(QStringLiteral("Nom déjà utilisé"));
        QVERIFY(!resultat.est_succes());
        QCOMPARE(resultat.message(), QStringLiteral("Nom déjà utilisé"));
        QCOMPARE(resultat.id_cree(), qint64(0));
    }
};

DECLARER_TEST(TestResultat)
#include "test_resultat.moc"
