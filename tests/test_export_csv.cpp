// ----------------------------------------------------------------------------
// test_export_csv.cpp
// Rôle    : les cinq cas de l'export CSV (BO-2, S10).
// Module  : BO-2 (export CSV), src/bonus/   Exigences : BO-2/EX-1 a EX-5.
// Fiche   : Travaux/BONUS/FICHE_BO2_EXPORT_CSV.md   Auteur : Stane   Date : 08/12/2026
//
// Ce que ces cas vérifient, et pourquoi ils existent :
//   Un CSV se casse silencieusement. Un point-virgule dans une description décale les colonnes,
//   un accent sans BOM devient illisible dans Excel, et une liste vide produit un fichier qui
//   a l'air valide. Aucun de ces trois défauts ne se voit à l'écran : ils ne se voient qu'à
//   l'ouverture du fichier, chez l'utilisateur. Ils sont donc ici, sur le TEXTE produit.
// ----------------------------------------------------------------------------
#include <QtTest>

#include <QFile>
#include <QTemporaryDir>

// S10a : le module a son adresse d'architecture, src/bonus/export_csv/. L'include suit :
// bonus.pri ajoute $$PWD au chemin de recherche, donc « export_csv.h » suffit.
#include "export_csv.h"
#include "registre_tests.h"

class TestExportCsv : public QObject
{
    Q_OBJECT

private:
    static Transaction operation(const QDate &date, TypeTransaction type, qint64 montant,
                                 int compte, int categorie, const QString &description)
    {
        Transaction t;
        t.date_operation = date;
        t.type = type;
        t.montant = montant;
        t.compte_id = compte;
        t.categorie_id = categorie;
        t.description = description;
        return t;
    }

private slots:
    // 1. L'en-tete : les six colonnes, dans l'ordre, separees par des points-virgules.
    void l_entete_a_six_colonnes()
    {
        QCOMPARE(ExportCsv::en_tete(),
                 QStringLiteral("Date;Type;Catégorie;Compte;Montant;Description"));

        // Et le fichier d'une seule operation commence bien par cet en-tete.
        const QString texte = ExportCsv::en_texte(
            QList<Transaction>() << operation(QDate(2026, 12, 5), TypeTransaction::depense, 1500,
                                              1, 2, QStringLiteral("Pain")));
        QVERIFY(texte.contains(QStringLiteral("Date;Type;Catégorie;Compte;Montant;Description\n")));
    }

    // 2. L'echappement : « ; », guillemets et retours a la ligne ne cassent pas la ligne.
    void un_point_virgule_ou_un_guillemet_ne_casse_pas_la_ligne()
    {
        QCOMPARE(ExportCsv::proteger(QStringLiteral("Pain ; lait")),
                 QStringLiteral("\"Pain ; lait\""));
        // Le guillemet se DOUBLE a l'interieur des guillemets (RFC 4180)...
        QCOMPARE(ExportCsv::proteger(QStringLiteral("Le \"bon\" pain")),
                 QStringLiteral("\"Le \"\"bon\"\" pain\""));
        // ... et un champ sans caractere special reste nu.
        QCOMPARE(ExportCsv::proteger(QStringLiteral("Courses")), QStringLiteral("Courses"));

        // La ligne complete : la description protegee ne decale pas les colonnes.
        const QString texte = ExportCsv::en_texte(
            QList<Transaction>()
            << operation(QDate(2026, 12, 5), TypeTransaction::depense, 1500, 1, 2,
                         QStringLiteral("Café ; croissants")));
        QVERIFY2(texte.contains(QStringLiteral("\"Café ; croissants\"")),
                 qPrintable(texte));
        // La ligne de donnees, MOT POUR MOT : six champs, donc cinq separateurs, et le
        // point-virgule de la description reste a l'interieur de ses guillemets. Compter les
        // « ; » ne prouverait rien (il y en a six, dont celui du texte libre) : on compare.
        const QStringList lignes = texte.split(QLatin1Char('\n'));
        QVERIFY(lignes.size() >= 2);
        QCOMPARE(lignes.at(1),
                 QStringLiteral("2026-12-05;Dépense;;;1500;\"Café ; croissants\""));
    }

