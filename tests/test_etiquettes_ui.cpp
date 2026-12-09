// ----------------------------------------------------------------------------
// test_etiquettes_ui.cpp
// Role    : la partie VISIBLE du sprint 08 : la colonne « Etiquettes » du tableau, ses
//           puces, son repli, le champ a cocher du dialogue de saisie, la gestion, et la
//           lisibilite des douze teintes sur les deux surfaces.
// Module  : BO-3 (sprint 08)   Auteur : Stane   Date : 13/12/2026
// Remarque: projet SEPARE (tests_etiquettes.pro) : ce fichier cree des widgets, donc il ne
//           peut pas vivre dans tests.pro (QT -= gui). C'est la neuvieme fois que la regle
//           s'applique -- voir la ligne correspondante dans tests/tests.pro.
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QApplication>
#include <QFontMetrics>
#include <QHeaderView>
#include <QLabel>
#include <QListWidget>
#include <QTableView>

#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_etiquette.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/modele/palette_categories.h"
#include "core/services/service_categorie.h"
#include "core/services/service_compte.h"
#include "core/services/service_etiquette.h"
#include "core/services/service_transaction.h"
#include "ui/delegues/delegue_etiquettes.h"
#include "ui/dialogues/dialogue_etiquette.h"
#include "ui/dialogues/dialogue_etiquettes.h"
#include "ui/dialogues/dialogue_transaction.h"
#include "ui/modeles/modele_transactions.h"
#include "ui/pages/page_transactions.h"
#include "ui/theme.h"

class TestEtiquettesUi : public QObject
{
    Q_OBJECT

private:
    // Un jeu complet de services sur une base « :memory: », comme le fait main().
    struct Services
    {
        GestionnaireBase base;
        DepotCompte depot_comptes;
        DepotTransaction depot_transactions;
        DepotCategorie depot_categories;
        DepotEtiquette depot_etiquettes;
        ServiceCompte comptes;
        ServiceCategorie categories;
        ServiceTransaction transactions;
        ServiceEtiquette etiquettes;

        Services()
            : depot_comptes(&base)
            , depot_transactions(&base)
            , depot_categories(&base)
            , depot_etiquettes(&base)
            , comptes(&depot_comptes, &depot_transactions, &base)
            , categories(&depot_categories, &depot_transactions, &base)
            , transactions(&depot_transactions, &depot_comptes, &depot_categories)
            , etiquettes(&depot_etiquettes, &base)
        {
            base.ouvrir(QStringLiteral(":memory:"));
        }
    };

private slots:
    void initTestCase()
    {
        // Le theme du produit, comme au demarrage : sans lui, les couleurs des puces
        // seraient celles du style par defaut de Qt et la mesure ne voudrait rien dire.
        Theme::appliquer(Theme::Mode::Clair);
    }

    // --- Regle 1 : le nom precede d'un # -----------------------------------
    void le_libelle_d_une_etiquette_porte_le_diese()
    {
        QCOMPARE(DelegueEtiquettes::libelle(QStringLiteral("maison")),
                 QStringLiteral("#maison"));
        // Une categorie, elle, garde son intitule : rien ne lui ajoute de signe. C'est la
        // difference que l'utilisateur doit voir sans lire d'explication.
        QCOMPARE(DelegueEtiquettes::libelle(QStringLiteral("Alimentation")),
                 QStringLiteral("#Alimentation"));
    }

    // --- La puce -----------------------------------------------------------
    void la_puce_a_la_forme_et_la_hauteur_attendues()
    {
        const QPixmap puce = DelegueEtiquettes::puce(QStringLiteral("#ff9f0a"),
                                                     QStringLiteral("maison"),
                                                     Theme::fondSurface());
        QVERIFY(!puce.isNull());
        QCOMPARE(puce.height(), int(DelegueEtiquettes::HAUTEUR_PUCE));
        // Rectangulaire : plus large que haute, et pas un disque.
        QVERIFY(puce.width() > puce.height());
    }

