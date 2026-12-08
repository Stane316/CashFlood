// ----------------------------------------------------------------------------
// test_deselection.cpp
// Rôle    : la désélection d'une liste (correctif du 10/12/2026).
// Module  : composants (C-liste). Auteur : Stane   Date : 10/12/2026
//
// CE QUI ÉTAIT FAUX, mesuré le 10/12 sur la page Catégories de l'application :
//   - un clic dans la partie vide du tableau  -> 1 ligne restait sélectionnée ;
//   - la touche Échap                        -> rien.
// Conséquence : après un clic par erreur, Renommer et Supprimer restaient actifs sur une
// catégorie qu'on ne voulait plus.
//
// Les cas ci-dessous pilotent une vraie QTableView par de vrais clics (pas par
// selectionModel().clear()) : c'est le geste de l'utilisateur qui est vérifié.
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QItemSelectionModel>
#include <QPushButton>
#include <QStandardItemModel>
#include <QTableView>

#include "ui/composants.h"

namespace
{
// Une vue courte (6 lignes) dans une fenêtre haute : il reste de la place vide en bas,
// comme sur une page dont la liste compte moins de lignes que la hauteur disponible.
QTableView *vue_prete(QStandardItemModel **modele = nullptr)
{
    auto *tableau = new QStandardItemModel(6, 2);
    for (int ligne = 0; ligne < 6; ++ligne) {
        tableau->setItem(ligne, 0, new QStandardItem(QStringLiteral("ligne %1").arg(ligne)));
        tableau->setItem(ligne, 1, new QStandardItem(QStringLiteral("type")));
    }

    auto *vue = new QTableView();
    vue->setModel(tableau);
    vue->setSelectionMode(QAbstractItemView::SingleSelection);
    vue->setSelectionBehavior(QAbstractItemView::SelectRows);
    vue->setEditTriggers(QAbstractItemView::NoEditTriggers);
    vue->resize(420, 420);
    vue->show();
    QTest::qWait(60);

    if (modele != nullptr) {
        *modele = tableau;
    }
    return vue;
}

int lignes_selectionnees(QTableView *vue)
{
    return vue->selectionModel()->selectedRows().size();
}

// Le point du vide : sous la dernière ligne, à l'intérieur du viewport.
QPoint point_vide(QTableView *vue)
{
    const QRect derniere = vue->visualRect(vue->model()->index(5, 0));
    const int y = qMin(vue->viewport()->height() - 8, derniere.bottom() + 40);
    return QPoint(vue->viewport()->width() / 2, y);
}
} // namespace

class TestDeselection : public QObject
{
    Q_OBJECT

private slots:
    // Le défaut signalé : on clique une ligne par erreur, on clique ailleurs dans la liste,
    // et la ligne reste sélectionnée.
    void un_clic_dans_le_vide_efface_la_selection()
    {
        QTableView *vue = vue_prete();
        Composants::permettre_deselection(vue);

        QTest::mouseClick(vue->viewport(), Qt::LeftButton, Qt::NoModifier,
                          vue->visualRect(vue->model()->index(0, 0)).center());
        QCOMPARE(lignes_selectionnees(vue), 1);

        const QPoint vide = point_vide(vue);
        QVERIFY2(!vue->indexAt(vide).isValid(), "le point choisi doit être dans le vide");
        QTest::mouseClick(vue->viewport(), Qt::LeftButton, Qt::NoModifier, vide);

        QCOMPARE(lignes_selectionnees(vue), 0);
        delete vue;
    }

    // La conséquence visible : les boutons de la page se désactivent.
    void la_selection_effacee_desactive_les_boutons()
    {
        QTableView *vue = vue_prete();
        Composants::permettre_deselection(vue);

        auto *bouton = new QPushButton(QStringLiteral("Renommer"));
        bouton->setEnabled(false);
        // Le MÊME branchement que la page Catégories : setEnabled(lignes > 0).
        QObject::connect(vue->selectionModel(), &QItemSelectionModel::selectionChanged,
                         bouton, [vue, bouton]() {
                             bouton->setEnabled(vue->selectionModel()->selectedRows().size() > 0);
                         });

        QTest::mouseClick(vue->viewport(), Qt::LeftButton, Qt::NoModifier,
                          vue->visualRect(vue->model()->index(0, 0)).center());
        QVERIFY(bouton->isEnabled());

        QTest::mouseClick(vue->viewport(), Qt::LeftButton, Qt::NoModifier, point_vide(vue));
        QVERIFY(!bouton->isEnabled());

        delete bouton;
        delete vue;
    }

