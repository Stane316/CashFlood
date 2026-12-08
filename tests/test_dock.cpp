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
#include <QToolButton>

#include "ui/icones.h"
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
};

QTEST_MAIN(TestDock)

#include "test_dock.moc"
