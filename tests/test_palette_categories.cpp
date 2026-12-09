// ----------------------------------------------------------------------------
// test_palette_categories.cpp
// Rôle    : cas de test de la palette des catégories (BO-3, CO-1 à CO-4).
// Auteur  : Stane   Date : 08/12/2026
// Remarque: la palette est du noyau pur : aucun écran, aucun widget. Tout se vérifie donc
//           ici, sans QtWidgets, ce qui laisse la règle des couleurs dans tests.pro.
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QSet>

#include "core/modele/palette_categories.h"
#include "registre_tests.h"

class TestPaletteCategories : public QObject
{
    Q_OBJECT

private slots:
    // CO-1 : huit teintes, toutes distinctes et toutes valides.
    void la_palette_compte_huit_teintes_distinctes()
    {
        const QStringList palette = PaletteCategories::couleurs();
        QCOMPARE(palette.size(), 8);

        // QSet rempli par une boucle : le constructeur a iterateurs n'existe pas en Qt 5.15.
        QSet<QString> vues;
        for (const QString &couleur : palette) {
            QVERIFY2(PaletteCategories::est_valide(couleur), qPrintable(couleur));
            vues.insert(couleur);
        }
        QCOMPARE(vues.size(), 8);
    }

    // CO-2 : le format attendu, et lui seul.
    void seules_les_ecritures_au_format_rrggbb_sont_valides()
    {
        QVERIFY(PaletteCategories::est_valide(QStringLiteral("#ff9f0a")));
        QVERIFY(PaletteCategories::est_valide(QStringLiteral("#FF9F0A")));
        QVERIFY(PaletteCategories::est_valide(QStringLiteral("#000000")));
        QVERIFY(PaletteCategories::est_valide(QStringLiteral("#ffffff")));
    }

    // CO-2 : dix ecritures refusees, une par ligne de donnees (le nom du cas dit laquelle).
    void les_ecritures_mal_formees_sont_refusees_data()
    {
        QTest::addColumn<QString>("couleur");

        QTest::newRow("vide") << QString();
        QTest::newRow("sans diese") << QStringLiteral("ff9f0a");
        QTest::newRow("cinq chiffres") << QStringLiteral("#ff9f0");
        QTest::newRow("sept chiffres") << QStringLiteral("#ff9f0a1");
        QTest::newRow("lettre g") << QStringLiteral("#gg9f0a");
        QTest::newRow("nom de couleur") << QStringLiteral("orange");
        QTest::newRow("espace au milieu") << QStringLiteral("#ff9f 0a");
        QTest::newRow("retour a la ligne") << QStringLiteral("#ff9f0a\n");
        QTest::newRow("dieze double") << QStringLiteral("##ff9f0a");
        QTest::newRow("trois chiffres") << QStringLiteral("#fa0");
    }

    void les_ecritures_mal_formees_sont_refusees()
    {
        QFETCH(QString, couleur);
        QVERIFY(!PaletteCategories::est_valide(couleur));
    }

    // CO-5 : le vide n'est pas une faute de saisie, il veut dire « pas de couleur ».
    void le_vide_est_accepte_mais_n_est_pas_une_couleur()
    {
        QVERIFY(!PaletteCategories::est_valide(QString()));
        QVERIFY(PaletteCategories::est_acceptee(QString()));
        QVERIFY(PaletteCategories::est_acceptee(QStringLiteral(" #ff9f0a ")));
        QVERIFY(!PaletteCategories::est_acceptee(QStringLiteral("orange")));
    }

    // CO-5 : une couleur valide est enregistree en minuscules, une invalide ne se normalise pas.
    void la_normalisation_met_en_minuscules_et_refuse_le_reste()
    {
        QCOMPARE(PaletteCategories::normaliser(QStringLiteral("#FF9F0A")),
                 QStringLiteral("#ff9f0a"));
        QCOMPARE(PaletteCategories::normaliser(QStringLiteral("  #0A84FF  ")),
                 QStringLiteral("#0a84ff"));
        QCOMPARE(PaletteCategories::normaliser(QStringLiteral("orange")), QString());
        QCOMPARE(PaletteCategories::normaliser(QString()), QString());
    }

    // CO-3 : le defaut suit le rang, sans jamais sortir de la palette.
    void le_defaut_suit_le_rang_sans_deborder()
    {
        const QStringList palette = PaletteCategories::couleurs();
        QCOMPARE(PaletteCategories::pour_defaut(1), palette.at(0));
        QCOMPARE(PaletteCategories::pour_defaut(8), palette.at(7));
        // Au-dela de huit, la palette recommence : une neuvieme categorie n'est pas sans couleur.
        QCOMPARE(PaletteCategories::pour_defaut(9), palette.at(0));
        // Rang nul ou negatif : on reste dans la liste (le modulo de C++ serait negatif).
        QCOMPARE(PaletteCategories::pour_defaut(0), palette.last());
        QCOMPARE(PaletteCategories::pour_defaut(-2), palette.at(5));
    }

    // CO-6 : la premiere libre, insensible a la casse.
    void la_premiere_libre_ignore_la_casse()
    {
        const QStringList palette = PaletteCategories::couleurs();
        QCOMPARE(PaletteCategories::premiere_libre(QStringList()), palette.at(0));

        QStringList prises;
        prises << palette.at(0) << palette.at(1).toUpper();
        QCOMPARE(PaletteCategories::premiere_libre(prises), palette.at(2));

        // Une couleur vide n'occupe rien : elle ne doit pas etre comptee comme prise.
        QStringList avec_vide;
        avec_vide << QString() << palette.at(0);
        QCOMPARE(PaletteCategories::premiere_libre(avec_vide), palette.at(1));
    }

