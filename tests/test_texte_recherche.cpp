// ----------------------------------------------------------------------------
// test_texte_recherche.cpp
// Rôle    : vérifie l'outil de recherche par texte (M6, étape T1, EX-R1 / PQ-1).
// Module  : M6 (recherche)   Auteur : Stane   Date : 03/12/2026
// Remarque : aucun test n'ouvre de base ni de fenêtre : l'outil n'a aucune dépendance.
//           Les cas sont ceux de la fiche M6 (12), plus un qui vérifie que la recherche
//           ne s'est pas donné sa propre règle au lieu d'utiliser celle du projet (M6-2).
// ----------------------------------------------------------------------------
#include <QtTest>

#include "core/texte.h"
#include "core/texte_recherche.h"
#include "registre_tests.h"

class TestTexteRecherche : public QObject
{
    Q_OBJECT

private slots:
    void les_accents_francais_disparaissent()
    {
        QCOMPARE(normaliser_pour_recherche(QStringLiteral("Café")), QStringLiteral("cafe"));
        QCOMPARE(normaliser_pour_recherche(QStringLiteral("élève")), QStringLiteral("eleve"));
        QCOMPARE(normaliser_pour_recherche(QStringLiteral("à où ê î ô û ç ï ë")),
                 QStringLiteral("a ou e i o u c i e"));
    }

    void les_majuscules_accentuees_aussi()
    {
        QCOMPARE(normaliser_pour_recherche(QStringLiteral("ÉLECTRICITÉ")),
                 QStringLiteral("electricite"));
        QCOMPARE(normaliser_pour_recherche(QStringLiteral("ÇA")), QStringLiteral("ca"));
        QCOMPARE(normaliser_pour_recherche(QStringLiteral("ŒUVRE")), QStringLiteral("oeuvre"));
    }

    void la_casse_disparait()
    {
        QCOMPARE(normaliser_pour_recherche(QStringLiteral("FCFA Mobile MONEY")),
                 QStringLiteral("fcfa mobile money"));
    }

    void les_ligatures_sont_developpees()
    {
        QCOMPARE(normaliser_pour_recherche(QStringLiteral("cœur")), QStringLiteral("coeur"));
        QCOMPARE(normaliser_pour_recherche(QStringLiteral("Œuvre")), QStringLiteral("oeuvre"));
        QCOMPARE(normaliser_pour_recherche(QStringLiteral("æ")), QStringLiteral("ae"));
        QCOMPARE(normaliser_pour_recherche(QStringLiteral("Straße")), QStringLiteral("strasse"));
    }

    void la_forme_composee_et_la_forme_decomposee_donnent_le_meme_resultat()
    {
        // « é » d'un seul caractère (U+00E9) contre « e » suivi de l'accent combinant
        // (U+0301) : deux textes différents pour la machine, identiques pour l'œil.
        const QString compose = QStringLiteral("caf\u00e9");
        const QString decompose = QStringLiteral("cafe\u0301");
        QVERIFY(compose != decompose);
        QCOMPARE(normaliser_pour_recherche(compose), normaliser_pour_recherche(decompose));
        QCOMPARE(normaliser_pour_recherche(compose), QStringLiteral("cafe"));
    }

    void les_espaces_sont_simplifies()
    {
        // Tabulation, espaces multiples, espaces de début et de fin : tout devient un espace.
        QCOMPARE(normaliser_pour_recherche(QStringLiteral("  Taxi \t  moto  ")),
                 QStringLiteral("taxi moto"));
        // Espace insécable (U+00A0), celui que produit un copier-coller de montant.
        QCOMPARE(normaliser_pour_recherche(QStringLiteral("Taxi\u00a0moto")),
                 QStringLiteral("taxi moto"));
    }

    void les_chiffres_et_la_ponctuation_sont_conserves()
    {
        QCOMPARE(normaliser_pour_recherche(QStringLiteral("Facture n°12-B")),
                 QStringLiteral("facture n°12-b"));
        QCOMPARE(normaliser_pour_recherche(QStringLiteral("2026-11-03")),
                 QStringLiteral("2026-11-03"));
    }

    void les_lettres_non_latines_ne_sont_pas_touchees()
    {
        // Le retrait des accents ne vise que les marques combinantes : les autres alphabets
        // passent intacts (seule la casse est repliée, ce qui est la règle de Texte::).
        QCOMPARE(normaliser_pour_recherche(QStringLiteral("\u65e5\u672c")),
                 QStringLiteral("\u65e5\u672c"));
        QCOMPARE(normaliser_pour_recherche(QStringLiteral("\u0391\u0398\u0397\u039d\u0391")),
                 QStringLiteral("\u03b1\u03b8\u03b7\u03bd\u03b1"));
    }

    void un_texte_vide_reste_vide()
    {
        QVERIFY(normaliser_pour_recherche(QString()).isEmpty());
        QVERIFY(normaliser_pour_recherche(QStringLiteral("   ")).isEmpty());
        QVERIFY(normaliser_pour_recherche(QStringLiteral("\t \n ")).isEmpty());
    }

    void deux_ecritures_d_un_meme_mot_se_rencontrent()
    {
        // La propriété qui compte : on normalise LES DEUX CÔTÉS, donc les deux écritures
        // donnent la même forme comparable, dans les deux sens.
        QCOMPARE(normaliser_pour_recherche(QStringLiteral("CAFE")),
                 normaliser_pour_recherche(QStringLiteral("Café")));
        QCOMPARE(normaliser_pour_recherche(QStringLiteral("cafe")),
                 normaliser_pour_recherche(QStringLiteral("cAFÉ")));
    }

    void les_mots_sont_separes_normalises_et_sans_vide()
    {
        const QStringList mots =
            mots_de_recherche(QStringLiteral("  Café   du  MATIN "));
        QCOMPARE(mots, QStringList() << QStringLiteral("cafe") << QStringLiteral("du")
                                     << QStringLiteral("matin"));
    }

    void un_texte_d_espaces_ne_donne_aucun_mot()
    {
        QVERIFY(mots_de_recherche(QStringLiteral("    ")).isEmpty());
        QVERIFY(mots_de_recherche(QString()).isEmpty());
        QVERIFY(mots_de_recherche(QStringLiteral("\u00a0")).isEmpty());
    }

    // M6-2 du registre : la recherche ne doit PAS avoir sa propre règle de comparaison.
    // Ce test tombe le jour où quelqu'un réécrit une deuxième normalisation ici.
    void la_recherche_reutilise_la_regle_du_projet()
    {
        const QStringList echantillons = QStringList()
            << QStringLiteral("Café du matin") << QStringLiteral("ÉLECTRICITÉ")
            << QStringLiteral("  Cœur  ") << QStringLiteral("Straße")
            << QStringLiteral("Taxi\u00a0moto") << QString();

        for (const QString &texte : echantillons) {
            QCOMPARE(normaliser_pour_recherche(texte),
                     Texte::sans_casse_ni_accents(texte).simplified());
        }
    }
};

DECLARER_TEST(TestTexteRecherche)
#include "test_texte_recherche.moc"