    // 3. Les accents : BOM en tete, et tout le reste en UTF-8.
    void le_fichier_commence_par_le_bom_et_garde_les_accents()
    {
        const QString texte = ExportCsv::en_texte(
            QList<Transaction>()
            << operation(QDate(2026, 12, 5), TypeTransaction::revenu, 250000, 1, 1,
                         QStringLiteral("Salaire d'Élise")));

        // Le texte commence par l'en-tete : le BOM n'appartient pas au TEXTE (Qt le supprime
        // a la lecture, le porter dans la QString donnerait deux BOM dans le fichier).
        QVERIFY(texte.startsWith(QStringLiteral("Date;Type")));
        // Il appartient au FICHIER, et c'est ce qu'Excel lit : on l'ecrit pour de vrai.
        QTemporaryDir dossier;
        QVERIFY(dossier.isValid());
        const QString chemin = dossier.filePath(QStringLiteral("bom.csv"));
        QVERIFY(ExportCsv::ecrire(QList<Transaction>()
                                      << operation(QDate(2026, 12, 5), TypeTransaction::revenu,
                                                   250000, 1, 1, QStringLiteral("Salaire")),
                                  chemin)
                    .est_succes());
        QFile fichier(chemin);
        QVERIFY(fichier.open(QIODevice::ReadOnly));
        const QByteArray octets = fichier.readAll();
        fichier.close();
        QVERIFY2(octets.startsWith("\xEF\xBB\xBF"), "les trois octets du BOM doivent ouvrir le fichier");
        // Accents et apostrophes typographiques traversent intacts.
        QVERIFY2(texte.contains(QStringLiteral("Élise")), qPrintable(texte));
        QVERIFY(texte.contains(QStringLiteral("Revenu;")));
    }

    // 4. La liste vide : un refus explicite, et aucun fichier laisse derriere.
    void une_liste_vide_est_refusee_sans_creer_de_fichier()
    {
        QTemporaryDir dossier;
        QVERIFY(dossier.isValid());
        const QString chemin = dossier.filePath(QStringLiteral("vide.csv"));

        const Resultat resultat = ExportCsv::ecrire(QList<Transaction>(), chemin);
        QVERIFY(!resultat.est_succes());
        QVERIFY2(resultat.message().contains(QStringLiteral("aucune opération")),
                 qPrintable(resultat.message()));
        QVERIFY2(!QFile::exists(chemin), "aucun fichier ne doit etre cree");

        // Le texte, lui, reste defini : en-tete seule (utile a l'aperçu, jamais ecrit).
        const QString texte = ExportCsv::en_texte(QList<Transaction>());
        QCOMPARE(texte, ExportCsv::en_tete() + QLatin1Char('\n'));
    }

    // 5. L'ordre : celui de la liste recue, sans tri cache ni inversion.
    void l_ordre_des_lignes_est_celui_de_la_liste()
    {
        QTemporaryDir dossier;
        QVERIFY(dossier.isValid());
        const QString chemin = dossier.filePath(QStringLiteral("export.csv"));

        // Volontairement dans le desordre des dates : si le module triait, ce cas echouerait.
        QList<Transaction> operations;
        operations << operation(QDate(2026, 12, 1), TypeTransaction::depense, 300, 1, 1,
                                QStringLiteral("Troisieme"))
                   << operation(QDate(2026, 12, 9), TypeTransaction::revenu, 900, 1, 1,
                                QStringLiteral("Premiere"))
                   << operation(QDate(2026, 12, 4), TypeTransaction::depense, 700, 1, 1,
                                QStringLiteral("Deuxieme"));

        QHash<int, QString> comptes;
        comptes.insert(1, QStringLiteral("Courant"));
        QHash<int, QString> categories;
        categories.insert(1, QStringLiteral("Alimentation"));

        // 5 bis : le fichier ecrit contient le BOM, l'en-tete, les trois lignes dans l'ordre,
        // et les noms du compte et de la categorie.
        const Resultat resultat = ExportCsv::ecrire(operations, chemin, comptes, categories);
        QVERIFY2(resultat.est_succes(), qPrintable(resultat.message()));

        QFile fichier(chemin);
        QVERIFY(fichier.open(QIODevice::ReadOnly));
        const QByteArray octets = fichier.readAll();
        fichier.close();

        QVERIFY(octets.startsWith("\xEF\xBB\xBF"));
        const QString texte = QString::fromUtf8(octets.mid(3));
        // Mesure du 08/12 : l'option SkipEmptyParts n'existe pas sous le meme nom d'un Qt a
        // l'autre (QString::SkipEmptyParts en 5.12, Qt::SkipEmptyParts a partir de 5.14). Le
        // poste de l'un des membres du binome est en Qt 5.12 : "Qt::SkipEmptyParts" y casse la
        // compilation de tout le projet de tests. Meme remede que dans texte_recherche.cpp :
        // on decoupe sans option et on ecarte les morceaux vides soi-meme.
        QStringList lignes;
        for (const QString &ligne : texte.split(QLatin1Char('\n'))) {
            if (!ligne.isEmpty()) {
                lignes.append(ligne);
            }
        }
        QCOMPARE(lignes.size(), 4); // en-tete + 3
        QCOMPARE(lignes.at(0), ExportCsv::en_tete());
        QVERIFY(lignes.at(1).startsWith(QStringLiteral("2026-12-01;Dépense;Alimentation;Courant;300")));
        QVERIFY(lignes.at(2).startsWith(QStringLiteral("2026-12-09;Revenu;Alimentation;Courant;900")));
        QVERIFY(lignes.at(3).startsWith(QStringLiteral("2026-12-04;Dépense;Alimentation;Courant;700")));
    }
};

DECLARER_TEST(TestExportCsv)
#include "test_export_csv.moc"