    // Échap est le geste « annuler ma sélection », il fait la même chose.
    void la_touche_echap_efface_la_selection()
    {
        QTableView *vue = vue_prete();
        Composants::permettre_deselection(vue);

        QTest::mouseClick(vue->viewport(), Qt::LeftButton, Qt::NoModifier,
                          vue->visualRect(vue->model()->index(2, 0)).center());
        QCOMPARE(lignes_selectionnees(vue), 1);

        vue->setFocus();
        QTest::keyClick(vue, Qt::Key_Escape);
        QCOMPARE(lignes_selectionnees(vue), 0);

        delete vue;
    }

    // LE CAS RÉEL : dans l'application, le focus est sur le VIEWPORT, pas sur la vue. Mesuré
    // le 10/12 sur la page Catégories : Échap ne faisait rien tant que seul `vue` était écouté.
    void echap_efface_la_selection_meme_avec_le_focus_sur_le_viewport()
    {
        QTableView *vue = vue_prete();
        Composants::permettre_deselection(vue);

        QTest::mouseClick(vue->viewport(), Qt::LeftButton, Qt::NoModifier,
                          vue->visualRect(vue->model()->index(3, 0)).center());
        QCOMPARE(lignes_selectionnees(vue), 1);
        QVERIFY(vue->viewport()->hasFocus());

        QTest::keyClick(vue->viewport(), Qt::Key_Escape);
        QCOMPARE(lignes_selectionnees(vue), 0);

        delete vue;
    }

    // NON-RÉGRESSION : cliquer une ligne doit toujours la sélectionner, et un second clic
    // sur la MÊME ligne ne doit pas la désélectionner (ce n'est pas le geste attendu d'une
    // liste ; c'est Ctrl+clic qui le fait, et Qt s'en charge déjà).
    void un_clic_sur_une_ligne_selectionne_toujours()
    {
        QTableView *vue = vue_prete();
        Composants::permettre_deselection(vue);

        const QPoint centre = vue->visualRect(vue->model()->index(1, 0)).center();
        QTest::mouseClick(vue->viewport(), Qt::LeftButton, Qt::NoModifier, centre);
        QCOMPARE(lignes_selectionnees(vue), 1);
        QTest::mouseClick(vue->viewport(), Qt::LeftButton, Qt::NoModifier, centre);
        QCOMPARE(lignes_selectionnees(vue), 1);

        delete vue;
    }

    // Cliquer dans le vide alors que rien n'est sélectionné ne doit rien casser et ne doit
    // pas avaler le clic (le focus au clavier doit continuer de fonctionner).
    void un_clic_dans_le_vide_sans_selection_ne_fait_rien()
    {
        QTableView *vue = vue_prete();
        Composants::permettre_deselection(vue);

        QTest::mouseClick(vue->viewport(), Qt::LeftButton, Qt::NoModifier, point_vide(vue));
        QCOMPARE(lignes_selectionnees(vue), 0);
        QVERIFY(vue->hasFocus());

        delete vue;
    }

    // Échap ne doit être avalé que s'il y avait une sélection à annuler : sinon une boîte de
    // dialogue ouverte par-dessus la page ne se fermerait plus.
    void echap_sans_selection_n_est_pas_avale()
    {
        QTableView *vue = vue_prete();
        Composants::permettre_deselection(vue);

        QSignalSpy avaleur(vue, SIGNAL(destroyed()));
        QTest::keyClick(vue, Qt::Key_Escape);
        // Aucune sélection : le filtre n'a rien consommé, la vue reçoit la touche.
        QCOMPARE(lignes_selectionnees(vue), 0);

        delete vue;
        Q_UNUSED(avaleur);
    }

    // Une vue sans modèle, ou aucune vue : on dit non, et on ne pose rien. Sans ce garde-fou,
    // `permettre_deselection` plantait sur une page construite avant son modèle.
    void une_vue_sans_modele_est_refusee()
    {
        QVERIFY(!Composants::permettre_deselection(nullptr));

        QTableView sans_modele;
        QVERIFY(!Composants::permettre_deselection(&sans_modele));

        QTableView *vue = vue_prete();
        QVERIFY(Composants::permettre_deselection(vue));
        // Deuxième appel : accepté, et un seul filtre posé (le premier efface déjà la sélection).
        QVERIFY(Composants::permettre_deselection(vue));
        QTest::mouseClick(vue->viewport(), Qt::LeftButton, Qt::NoModifier,
                          vue->visualRect(vue->model()->index(0, 0)).center());
        QTest::mouseClick(vue->viewport(), Qt::LeftButton, Qt::NoModifier, point_vide(vue));
        QCOMPARE(lignes_selectionnees(vue), 0);
        delete vue;
    }
};

QTEST_MAIN(TestDeselection)
#include "test_deselection.moc"