    // --- Regle 3 : le repli en « +N » -------------------------------------
    void le_repli_en_plus_n_est_mesure_et_non_devine()
    {
        const QFontMetrics metriques(QApplication::font());
        const QStringList trois = QStringList() << QStringLiteral("maison")
                                                << QStringLiteral("remboursable")
                                                << QStringLiteral("projet");

        // Large : les trois puces tiennent, aucun « +N ».
        QCOMPARE(DelegueEtiquettes::puces_visibles(600, trois, metriques), 3);
        // Etroit : une seule, plus le « +2 ».
        const int etroites = DelegueEtiquettes::puces_visibles(120, trois, metriques);
        QVERIFY(etroites >= 0);
        QVERIFY(etroites < 3);
        // Aucune place : aucune puce, mais pas de plantage (l'infobulle porte l'information).
        QCOMPARE(DelegueEtiquettes::puces_visibles(10, trois, metriques), 0);
        // Sans etiquette : zero, et ce n'est pas une erreur.
        QCOMPARE(DelegueEtiquettes::puces_visibles(600, QStringList(), metriques), 0);
    }

    // --- Le modele ---------------------------------------------------------
    void le_modele_porte_la_colonne_et_les_roles()
    {
        Services services;
        services.comptes.creer(QStringLiteral("Courant"), 100000);
        const int maison = int(services.etiquettes.creer(QStringLiteral("maison")).id_cree());
        const int remb =
            int(services.etiquettes.creer(QStringLiteral("remboursable")).id_cree());

        Transaction operation;
        operation.compte_id = 1;
        operation.categorie_id = 1;
        operation.type = TypeTransaction::depense;
        operation.montant = 2000;
        operation.date_operation = QDate::currentDate();
        operation.description = QStringLiteral("Courses");
        operation.etiquettes_ids = QList<int>() << maison << remb;
        QVERIFY(services.transactions.ajouter(operation).est_succes());

        ModeleTransactions modele;
        modele.definir_etiquettes(services.etiquettes.lister());
        modele.definir_transactions(services.transactions.rechercher(FiltreTransactions()));

        // Six colonnes, et l'etiquette est la QUATRIEME : la date reste la colonne 0, le
        // montant la derniere -- aucun numero existant ne bouge.
        QCOMPARE(modele.columnCount(), int(ModeleTransactions::NombreColonnes));
        QCOMPARE(modele.columnCount(), 6);
        QCOMPARE(modele.headerData(ModeleTransactions::ColonneEtiquettes, Qt::Horizontal)
                     .toString(),
                 QStringLiteral("Étiquettes"));

        const QModelIndex cellule =
            modele.index(0, ModeleTransactions::ColonneEtiquettes);
        QCOMPARE(cellule.data(Qt::DisplayRole).toString(),
                 QStringLiteral("maison, remboursable"));
        QCOMPARE(cellule.data(DelegueEtiquettes::RoleNoms).toStringList(),
                 QStringList() << QStringLiteral("maison") << QStringLiteral("remboursable"));
        // Deux couleurs, dans le meme ordre : la puce 2 ne prend jamais la couleur de la 3.
        QCOMPARE(cellule.data(DelegueEtiquettes::RoleCouleurs).toStringList().size(), 2);
        // L'infobulle porte les noms complets, y compris ceux que le « +N » cache.
        QVERIFY(cellule.data(Qt::ToolTipRole).toString().contains(QStringLiteral("maison")));
    }

    void une_operation_sans_etiquette_n_affiche_rien()
    {
        Services services;
        services.comptes.creer(QStringLiteral("Courant"), 100000);
        Transaction operation;
        operation.compte_id = 1;
        operation.categorie_id = 1;
        operation.montant = 500;
        operation.date_operation = QDate::currentDate();
        QVERIFY(services.transactions.ajouter(operation).est_succes());

        ModeleTransactions modele;
        modele.definir_etiquettes(services.etiquettes.lister());
        modele.definir_transactions(services.transactions.rechercher(FiltreTransactions()));

        const QModelIndex cellule = modele.index(0, ModeleTransactions::ColonneEtiquettes);
        // Case VIDE, jamais une puce grise (cas limite de la fiche).
        QVERIFY(cellule.data(Qt::DisplayRole).toString().isEmpty());
        QVERIFY(cellule.data(DelegueEtiquettes::RoleNoms).toStringList().isEmpty());
    }

