// ----------------------------------------------------------------------------
// test_pastilles.cpp
// Rôle    : les pastilles des catégories et le choix de la couleur (BO-3, CO-9 à CO-11).
// Auteur  : Stane   Date : 08/12/2026
// Remarque: ces cas ont besoin de QtGui (QPixmap) et de QtWidgets (le dialogue) : ils vivent
//           donc dans tests_pastilles.pro, pas dans tests.pro qui compile sans interface.
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QHash>
#include <QPainter>
#include <QStandardItemModel>
#include <QToolButton>

#include "core/modele/palette_categories.h"
#include "registre_tests.h"
#include "ui/composants.h"
#include "ui/delegues/delegue_pastille.h"
#include "ui/dialogues/dialogue_categorie.h"
#include "ui/modeles/modele_categories.h"
#include "ui/modeles/modele_transactions.h"

namespace
{
// La couleur d'un pixel du pixmap, notation courte pour les comparaisons.
QColor teinte(const QPixmap &pastille, int x, int y)
{
    return pastille.toImage().pixelColor(x, y);
}
}

class TestPastilles : public QObject
{
    Q_OBJECT

private:
    // Une transaction minimale : le modèle n'a besoin que de l'identifiant de catégorie.
    Transaction operation(int categorie)
    {
        Transaction t;
        t.compte_id = 1;
        t.categorie_id = categorie;
        t.type = TypeTransaction::depense;
        t.montant = 1000;
        t.date_operation = QDate(2026, 11, 15);
        return t;
    }

private slots:
    // CO-9 : une couleur valide donne un disque PLEIN de cette couleur.
    void une_couleur_valide_donne_une_pastille_pleine()
    {
        const QPixmap pastille = Composants::pastille_categorie(QStringLiteral("#32d74b"), 16);
        QCOMPARE(pastille.size(), QSize(16, 16));
        QVERIFY(!pastille.isNull());

        // Le centre est opaque et porte la teinte demandee (a 2 pres par canal : le bord du
        // disque est lisse, le centre ne l'est pas).
        const QColor centre = teinte(pastille, 8, 8);
        QCOMPARE(centre.alpha(), 255);
        QCOMPARE(centre.name(), QStringLiteral("#32d74b"));

        // Le coin, lui, reste transparent : la pastille est un disque, pas un carre.
        QCOMPARE(teinte(pastille, 0, 0).alpha(), 0);
    }

    // CO-10 : une categorie SANS couleur a une pastille CERCLÉE ET VIDE -- pas un gris plein,
    // qui se confondrait avec la teinte neutre de « Divers ».
    void une_categorie_sans_couleur_a_une_pastille_cercee()
    {
        const QPixmap vide = Composants::pastille_categorie(QString(), 16);
        const QPixmap pleine = Composants::pastille_categorie(PaletteCategories::neutre(), 16);

        // Le centre de la pastille cerclée est transparent : elle est vide.
        QCOMPARE(teinte(vide, 8, 8).alpha(), 0);
        // Le trait du haut, lui, est peint : elle est cerclée.
        QVERIFY(teinte(vide, 8, 1).alpha() > 0);

        // Et elle est bien differente d'une pastille pleine de la teinte neutre : c'est tout
        // l'objet de CO-10.
        QCOMPARE(teinte(pleine, 8, 8).alpha(), 255);
    }

    // CO-9 : la taille demandee est respectee, dans les bornes annoncees.
    void la_pastille_respecte_la_taille_demandee()
    {
        QCOMPARE(Composants::pastille_categorie(QStringLiteral("#0a84ff"), 20).size(),
                 QSize(20, 20));
        QCOMPARE(Composants::pastille_categorie(QStringLiteral("#0a84ff"), 8).size(),
                 QSize(8, 8));
        // Hors bornes (trop petite, trop grande, valeur par defaut), on retombe sur 12 px.
        QCOMPARE(Composants::pastille_categorie(QStringLiteral("#0a84ff"), 2).size(),
                 QSize(12, 12));
        QCOMPARE(Composants::pastille_categorie(QStringLiteral("#0a84ff"), 200).size(),
                 QSize(12, 12));
        QCOMPARE(Composants::pastille_categorie(QStringLiteral("#0a84ff")).size(),
                 QSize(12, 12));
    }

    // CO-9 : le tableau des categories decore la colonne du NOM, et elle seule.
    void le_modele_des_categories_decore_la_colonne_nom()
    {
        Categorie alimentation;
        alimentation.id = 3;
        alimentation.nom = QStringLiteral("Alimentation");
        alimentation.couleur = QStringLiteral("#ff9f0a");

        Categorie sans_couleur;
        sans_couleur.id = 9;
        sans_couleur.nom = QStringLiteral("Sans couleur");

        ModeleCategories modele;
        modele.definir({alimentation, sans_couleur}, QHash<int, int>());

        const QVariant decoration =
            modele.data(modele.index(0, ModeleCategories::ColonneNom), Qt::DecorationRole);
        QVERIFY(decoration.isValid());
        QVERIFY(!decoration.value<QPixmap>().isNull());

        // Aucune autre colonne n'est decoree (decision D3 : pas de colonne en plus).
        QVERIFY(!modele.data(modele.index(0, ModeleCategories::ColonneType), Qt::DecorationRole)
                     .isValid());
        QVERIFY(!modele
                     .data(modele.index(0, ModeleCategories::ColonneOperations),
                           Qt::DecorationRole)
                     .isValid());

        // Une categorie sans couleur a quand meme une pastille : la cerclée (CO-10).
        const QVariant cercee =
            modele.data(modele.index(1, ModeleCategories::ColonneNom), Qt::DecorationRole);
        QVERIFY(cercee.isValid());
        QVERIFY(!cercee.value<QPixmap>().isNull());
    }