    // CO-6 : les huit prises, on rend la derniere plutot que rien (une categorie sans
    // pastille ferait croire le bonus en panne).
    void la_premiere_libre_se_replie_sur_la_derniere()
    {
        const QStringList palette = PaletteCategories::couleurs();
        QCOMPARE(PaletteCategories::premiere_libre(palette), palette.last());
    }

    // CO-4 : la teinte neutre de « Divers » ne fait pas partie de la palette, sinon elle
    // serait attribuee un jour a une categorie ordinaire.
    void le_neutre_est_hors_palette()
    {
        QVERIFY(PaletteCategories::est_valide(PaletteCategories::neutre()));
        QVERIFY(!PaletteCategories::couleurs().contains(PaletteCategories::neutre()));
    }

    // ------------------------------------------------------------------
    // Sprint 08 (BO-3) : la palette etendue a douze teintes, et sa lisibilite.
    // Quatre cas AJOUTES ; les huit assertions ci-dessus ne sont pas touchees --
    // couleurs() rend toujours les huit teintes des categories, dans le meme ordre.
    // ------------------------------------------------------------------

    // Les douze teintes sont les huit d'avant, plus quatre a la suite : aucune couleur
    // deja enregistree ne change de valeur, et aucun rang ne bouge (D4, D4-bis).
    void les_douze_teintes_commencent_par_les_huit()
    {
        const QStringList huit = PaletteCategories::couleurs();
        const QStringList quatre = PaletteCategories::couleurs_ajoutees();
        const QStringList douze = PaletteCategories::couleurs_etendues();

        QCOMPARE(quatre.size(), 4);
        QCOMPARE(douze.size(), 12);
        for (int i = 0; i < huit.size(); ++i) {
            QCOMPARE(douze.at(i), huit.at(i));
        }
        for (int i = 0; i < quatre.size(); ++i) {
            QCOMPARE(douze.at(huit.size() + i), quatre.at(i));
            QVERIFY(PaletteCategories::est_valide(quatre.at(i)));
        }
        // Douze teintes distinctes, et le neutre toujours dehors.
        QSet<QString> uniques;
        for (const QString &teinte : douze) {
            uniques.insert(teinte);
        }
        QCOMPARE(uniques.size(), 12);
        QVERIFY(!douze.contains(PaletteCategories::neutre()));
    }

    // Le contraste WCAG, verifie sur des valeurs connues : sans ce cas, une erreur de
    // formule passerait inapercue et tous les seuils seraient faux.
    void le_contraste_est_celui_de_wcag()
    {
        QVERIFY(qAbs(PaletteCategories::contraste(QStringLiteral("#000000"),
                                                  QStringLiteral("#ffffff")) - 21.0) < 0.01);
        QVERIFY(qAbs(PaletteCategories::contraste(QStringLiteral("#ffffff"),
                                                  QStringLiteral("#ffffff")) - 1.0) < 0.01);
        // Couleur illisible : 0, jamais un nombre invente.
        QCOMPARE(PaletteCategories::contraste(QStringLiteral("rouge"),
                                              QStringLiteral("#ffffff")), 0.0);
    }

    // Les douze teintes atteignent 3:1 sur les DEUX surfaces du produit, une fois peintes
    // par teinte_lisible(). Mesure du 13/12/2026 : #ffd60a donne 1,41:1 sur blanc et
    // #64d2ff 1,72:1 -- d'ou l'ajustement d'affichage, la valeur en base restant intacte.
    void les_douze_teintes_sont_lisibles_sur_les_deux_surfaces()
    {
        const QStringList surfaces = QStringList() << QStringLiteral("#ffffff")
                                                   << QStringLiteral("#191d25");
        for (const QString &surface : surfaces) {
            for (const QString &teinte : PaletteCategories::couleurs_etendues()) {
                const QString peinte = PaletteCategories::teinte_lisible(teinte, surface);
                QVERIFY2(PaletteCategories::contraste(peinte, surface) >= 3.0,
                         qPrintable(teinte + QStringLiteral(" sur ") + surface));
                // Une teinte deja suffisante n'est PAS modifiee : l'ajustement ne touche que
                // ce qui en a besoin, il ne repeint pas toute la palette.
                if (PaletteCategories::contraste(teinte, surface) >= 3.0) {
                    QCOMPARE(peinte, teinte);
                }
            }
        }
    }

    // Sur une couleur illisible, teinte_lisible() ne fabrique rien : elle rend ce qu'on lui
    // donne (vide), et le delegue peindra la teinte neutre.
    void la_teinte_lisible_ne_corrige_pas_une_couleur_invalide()
    {
        QCOMPARE(PaletteCategories::teinte_lisible(QStringLiteral("rouge"),
                                                   QStringLiteral("#ffffff")),
                 QString());
        QCOMPARE(PaletteCategories::teinte_lisible(QStringLiteral("#ff453a"),
                                                   QStringLiteral("pas une couleur")),
                 QStringLiteral("#ff453a"));
    }
};

DECLARER_TEST(TestPaletteCategories)
#include "test_palette_categories.moc"