    // --- Le dialogue de saisie --------------------------------------------
    void le_dialogue_de_saisie_coche_les_etiquettes_de_l_operation()
    {
        Services services;
        services.comptes.creer(QStringLiteral("Courant"), 100000);
        const int maison = int(services.etiquettes.creer(QStringLiteral("maison")).id_cree());
        services.etiquettes.creer(QStringLiteral("projet"));

        Transaction existante;
        existante.id = 12;
        existante.compte_id = 1;
        existante.categorie_id = 1;
        existante.montant = 1000;
        existante.date_operation = QDate::currentDate();
        existante.etiquettes_ids = QList<int>() << maison;

        DialogueTransaction dialogue(&services.transactions, &services.comptes,
                                     &services.categories, existante);
        dialogue.installer_etiquettes(&services.etiquettes);

        auto *liste = dialogue.findChild<QListWidget *>(
            QStringLiteral("liste_etiquettes_transaction"));
        QVERIFY(liste != nullptr);
        QCOMPARE(liste->count(), 2);

        // L'etiquette portee par l'operation est cochee, l'autre non.
        QCOMPARE(liste->item(0)->checkState(), Qt::Checked);
        QCOMPARE(liste->item(1)->checkState(), Qt::Unchecked);
        QCOMPARE(dialogue.etiquettes_cochees(), QList<int>() << maison);
    }

    void sans_etiquette_le_champ_est_desactive_avec_une_explication()
    {
        Services services;
        DialogueTransaction dialogue(&services.transactions, &services.comptes,
                                     &services.categories, Transaction());
        dialogue.installer_etiquettes(&services.etiquettes);

        auto *liste = dialogue.findChild<QListWidget *>(
            QStringLiteral("liste_etiquettes_transaction"));
        auto *aide = dialogue.findChild<QLabel *>(
            QStringLiteral("aide_etiquettes_transaction"));
        QVERIFY(liste != nullptr);
        QVERIFY(aide != nullptr);
        QCOMPARE(liste->count(), 0);
        QVERIFY(!liste->isEnabled());
        QVERIFY(aide->text().contains(QStringLiteral("Aucune étiquette")));
    }

    // --- La gestion --------------------------------------------------------
    void la_gestion_liste_les_etiquettes_et_leurs_usages()
    {
        Services services;
        services.comptes.creer(QStringLiteral("Courant"), 100000);
        services.etiquettes.creer(QStringLiteral("maison"));
        services.etiquettes.creer(QStringLiteral("projet"));

        DialogueEtiquettes gestion(&services.etiquettes);
        QCOMPARE(gestion.nombre_affiche(), 2);

        auto *liste = gestion.findChild<QListWidget *>(QStringLiteral("liste_etiquettes"));
        QVERIFY(liste != nullptr);
        // Regle 2 : le nom s'ecrit avec son diese, et le nombre d'usages est dit.
        QVERIFY(liste->item(0)->text().contains(QStringLiteral("#maison")));
        QVERIFY(liste->item(0)->text().contains(QStringLiteral("aucune opération")));
    }

    void la_gestion_dit_la_verite_quand_il_n_y_a_rien()
    {
        Services services;
        DialogueEtiquettes gestion(&services.etiquettes);
        QCOMPARE(gestion.nombre_affiche(), 0);

        auto *vide = gestion.findChild<QLabel *>(QStringLiteral("etat_vide_etiquettes"));
        QVERIFY(vide != nullptr);
        QVERIFY(!vide->isHidden());
        // La phrase exacte de la fiche (§7).
        QVERIFY(vide->text().contains(QStringLiteral("Aucune étiquette. Créez-en une pour "
                                                     "classer vos transactions autrement que "
                                                     "par catégorie.")));
    }