    // CO-9 : le tableau des operations decore la colonne Categorie, a partir de la table
    // identifiant -> couleur fournie par la page.
    void le_modele_des_transactions_decore_la_colonne_categorie()
    {
        ModeleTransactions modele;
        modele.definir_transactions({operation(3)});

        QHash<int, QString> noms;
        noms.insert(3, QStringLiteral("Alimentation"));
        modele.definir_noms_categories(noms);

        // Sans table de couleurs : pastille cerclée, mais presente (on ne sait rien, on le dit).
        const QVariant avant =
            modele.data(modele.index(0, ModeleTransactions::ColonneCategorie), Qt::DecorationRole);
        QVERIFY(avant.isValid());

        QHash<int, QString> couleurs;
        couleurs.insert(3, QStringLiteral("#ff9f0a"));
        modele.definir_couleurs_categories(couleurs);

        const QPixmap apres =
            modele.data(modele.index(0, ModeleTransactions::ColonneCategorie), Qt::DecorationRole)
                .value<QPixmap>();
        QVERIFY(!apres.isNull());
        QCOMPARE(teinte(apres, apres.width() / 2, apres.height() / 2).name(),
                 QStringLiteral("#ff9f0a"));

        // Les autres colonnes ne portent aucune pastille.
        QVERIFY(!modele.data(modele.index(0, ModeleTransactions::ColonneDate), Qt::DecorationRole)
                     .isValid());
        QVERIFY(!modele
                     .data(modele.index(0, ModeleTransactions::ColonneMontant),
                           Qt::DecorationRole)
                     .isValid());
    }

    // CO-9 : le delegue agrandit la pastille, il ne la laisse pas a la taille de style (16 px
    // dans une ligne de 18 px, ou le cercle des categories sans couleur disparait).
    void le_delegue_agrandit_la_pastille()
    {
        DeleguePastille delegue;
        QCOMPARE(int(DeleguePastille::COTE_PASTILLE), 14);

        QStandardItemModel modele(1, 1);
        modele.setData(modele.index(0, 0), QPixmap(Composants::pastille_categorie(
                                               QStringLiteral("#ff453a"),
                                               DeleguePastille::COTE_PASTILLE)),
                       Qt::DecorationRole);
        modele.setData(modele.index(0, 0), QStringLiteral("Alimentation"), Qt::DisplayRole);

        QStyleOptionViewItem option;
        const QSize taille = delegue.sizeHint(option, modele.index(0, 0));
        QVERIFY(taille.height() >= int(DeleguePastille::COTE_PASTILLE) + 8);

        // Le rendu ne doit pas lever : c'est la seule chose que l'on peut verifier d'un
        // delegue sans comparer des pixels au style de la machine.
        QPixmap cible(taille.width(), taille.height());
        cible.fill(Qt::transparent);
        QPainter peintre(&cible);
        delegue.paint(&peintre, option, modele.index(0, 0));
        peintre.end();
    }

    // CO-11 : neuf choix, et la couleur courante rappelee a l'ouverture.
    void le_selecteur_rappelle_la_couleur_courante()
    {
        Categorie existante;
        existante.id = 7;
        existante.nom = QStringLiteral("Transport");
        existante.couleur = QStringLiteral("#64d2ff");

        // Service nul : le dialogue ne l'utilise qu'a la validation, et ce cas n'en valide pas.
        DialogueCategorie dialogue(nullptr, existante);

        QCOMPARE(dialogue.nombre_choix_couleur(), 9);
        QCOMPARE(dialogue.couleur_choisie(), QStringLiteral("#64d2ff"));

        // Les neuf boutons existent vraiment dans la fenetre, un par choix.
        int pastilles = 0;
        const QList<QToolButton *> boutons = dialogue.findChildren<QToolButton *>();
        for (QToolButton *bouton : boutons) {
            if (bouton->objectName().startsWith(QStringLiteral("boutonCouleur"))) {
                ++pastilles;
            }
        }
        QCOMPARE(pastilles, 9);
    }

    // CO-11 : a la creation, aucune teinte n'est imposee a l'utilisateur -- c'est le service
    // qui attribuera la premiere libre (CO-6), pas le dialogue.
    void la_creation_part_sur_aucune_couleur()
    {
        DialogueCategorie dialogue(nullptr, Categorie());
        QCOMPARE(dialogue.nombre_choix_couleur(), 9);
        QCOMPARE(dialogue.couleur_choisie(), QString());

        // Choisir une teinte la rapporte telle quelle, en minuscules.
        auto *bouton = dialogue.findChild<QToolButton *>(QStringLiteral("boutonCouleur5"));
        QVERIFY(bouton != nullptr);
        bouton->click();
        QCOMPARE(dialogue.couleur_choisie(), QStringLiteral("#0a84ff"));
    }
};

DECLARER_TEST(TestPastilles)
#include "test_pastilles.moc"
