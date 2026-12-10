// ----------------------------------------------------------------------------
// test_importateur_csv.cpp
// Tests du parseur CSV S14. Les validations métier et l'écriture sont testées séparément.
// ----------------------------------------------------------------------------
#include <QtTest>

#include "bonus/import_csv/parseur_csv.h"
#include "registre_tests.h"

class TestImportateurCsv : public QObject
{
    Q_OBJECT
private:
    QByteArray en_tete() const
    {
        return QStringLiteral("Date;Type;Catégorie;Compte;Montant;Description").toUtf8();
    }

private slots:
    void export_minimal_est_accepte()
    {
        const ImportCsv::ResultatAnalyse r = ImportCsv::analyser(
            en_tete() + "\n2026-11-30;Dépense;Transport;Wave;1200;Moto\n");
        QVERIFY(r.est_valide);
        QCOMPARE(r.enregistrements.size(), 2);
        QCOMPARE(r.enregistrements.at(1).champs.at(2), QStringLiteral("Transport"));
        QCOMPARE(r.enregistrements.at(1).champs.at(4), QStringLiteral("1200"));
    }

    void bom_utf8_initial_est_retire()
    {
        const QByteArray bom("\xEF\xBB\xBF", 3);
        const ImportCsv::ResultatAnalyse r = ImportCsv::analyser(
            bom + en_tete() + "\n2026-11-30;Revenu;Divers;Wave;10;Salaire");
        QVERIFY(r.est_valide);
        QCOMPARE(r.enregistrements.first().champs.first(), QStringLiteral("Date"));
    }

    void crlf_est_accepte()
    {
        const ImportCsv::ResultatAnalyse r = ImportCsv::analyser(
            en_tete() + "\r\n2026-11-30;Revenu;Divers;Wave;10;Salaire\r\n");
        QVERIFY(r.est_valide);
        QCOMPARE(r.enregistrements.size(), 2);
    }

    void point_virgule_dans_champ_cite()
    {
        const ImportCsv::ResultatAnalyse r = ImportCsv::analyser(
            en_tete() + "\n2026-11-30;Dépense;Divers;Wave;10;\"Pain; lait\"");
        QVERIFY(r.est_valide);
        QCOMPARE(r.enregistrements.at(1).champs.last(), QStringLiteral("Pain; lait"));
    }

    void guillemet_double_est_decode()
    {
        const ImportCsv::ResultatAnalyse r = ImportCsv::analyser(
            en_tete() + "\n2026-11-30;Dépense;Divers;Wave;10;\"Il dit \"\"oui\"\"\"");
        QVERIFY(r.est_valide);
        QCOMPARE(r.enregistrements.at(1).champs.last(), QStringLiteral("Il dit \"oui\""));
    }

    void saut_de_ligne_dans_champ_cite_est_preserve()
    {
        const ImportCsv::ResultatAnalyse r = ImportCsv::analyser(
            en_tete() + "\n2026-11-30;Dépense;Divers;Wave;10;\"ligne 1\r\nligne 2\"");
        QVERIFY(r.est_valide);
        QCOMPARE(r.enregistrements.size(), 2);
        QCOMPARE(r.enregistrements.at(1).champs.last(), QStringLiteral("ligne 1\r\nligne 2"));
    }

    void dernier_enregistrement_sans_retour_est_accepte()
    {
        const ImportCsv::ResultatAnalyse r = ImportCsv::analyser(
            en_tete() + "\n2026-11-30;Revenu;Divers;Wave;10;Salaire");
        QVERIFY(r.est_valide);
        QCOMPARE(r.enregistrements.size(), 2);
    }

    void retour_final_ne_cree_pas_de_ligne_vide()
    {
        const ImportCsv::ResultatAnalyse r = ImportCsv::analyser(
            en_tete() + "\n2026-11-30;Revenu;Divers;Wave;10;Salaire\n");
        QVERIFY(r.est_valide);
        QCOMPARE(r.enregistrements.size(), 2);
    }

    void fichier_vide_est_refuse()
    {
        const ImportCsv::ResultatAnalyse r = ImportCsv::analyser(QByteArray());
        QVERIFY(!r.est_valide);
        QVERIFY(!r.erreurs.isEmpty());
    }

    void mauvais_entete_est_refuse()
    {
        const ImportCsv::ResultatAnalyse r = ImportCsv::analyser(
            QByteArray("Date,Type,Category,Account,Amount,Description\n"));
        QVERIFY(!r.est_valide);
        QCOMPARE(r.erreurs.first().numero, 1);
    }

    void mauvais_nombre_de_colonnes_est_signale()
    {
        const ImportCsv::ResultatAnalyse r = ImportCsv::analyser(
            en_tete() + "\n2026-11-30;Revenu;Divers;Wave;10");
        QVERIFY(!r.est_valide);
        QCOMPARE(r.erreurs.first().numero, 2);
    }

    void guillemet_non_ferme_est_refuse()
    {
        const ImportCsv::ResultatAnalyse r = ImportCsv::analyser(
            en_tete() + "\n2026-11-30;Revenu;Divers;Wave;10;\"incomplet");
        QVERIFY(!r.est_valide);
        QVERIFY(r.erreurs.first().message.contains(QStringLiteral("non terminé")));
    }

    void guillemet_dans_champ_non_cite_est_refuse()
    {
        const ImportCsv::ResultatAnalyse r = ImportCsv::analyser(
            en_tete() + "\n2026-11-30;Revenu;Divers;Wave;10;mal\"forme");
        QVERIFY(!r.est_valide);
    }

    void texte_apres_guillemet_fermant_est_refuse()
    {
        const ImportCsv::ResultatAnalyse r = ImportCsv::analyser(
            en_tete() + "\n2026-11-30;Revenu;Divers;Wave;10;\"ok\"x");
        QVERIFY(!r.est_valide);
    }

    void utf8_invalide_est_refuse_sans_remplacement()
    {
        QByteArray contenu = en_tete() + "\n2026-11-30;Revenu;Divers;Wave;10;";
        contenu.append(char(0xC3));
        contenu.append(char(0x28));
        const ImportCsv::ResultatAnalyse r = ImportCsv::analyser(contenu);
        QVERIFY(!r.est_valide);
        QVERIFY(r.erreurs.first().message.contains(QStringLiteral("UTF-8")));
    }

    void mauvaises_lignes_sont_rapportees_sans_masquer_les_suivantes()
    {
        const ImportCsv::ResultatAnalyse r = ImportCsv::analyser(
            en_tete() + "\n2026-11-30;Revenu;Divers;Wave;10;ok\n"
                       "2026-11-30;Revenu;Divers;Wave;10\n"
                       "2026-11-30;Revenu;Divers;Wave;11;ok");
        QVERIFY(!r.est_valide);
        QCOMPARE(r.enregistrements.size(), 4);
        QCOMPARE(r.erreurs.size(), 1);
        QCOMPARE(r.erreurs.first().numero, 3);
    }
};

DECLARER_TEST(TestImportateurCsv)
#include "test_importateur_csv.moc"