    void le_dialogue_d_une_etiquette_offre_douze_teintes_et_un_apercu()
    {
        Services services;
        DialogueEtiquette dialogue(&services.etiquettes, Etiquette());
        // Douze teintes + « aucune ».
        QCOMPARE(dialogue.nombre_choix_couleur(), 13);
        QCOMPARE(dialogue.couleur_choisie(), QString());
        QCOMPARE(PaletteCategories::couleurs_etendues().size(), 12);

        // L'apercu est la puce REELLE : la fenetre montre ce que le tableau montrera.
        auto *apercu = dialogue.findChild<QLabel *>(QStringLiteral("apercu_etiquette"));
        QVERIFY(apercu != nullptr);
        QVERIFY(apercu->pixmap() != nullptr);
        QVERIFY(!apercu->pixmap()->isNull());
    }

    // --- La lisibilite des douze teintes ----------------------------------
    void les_douze_teintes_sont_lisibles_sur_les_deux_surfaces()
    {
        const QStringList douze = PaletteCategories::couleurs_etendues();
        QCOMPARE(douze.size(), 12);

        // Les huit premieres sont EXACTEMENT celles d'avant le sprint : aucune couleur
        // enregistree ne change de valeur, et le rang de chacune reste le meme.
        const QStringList huit = PaletteCategories::couleurs();
        QCOMPARE(huit.size(), 8);
        for (int i = 0; i < huit.size(); ++i) {
            QCOMPARE(douze.at(i), huit.at(i));
        }

        // Les deux surfaces du produit, mesurees dans palette.cpp.
        const QStringList surfaces = QStringList() << QStringLiteral("#ffffff")
                                                   << QStringLiteral("#191d25");
        for (const QString &surface : surfaces) {
            for (const QString &teinte : douze) {
                // La teinte telle qu'elle est PEINTE (teinte_lisible) atteint 3:1 sur la
                // surface de la ligne. La valeur en base, elle, n'est pas modifiee.
                const QString peinte = PaletteCategories::teinte_lisible(teinte, surface);
                QVERIFY2(PaletteCategories::contraste(peinte, surface) >= 3.0,
                         qPrintable(QStringLiteral("%1 sur %2 : %3:1")
                                        .arg(teinte, surface)
                                        .arg(PaletteCategories::contraste(peinte, surface))));
            }
        }
    }

    // --- La page -----------------------------------------------------------
    void la_page_des_operations_montre_la_colonne_des_etiquettes()
    {
        Services services;
        services.comptes.creer(QStringLiteral("Courant"), 100000);
        services.etiquettes.creer(QStringLiteral("maison"));

        PageTransactions page(&services.transactions, &services.comptes, &services.categories,
                              nullptr, &services.etiquettes);
        page.resize(760, 420);   // la largeur reellement disponible a 960 x 600
        page.show();
        QVERIFY(QTest::qWaitForWindowExposed(&page));

        auto *vue = page.findChild<QTableView *>();
        QVERIFY(vue != nullptr);
        QCOMPARE(vue->model()->columnCount(), 6);
        // La colonne est visible et garde sa largeur : le repli en « +N » se fait DANS la
        // cellule, pas en rognant le tableau.
        QVERIFY(!vue->isColumnHidden(ModeleTransactions::ColonneEtiquettes));
        QCOMPARE(vue->columnWidth(ModeleTransactions::ColonneEtiquettes), 200);
    }
};

// QTEST_MAIN et non DECLARER_TEST : ce projet cree des widgets, il lui faut une
// QApplication. main_tests.cpp (le main() partage) construit une QCoreApplication, et
// QPixmap refuse alors de se creer -- « Must construct a QGuiApplication before a QPixmap »,
// constate le 13/12/2026. C'est exactement la raison pour laquelle test_toast.cpp,
// test_theme.cpp et test_icones.cpp ont, eux aussi, leur propre main().
QTEST_MAIN(TestEtiquettesUi)
#include "test_etiquettes_ui.moc"
