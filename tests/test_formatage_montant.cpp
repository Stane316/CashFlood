// ----------------------------------------------------------------------------
// test_formatage_montant.cpp
// Rôle    : cas de test de formater_montant et lire_montant (M2, étape U0).
// Auteur  : Stane   Date : 01/12/2026
// Remarque: les cas de la fiche M2 (tableau « Cas de test de formater_montant et lire_montant »)
//           sont tous repris ici, augmentés des bornes du qint64 et de l'aller-retour.
// ----------------------------------------------------------------------------
#include <QtTest>

#include "core/formatage_montant.h"
#include "registre_tests.h"

namespace {
// Les deux espaces que le code doit distinguer.
const QChar INSECABLE(0x00A0);        // celui que nous produisons (RT-02)
const QChar FINE_INSECABLE(0x202F);   // celui de QLocale avec Qt 5.15
}

class TestFormatageMontant : public QObject
{
    Q_OBJECT

private slots:
    // ---------------------------------------------------------------- formater_montant

    void formater_les_cas_de_la_fiche()
    {
        QCOMPARE(formater_montant(0), QStringLiteral("0 FCFA"));
        QCOMPARE(formater_montant(999), QStringLiteral("999 FCFA"));
        QCOMPARE(formater_montant(1000), QStringLiteral("1") + INSECABLE + QStringLiteral("000 FCFA"));
        QCOMPARE(formater_montant(1234567),
                 QStringLiteral("1") + INSECABLE + QStringLiteral("234") + INSECABLE
                     + QStringLiteral("567 FCFA"));
        QCOMPARE(formater_montant(-1500),
                 QStringLiteral("-1") + INSECABLE + QStringLiteral("500 FCFA"));
    }

    void formater_un_montant_negatif_garde_le_signe_devant_le_premier_groupe()
    {
        QCOMPARE(formater_montant(-1), QStringLiteral("-1 FCFA"));
        QCOMPARE(formater_montant(-999), QStringLiteral("-999 FCFA"));
        QCOMPARE(formater_montant(-1234567),
                 QStringLiteral("-1") + INSECABLE + QStringLiteral("234") + INSECABLE
                     + QStringLiteral("567 FCFA"));
    }

    void le_separateur_est_l_espace_insecable_u00a0_et_jamais_celui_de_qlocale()
    {
        // La raison d'être de la fonction (RT-02) : le caractère ne doit pas dépendre de Qt.
        const QString texte = formater_montant(1234567);
        QVERIFY(texte.contains(INSECABLE));
        QVERIFY(!texte.contains(FINE_INSECABLE));
    }

    void formater_les_grandes_valeurs()
    {
        QCOMPARE(formater_montant(1000000000),
                 QStringLiteral("1") + INSECABLE + QStringLiteral("000") + INSECABLE
                     + QStringLiteral("000") + INSECABLE + QStringLiteral("000 FCFA"));
        QCOMPARE(formater_montant(100), QStringLiteral("100 FCFA"));     // exactement trois chiffres
        QCOMPARE(formater_montant(1000), QStringLiteral("1") + INSECABLE + QStringLiteral("000 FCFA"));
    }

    void le_plus_petit_entier_negatif_s_affiche_sans_deborder()
    {
        // -2^63 n'a pas de valeur absolue en qint64 : le piège classique du qAbs().
        const QString attendu = QStringLiteral("-9") + INSECABLE + QStringLiteral("223") + INSECABLE
            + QStringLiteral("372") + INSECABLE + QStringLiteral("036") + INSECABLE
            + QStringLiteral("854") + INSECABLE + QStringLiteral("775") + INSECABLE
            + QStringLiteral("808 FCFA");
        QCOMPARE(formater_montant(Q_INT64_C(-9223372036854775807) - 1), attendu);
    }

    void l_affichage_de_zero_ne_porte_pas_de_signe_moins()
    {
        QVERIFY(!formater_montant(0).startsWith(QLatin1Char('-')));
    }

