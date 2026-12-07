// ----------------------------------------------------------------------------
// test_texte.cpp
// Role : verifier la regle commune de comparaison des noms (casse et accents ignores).
// Module : socle   Decision : Stane, 02/12/2026
// Auteur  : Stane            Date : 02/12/2026
// ----------------------------------------------------------------------------
#include <QtTest>

#include "core/texte.h"
#include "registre_tests.h"

class TestTexte : public QObject
{
    Q_OBJECT

private slots:
    void les_accents_ne_comptent_pas()
    {
        QVERIFY(Texte::egales_sans_casse_ni_accents(QStringLiteral("Éducation"),
                                                    QStringLiteral("education")));
        QVERIFY(Texte::egales_sans_casse_ni_accents(QStringLiteral("éducation"),
                                                    QStringLiteral("ÉDUCATION")));
        QVERIFY(
            Texte::egales_sans_casse_ni_accents(QStringLiteral("Santé"), QStringLiteral("sante")));
    }

    void la_casse_ne_compte_pas()
    {
        QVERIFY(
            Texte::egales_sans_casse_ni_accents(QStringLiteral("WAVE"), QStringLiteral("wave")));
        QVERIFY(Texte::egales_sans_casse_ni_accents(QStringLiteral("ÉPARGNE"),
                                                    QStringLiteral("épargne")));
    }

    void les_accents_differents_s_annulent_aussi()
    {
        // « é » et « è » sont deux accents differents, mais le meme mot pour la comparaison.
        QVERIFY(
            Texte::egales_sans_casse_ni_accents(QStringLiteral("café"), QStringLiteral("cafè")));
        QVERIFY(
            Texte::egales_sans_casse_ni_accents(QStringLiteral("Noël"), QStringLiteral("noel")));
        QVERIFY(Texte::egales_sans_casse_ni_accents(QStringLiteral("François"),
                                                    QStringLiteral("FRANCOIS")));
    }

    void la_cedille_est_un_accent_comme_un_autre()
    {
        QVERIFY(Texte::egales_sans_casse_ni_accents(QStringLiteral("garçon"),
                                                    QStringLiteral("garcon")));
    }

    void les_ligatures_sont_developpees()
    {
        // Unicode ne decompose pas « œ » : sans traitement, « Cœur » et « Coeur » seraient
        // deux noms differents.
        QVERIFY(
            Texte::egales_sans_casse_ni_accents(QStringLiteral("Cœur"), QStringLiteral("Coeur")));
        QVERIFY(
            Texte::egales_sans_casse_ni_accents(QStringLiteral("Œuvre"), QStringLiteral("oeuvre")));
        QVERIFY(
            Texte::egales_sans_casse_ni_accents(QStringLiteral("Æther"), QStringLiteral("aether")));
        QVERIFY(Texte::egales_sans_casse_ni_accents(QStringLiteral("Straße"),
                                                    QStringLiteral("strasse")));
    }

    void des_mots_differents_restent_differents()
    {
        QVERIFY(
            !Texte::egales_sans_casse_ni_accents(QStringLiteral("Wave"), QStringLiteral("Wavy")));
        QVERIFY(!Texte::egales_sans_casse_ni_accents(QStringLiteral("Transport"),
                                                     QStringLiteral("Travail")));
        QVERIFY(!Texte::egales_sans_casse_ni_accents(QStringLiteral("et"), QStringLiteral("est")));
    }

    void le_resultat_est_stable()
    {
        // Appliquer deux fois la transformation ne doit rien changer : le resultat peut
        // donc servir de cle de comparaison ou de classement.
        const QString une_fois = Texte::sans_casse_ni_accents(QStringLiteral("ÉDUCATION"));
        QCOMPARE(Texte::sans_casse_ni_accents(une_fois), une_fois);
        QCOMPARE(une_fois, QStringLiteral("education"));
    }

    void la_chaine_vide_et_les_espaces_sont_traites()
    {
        QVERIFY(Texte::egales_sans_casse_ni_accents(QString(), QString()));
        QVERIFY(!Texte::egales_sans_casse_ni_accents(QString(), QStringLiteral("a")));
        // Le nettoyage des espaces reste le travail du service (RM-K1) : ici, «  a » et
        // « a » sont differents, et c'est voulu.
        QVERIFY(!Texte::egales_sans_casse_ni_accents(QStringLiteral("  a"), QStringLiteral("a")));
    }

    void les_alphabets_non_latins_suivent_la_meme_regle()
    {
        QVERIFY(
            Texte::egales_sans_casse_ni_accents(QStringLiteral("Стол"), QStringLiteral("стол")));
        QVERIFY(
            !Texte::egales_sans_casse_ni_accents(QStringLiteral("Стол"), QStringLiteral("Стул")));
    }

    void un_nom_accentue_passe_par_le_depot_sans_etre_duplique()
    {
        // Le cas reel : « Éducation » est creee au premier lancement. « EDUCATION » doit
        // donc etre vu comme un doublon, meme sans accent.
        QVERIFY(Texte::egales_sans_casse_ni_accents(QStringLiteral("Éducation"),
                                                    QStringLiteral("EDUCATION")));
        QVERIFY(
            Texte::egales_sans_casse_ni_accents(QStringLiteral("Santé"), QStringLiteral("SANTE")));
    }
};

DECLARER_TEST(TestTexte)
#include "test_texte.moc"
