// ----------------------------------------------------------------------------
// test_dock.cpp
// Rôle    : le comportement de survol du dock — l'étiquette doit apparaître DÈS LE SURVOL,
//           pas au clic (demande de Stane du 07/12/2026, corrigée le même jour).
// Module  : M8-U (design I)   Auteur : Stane   Date : 07/12/2026
// Exigences : EX-R2 (l'utilisateur sait où il va) ; critère 6 du chantier (clavier et souris) ;
//             recette S8a-v3, étapes V-05 et V-06.
//
// Ce que ces cas vérifient, et pourquoi ils existent :
//   L'étiquette du dock était une petite fenêtre (Qt::ToolTip) posée au-dessus du panneau. Sur
//   le poste de Stane, elle ne s'affichait qu'après un clic : la fenêtre restait derrière la
//   fenêtre principale. Aucun banc ne pouvait le voir, parce que le banc se contentait
//   d'appeler `survoler()` — c'est-à-dire la méthode, pas l'événement.
//   Depuis, l'étiquette est PEINTE dans le dock et ces tests envoient un VRAI QEvent::Enter à
//   la zone de la tuile : le chemin que prend la souris de l'utilisateur, pas un raccourci.
// ----------------------------------------------------------------------------
#include <QtTest>

#include <QEvent>
#include <QImage>
#include <QSignalSpy>
#include <QToolButton>
#include <QVector>

#include "ui/icones.h"
#include "ui/palette.h"
#include "ui/theme.h"
#include "ui/widgets/barre_navigation.h"
#include "ui/widgets/dock.h"

class TestDock : public QObject
{
    Q_OBJECT

private:
    // Les cinq destinations de l'application, avec leurs vrais libellés.
    void monter(BarreNavigation &barre)
    {
        barre.ajouter_destination(QStringLiteral("Comptes"), 0, Icones::Nom::Comptes);
        barre.ajouter_destination(QStringLiteral("Transactions"), 1, Icones::Nom::Transactions);
        barre.ajouter_destination(QStringLiteral("Budgets"), 2, Icones::Nom::Budgets);
        barre.ajouter_destination(QStringLiteral("Catégories"), 3, Icones::Nom::Categories);
        barre.set_page_courante(0);
    }

    static QList<QToolButton *> zones(BarreNavigation &barre)
    {
        return barre.dock()->findChildren<QToolButton *>();
    }

    // Le geste réel : ce que Qt envoie quand le pointeur entre dans une tuile.
    static void entrer(QToolButton *zone)
    {
        QEvent entree(QEvent::Enter);
        QCoreApplication::sendEvent(zone, &entree);
        QTest::qWait(20);
    }

    static void sortir(DockNavigation *dock)
    {
        QEvent sortie(QEvent::Leave);
        QCoreApplication::sendEvent(dock, &sortie);
        QTest::qWait(20);
    }

private slots:
    void la_barre_construit_une_zone_par_destination()
    {
        BarreNavigation barre;
        monter(barre);

        QCOMPARE(zones(barre).size(), 4);
        QCOMPARE(barre.nombre_destinations(), 4);
    }

    // LE cas de la demande : survoler suffit, sans cliquer.
    void l_etiquette_apparait_des_le_survol()
    {
        BarreNavigation barre;
        monter(barre);
        const QList<QToolButton *> cases = zones(barre);

        QVERIFY2(!barre.dock()->etiquette_visible(), "aucune etiquette avant le survol");

        entrer(cases.at(2));
        QVERIFY2(barre.dock()->etiquette_visible(), "l'etiquette doit apparaitre au SURVOL");
        QCOMPARE(barre.dock()->etiquette_texte(), QStringLiteral("Budgets"));
    }

    void l_etiquette_suit_le_survol_d_une_tuile_a_l_autre()
    {
        BarreNavigation barre;
        monter(barre);
        const QList<QToolButton *> cases = zones(barre);

        entrer(cases.at(1));
        QCOMPARE(barre.dock()->etiquette_texte(), QStringLiteral("Transactions"));

        entrer(cases.at(3));
        QVERIFY2(barre.dock()->etiquette_texte() == QStringLiteral("Catégories"),
                 "c'est le nom de la tuile survolee, pas celui de la precedente");
    }

