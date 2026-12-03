// ----------------------------------------------------------------------------
// test_modele_categories.cpp
// Rôle    : vérifie le modèle de la page des catégories (lot L5, étapes U3 à U6).
// Module  : M3 (catégories), étage U   Date : 03/12/2026
// Remarque : le modèle ne touche ni base ni service : les tests n'ouvrent donc aucune
//           connexion. C'est le point du découpage retenu en L3 (modèle / proxy / vue) :
//           ce qui décide de ce qui s'affiche se teste sans fenêtre.
// ----------------------------------------------------------------------------
#include <QtTest>

#include "ui/modeles/modele_categories.h"
#include "registre_tests.h"

class TestModeleCategories : public QObject
{
    Q_OBJECT

private:
    // Trois catégories suffisent : une système à la fin, deux personnalisées.
    static QList<Categorie> jeu_d_essai()
    {
        Categorie alimentation;
        alimentation.id = 1;
        alimentation.nom = QStringLiteral("Alimentation");
        alimentation.ordre = 1;

        Categorie transport;
        transport.id = 2;
        transport.nom = QStringLiteral("Transport");
        transport.ordre = 2;

        Categorie divers;
        divers.id = 9;
        divers.nom = QStringLiteral("Divers");
        divers.est_systeme = true;
        divers.ordre = 1000000;

        return QList<Categorie>() << alimentation << transport << divers;
    }

    static QHash<int, int> nombres_d_essai()
    {
        QHash<int, int> nombres;
        nombres.insert(1, 4);
        nombres.insert(2, 0);
        return nombres;
    }

    static ModeleCategories *modele_rempli(QObject *parent)
    {
        auto *modele = new ModeleCategories(parent);
        modele->definir(jeu_d_essai(), nombres_d_essai());
        return modele;
    }

private slots:
    void le_modele_a_trois_colonnes_et_autant_de_lignes_que_de_categories()
    {
        QScopedPointer<ModeleCategories> modele(modele_rempli(nullptr));

        QCOMPARE(modele->rowCount(), 3);
        QCOMPARE(modele->columnCount(), 3);
        // Un index valide n'a pas d'enfant : le tableau n'est pas un arbre.
        QCOMPARE(modele->rowCount(modele->index(0, 0)), 0);
    }

    void les_entetes_disent_ce_que_la_colonne_contient()
    {
        QScopedPointer<ModeleCategories> modele(modele_rempli(nullptr));

        QCOMPARE(modele->headerData(0, Qt::Horizontal).toString(), QStringLiteral("Catégorie"));
        QCOMPARE(modele->headerData(1, Qt::Horizontal).toString(), QStringLiteral("Type"));
        QCOMPARE(modele->headerData(2, Qt::Horizontal).toString(), QStringLiteral("Opérations"));
        // Les entêtes de ligne ne servent à rien : la vue les cache.
        QCOMPARE(modele->headerData(0, Qt::Vertical).toString(), QString());
    }

    void la_premiere_colonne_donne_le_nom()
    {
        QScopedPointer<ModeleCategories> modele(modele_rempli(nullptr));

        QCOMPARE(modele->index(0, 0).data().toString(), QStringLiteral("Alimentation"));
        QCOMPARE(modele->index(2, 0).data().toString(), QStringLiteral("Divers"));
    }

    void la_deuxieme_colonne_distingue_la_categorie_systeme()
    {
        QScopedPointer<ModeleCategories> modele(modele_rempli(nullptr));

        QCOMPARE(modele->index(0, 1).data().toString(), QStringLiteral("Personnalisée"));
        QCOMPARE(modele->index(2, 1).data().toString(), QStringLiteral("Système"));
    }

    void la_troisieme_colonne_donne_le_nombre_d_operations()
    {
        QScopedPointer<ModeleCategories> modele(modele_rempli(nullptr));

        QCOMPARE(modele->index(0, 2).data().toString(), QStringLiteral("4"));
        // Une categorie absente de la table des nombres affiche 0, jamais du vide.
        QCOMPARE(modele->index(2, 2).data().toString(), QStringLiteral("0"));
    }

    void les_nombres_s_alignent_a_droite()
    {
        QScopedPointer<ModeleCategories> modele(modele_rempli(nullptr));

        const int nombre = modele->index(0, 2).data(Qt::TextAlignmentRole).toInt();
        QVERIFY(nombre & Qt::AlignRight);
        const int texte = modele->index(0, 0).data(Qt::TextAlignmentRole).toInt();
        QVERIFY(texte & Qt::AlignLeft);
    }

    void l_identifiant_et_l_indicateur_systeme_sont_portes_par_le_modele()
    {
        QScopedPointer<ModeleCategories> modele(modele_rempli(nullptr));

        // L'interface ne deduit jamais un identifiant d'un texte affiche.
        QCOMPARE(modele->index(1, 0).data(Qt::UserRole).toInt(), 2);
        QCOMPARE(modele->index(2, 0).data(Qt::UserRole).toInt(), 9);
        QCOMPARE(modele->index(2, 0).data(Qt::UserRole + 1).toBool(), true);
        QCOMPARE(modele->index(0, 0).data(Qt::UserRole + 1).toBool(), false);
    }

    void l_infobulle_annonce_ce_que_la_suppression_deplace()
    {
        QScopedPointer<ModeleCategories> modele(modele_rempli(nullptr));

        const QString avec = modele->index(0, 2).data(Qt::ToolTipRole).toString();
        QVERIFY(avec.contains(QStringLiteral("4")));
        QVERIFY(avec.contains(QStringLiteral("Divers")));

        const QString vide = modele->index(1, 2).data(Qt::ToolTipRole).toString();
        QVERIFY(vide.contains(QStringLiteral("Aucune")));

        // La categorie systeme explique pourquoi elle est intouchable.
        const QString systeme = modele->index(2, 0).data(Qt::ToolTipRole).toString();
        QVERIFY(systeme.contains(QStringLiteral("système")));
    }

    void categorie_a_et_ligne_de_id_se_repondent()
    {
        QScopedPointer<ModeleCategories> modele(modele_rempli(nullptr));

        QCOMPARE(modele->categorie_a(1).nom, QStringLiteral("Transport"));
        QCOMPARE(modele->ligne_de_id(9), 2);
        QCOMPARE(modele->ligne_de_id(9999), -1);
        // Hors bornes : une categorie d'identifiant 0, jamais un plantage.
        QCOMPARE(modele->categorie_a(-1).id, 0);
        QCOMPARE(modele->categorie_a(3).id, 0);
        QCOMPARE(modele->index(9, 0).data().toString(), QString());
    }

    void definir_remplace_tout_et_vide_la_liste()
    {
        QScopedPointer<ModeleCategories> modele(modele_rempli(nullptr));
        QCOMPARE(modele->rowCount(), 3);

        modele->definir(QList<Categorie>(), QHash<int, int>());
        QCOMPARE(modele->rowCount(), 0);
        QCOMPARE(modele->ligne_de_id(1), -1);
    }
};

DECLARER_TEST(TestModeleCategories)
#include "test_modele_categories.moc"
