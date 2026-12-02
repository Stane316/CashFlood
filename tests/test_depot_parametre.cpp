// ----------------------------------------------------------------------------
// test_depot_parametre.cpp
// Rôle    : cas de test de DepotParametre (M5, étape R1).
// Auteur  : Stane   Date : 01/12/2026
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QSqlQuery>

#include "core/donnees/depot_parametre.h"
#include "core/donnees/gestionnaire_base.h"
#include "registre_tests.h"

class TestDepotParametre : public QObject
{
    Q_OBJECT

private:
    GestionnaireBase m_gestionnaire;

    // Compte les lignes de la table "parametres" (le QSqlQuery meurt en sortie de fonction).
    qint64 nombre_de_lignes()
    {
        QSqlQuery requete(m_gestionnaire.base());
        if (!requete.exec(QStringLiteral("SELECT COUNT(*) FROM parametres")) || !requete.next())
            return -1;
        return requete.value(0).toLongLong();
    }

private slots:
    // Base neuve avant chaque test : aucun test ne depend du precedent.
    void init()
    {
        QVERIFY(m_gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
    }

    void cleanup()
    {
        m_gestionnaire.fermer();
    }

    void cle_absente_donne_la_valeur_par_defaut()
    {
        DepotParametre depot(&m_gestionnaire);
        QCOMPARE(depot.valeur(QStringLiteral("inconnue"), QStringLiteral("7")), QStringLiteral("7"));
    }

    void sans_valeur_par_defaut_on_obtient_un_texte_vide()
    {
        DepotParametre depot(&m_gestionnaire);
        QVERIFY(depot.valeur(QStringLiteral("inconnue")).isEmpty());
    }

    void definir_puis_lire()
    {
        DepotParametre depot(&m_gestionnaire);
        QVERIFY(depot.definir(QStringLiteral("jour_debut_mois"), QStringLiteral("15")));
        QCOMPARE(depot.valeur(QStringLiteral("jour_debut_mois"), QStringLiteral("1")),
                 QStringLiteral("15"));
    }

    void definir_deux_fois_remplace_sans_creer_de_doublon()
    {
        DepotParametre depot(&m_gestionnaire);
        QVERIFY(depot.definir(QStringLiteral("a"), QStringLiteral("1")));
        QVERIFY(depot.definir(QStringLiteral("a"), QStringLiteral("2")));
        QCOMPARE(depot.valeur(QStringLiteral("a")), QStringLiteral("2"));
        QCOMPARE(nombre_de_lignes(), qint64(1));
    }

    void une_apostrophe_dans_la_valeur_est_conservee()
    {
        // Requete preparee : l'apostrophe ne casse pas le SQL (RT-05).
        DepotParametre depot(&m_gestionnaire);
        QVERIFY(depot.definir(QStringLiteral("nom"), QStringLiteral("l'ami")));
        QCOMPARE(depot.valeur(QStringLiteral("nom")), QStringLiteral("l'ami"));
    }
    void definir_accepte_une_valeur_vide()
    {
        // Defaut M5-1 : une QString nulle etait liee en NULL sur une colonne NOT NULL, donc
        // l'ecriture echouait (definir() renvoyait false) au lieu d'enregistrer une valeur vide.
        DepotParametre depot(&m_gestionnaire);

        QVERIFY(depot.definir(QStringLiteral("vide"), QString()));
        QCOMPARE(depot.valeur(QStringLiteral("vide"), QStringLiteral("defaut")), QString());

        QVERIFY(depot.definir(QStringLiteral("vide"), QStringLiteral("rempli")));
        QCOMPARE(depot.valeur(QStringLiteral("vide")), QStringLiteral("rempli"));

        QVERIFY(depot.definir(QStringLiteral("vide"), QString()));
        QCOMPARE(depot.valeur(QStringLiteral("vide"), QStringLiteral("defaut")), QString());
    }

};

DECLARER_TEST(TestDepotParametre)
#include "test_depot_parametre.moc"