    void le_survol_passe_avant_l_epingle_du_clic()
    {
        BarreNavigation barre;
        monter(barre);
        const QList<QToolButton *> cases = zones(barre);

        cases.at(2)->click();   // epingle « Budgets »
        QTest::qWait(20);
        QCOMPARE(barre.dock()->etiquette_texte(), QStringLiteral("Budgets"));

        entrer(cases.at(0));    // puis on survole « Comptes »
        QVERIFY2(barre.dock()->etiquette_texte() == QStringLiteral("Comptes"),
                 "le survol gagne : on lit la tuile sous le pointeur");
    }

    void le_clic_epingle_l_etiquette_puis_l_efface()
    {
        BarreNavigation barre;
        monter(barre);
        const QList<QToolButton *> cases = zones(barre);

        cases.at(2)->click();
        sortir(barre.dock());   // le pointeur s'en va
        QVERIFY2(barre.dock()->etiquette_visible(), "un clic laisse le nom lisible un instant");

        QTest::qWait(1800);     // l'epingle dure 1,6 s
        QVERIFY2(!barre.dock()->etiquette_visible(), "puis l'etiquette s'efface");
    }

    // La pastille est peinte dans le dock : sa place doit être réservée, sinon elle serait
    // rognée par le haut du widget dès qu'une tuile monte.
    void la_reserve_de_hauteur_contient_l_etiquette()
    {
        BarreNavigation barre;
        monter(barre);
        DockNavigation *dock = barre.dock();

        const double reserve = dock->hauteur_totale() - BarreNavigationMesures::MARGE_BAS_PX
                               - BarreNavigationMesures::PANNEAU_PX;
        const QFont police = dock->font();
        Q_UNUSED(police);

        // 36 px : la pastille (15 px de police + 8 px de marge) et son ecart de 6 px.
        QVERIFY2(reserve >= 34.0,
                 qPrintable(QStringLiteral("reserve de %1 px, il en faut 34").arg(reserve)));
    }
    // --- LE defaut du 09/12 : le dock devenait muet apres un rafraichissement de pastille ---
    // Une pastille change (une operation est enregistree, un budget est modifie) -> la barre
    // reconstruit ses tuiles -> les nouvelles zones de clic naissaient CACHEES, parce qu'un
    // enfant cree sur un parent deja visible ne s'affiche pas tout seul. Une zone cachee ne
    // recoit aucun evenement souris : plus aucune destination n'etait cliquable.
    // Ce cas mesure les deux choses qui comptent : les zones sont visibles, et elles cliquent.
    void les_zones_restent_visibles_et_cliquables_apres_une_pastille()
    {
        BarreNavigation barre;
        monter(barre);
        // La plateforme « offscreen » n'expose pas toujours la fenetre : on se contente de
        // la montrer et de laisser tourner la boucle d'evenements, ce qui suffit a rendre
        // les enfants visibles — c'est exactement la condition que le defaut mettait en jeu.
        barre.resize(520, 120);
        barre.show();
        QTest::qWait(60);

        QList<QToolButton *> avant = zones(barre);
        QCOMPARE(avant.size(), 4);
        for (QToolButton *zone : avant) {
            QVERIFY(zone->isVisible());
        }

        // Le geste reel : une pastille apparait sur « Budgets » (page 2).
        QSignalSpy demande(&barre, &BarreNavigation::destination_demandee);
        barre.set_pastille(2, QStringLiteral("3"));
        QTest::qWait(20);

        // La barre a reconstruit ses tuiles : on reprend les zones TELLES QU'ELLES SONT.
        QList<QToolButton *> apres = zones(barre);
        QCOMPARE(apres.size(), 4);
        for (QToolButton *zone : apres) {
            QVERIFY2(zone->isVisible(), "une zone reconstruite doit etre visible, sinon le dock est muet");
        }

        // Et le clic passe vraiment : c'est lui qui change de page dans l'application.
        apres.at(1)->click();
        QCOMPARE(demande.count(), 1);
        QCOMPARE(demande.at(0).at(0).toInt(), static_cast<int>(1));
    }