    // ---------------------------------------------------------------- lire_montant

    void lire_les_cas_valides_de_la_fiche()
    {
        bool lisible = false;

        QCOMPARE(lire_montant(QStringLiteral("1 234 567"), &lisible), qint64(1234567));
        QVERIFY(lisible);

        QCOMPARE(lire_montant(QStringLiteral("-500"), &lisible), qint64(-500));
        QVERIFY(lisible);

        QCOMPARE(lire_montant(QStringLiteral(" 42 "), &lisible), qint64(42));
        QVERIFY(lisible);

        QCOMPARE(lire_montant(QStringLiteral("1 000 FCFA"), &lisible), qint64(1000));
        QVERIFY(lisible);

        QCOMPARE(lire_montant(QStringLiteral("0"), &lisible), qint64(0));
        QVERIFY(lisible);
    }

    void lire_accepte_les_deux_espaces_et_le_suffixe_en_minuscules()
    {
        bool lisible = false;
        // Espace insécable, celle que produit formater_montant.
        QCOMPARE(lire_montant(QStringLiteral("1") + INSECABLE + QStringLiteral("234"), &lisible),
                 qint64(1234));
        QVERIFY(lisible);
        // Espace fine insécable, celle que produit QLocale avec Qt 5.15 : un montant copié
        // depuis un autre affichage doit rester lisible.
        QCOMPARE(lire_montant(QStringLiteral("1") + FINE_INSECABLE + QStringLiteral("234"), &lisible),
                 qint64(1234));
        QVERIFY(lisible);
        // Suffixe saisi en minuscules.
        QCOMPARE(lire_montant(QStringLiteral("1 500 fcfa"), &lisible), qint64(1500));
        QVERIFY(lisible);
    }

    void lire_refuse_les_cas_invalides_de_la_fiche()
    {
        // Chaque refus doit être signalé par « lisible » faux ET par un retour à zéro : un
        // appelant qui oublie de tester « lisible » ne doit pas croire à un montant nul.
        const QStringList refuses = QStringList()
            << QStringLiteral("12,5") << QStringLiteral("12.5") << QString()
            << QStringLiteral("abc") << QStringLiteral("1e3") << QStringLiteral("--5")
            << QStringLiteral("5-") << QStringLiteral("99999999999999999999")
            << QStringLiteral("FCFA") << QStringLiteral("   ") << QStringLiteral("1 2a3");

        for (const QString &texte : refuses) {
            bool lisible = true;   // volontairement vrai : la fonction doit le remettre à faux
            QCOMPARE(lire_montant(texte, &lisible), qint64(0));
            QVERIFY2(!lisible, qPrintable(QStringLiteral("texte accepte a tort : « %1 »").arg(texte)));
        }
    }

    void lire_sans_indicateur_ne_plante_pas()
    {
        QCOMPARE(lire_montant(QStringLiteral("1 000")), qint64(1000));
        QCOMPARE(lire_montant(QStringLiteral("abc")), qint64(0));
    }

    // ---------------------------------------------------------------- aller-retour

    void tout_montant_formate_se_relit_a_l_identique()
    {
        const QVector<qint64> valeurs = QVector<qint64>()
            << 0 << 1 << -1 << 999 << 1000 << -1000 << 1234567 << -1500 << 45000
            << Q_INT64_C(9223372036854775807) << (Q_INT64_C(-9223372036854775807) - 1);

        for (qint64 valeur : valeurs) {
            bool lisible = false;
            const qint64 relu = lire_montant(formater_montant(valeur), &lisible);
            QVERIFY2(lisible, qPrintable(QStringLiteral("relire %1 : texte refuse").arg(valeur)));
            QVERIFY2(relu == valeur,
                     qPrintable(QStringLiteral("relire %1 : obtenu %2").arg(valeur).arg(relu)));
        }
    }
};

DECLARER_TEST(TestFormatageMontant)
#include "test_formatage_montant.moc"