    // Deuxieme clause du meme defaut : une pastille identique ne doit pas reconstruire les
    // tuiles. Reconstruire detruit le survol, le focus et l'animation pour rien.
    void une_pastille_inchangee_ne_reconstruit_rien()
    {
        BarreNavigation barre;
        monter(barre);
        // La plateforme « offscreen » n'expose pas toujours la fenetre : on se contente de
        // la montrer et de laisser tourner la boucle d'evenements, ce qui suffit a rendre
        // les enfants visibles — c'est exactement la condition que le defaut mettait en jeu.
        barre.resize(520, 120);
        barre.show();
        QTest::qWait(60);

        barre.set_pastille(2, QStringLiteral("3"));
        QTest::qWait(20);
        QToolButton *temoin = zones(barre).at(2);

        barre.set_pastille(2, QStringLiteral("3"));   // meme texte : rien ne change
        QTest::qWait(20);
        QCOMPARE(zones(barre).at(2), temoin);         // la meme zone, pas une jumelle


        barre.set_pastille(2, QStringLiteral("4"));   // la, ca change : reconstruction
        QTest::qWait(20);
        QVERIFY(zones(barre).at(2) != temoin);
    }

    // --- LE defaut du 10/12 : deux sections lumineuses dans le dock, en theme sombre ---
    // Le dessin additionnait deux sources : un champ `actif` pose dans l'element et FIGE a la
    // construction de la barre, et l'index actif mis a jour a chaque changement de page.
    // Sequence qui le revelait, et que ce cas rejoue :
    //   1. on ouvre la page 0 (Tableau de bord) -> son element recoit actif = vrai ;
    //   2. on change de theme -> la barre reconstruit ses elements avec cet instantane,
    //      donc l'element 0 repart avec actif = vrai ;
    //   3. on va sur la page 2 -> l'index actif passe a 2, mais l'element 0 reste allume.
    // Ce qui se voyait : deux tuiles accentuees, l'une pour la page ouverte, l'autre pour
    // celle qu'on venait de quitter.
    void un_seul_element_reste_allume_apres_un_changement_de_theme()
    {
        BarreNavigation barre;
        monter(barre);                       // page courante : 0
        barre.set_page_courante(0);

        barre.rafraichir_theme();            // etape 2 : reconstruction sur changement de theme
        barre.set_page_courante(2);          // etape 3 : on ouvre « Budgets »

        QCOMPARE(barre.dock()->element_marque(0), false);
        QCOMPARE(barre.dock()->element_marque(2), true);

        int allumes = 0;
        for (int i = 0; i < barre.dock()->nombre_elements(); ++i) {
            if (barre.dock()->element_marque(i)) {
                ++allumes;
            }
        }
        QCOMPARE(allumes, 1);
    }

    // Deuxieme clause, sur l'image : c'est bien UNE zone accentuee qu'on voit, pas deux.
    // Le cas precedent interroge l'etat ; celui-ci regarde la peinture — le seul juge.
    void une_seule_zone_accentuee_se_voit_dans_la_peinture()
    {
        BarreNavigation barre;
        monter(barre);
        barre.set_page_courante(0);
        barre.rafraichir_theme();
        barre.set_page_courante(2);

        barre.resize(560, 130);
        barre.show();
        QTest::qWait(80);

        DockNavigation *dock = barre.dock();
        const QImage vue = dock->grab().toImage().convertToFormat(QImage::Format_ARGB32);
        const QColor accent(Theme::accent());

        // On compte les COLONNES qui contiennent la teinte d'accent, puis on regroupe les
        // colonnes contigues : une tuile accentuee = une zone. Deux tuiles = deux zones.
        QVector<int> colonnes(vue.width(), 0);
        for (int y = 0; y < vue.height(); ++y) {
            for (int x = 0; x < vue.width(); ++x) {
                const QColor c = QColor::fromRgba(vue.pixel(x, y));
                if (qAbs(c.red() - accent.red()) <= 40 && qAbs(c.green() - accent.green()) <= 40
                    && qAbs(c.blue() - accent.blue()) <= 40) {
                    ++colonnes[x];
                }
            }
        }

        int zones = 0;
        bool dedans = false;
        for (int x = 0; x < colonnes.size(); ++x) {
            const bool plein = (colonnes.at(x) > 0);
            if (plein && !dedans) {
                ++zones;
            }
            dedans = plein;
        }
        QVERIFY2(zones == 1,
                 qPrintable(QStringLiteral("%1 zone(s) accentuee(s) au lieu d'une seule")
                                .arg(zones)));
    }
};

QTEST_MAIN(TestDock)

#include "test_dock.moc"
