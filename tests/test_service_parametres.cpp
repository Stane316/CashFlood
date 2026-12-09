// ----------------------------------------------------------------------------
// test_service_parametres.cpp
// Rôle    : cas de test de ServiceParametres (M5, étape R2).
// Auteur  : Stane   Date : 01/12/2026
// ----------------------------------------------------------------------------
#include <QtTest>

#include "core/donnees/depot_parametre.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/services/service_parametres.h"
#include "registre_tests.h"

class TestServiceParametres : public QObject
{
    Q_OBJECT

private:
    GestionnaireBase m_gestionnaire;

private slots:
    void init()
    {
        QVERIFY(m_gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
    }

    void cleanup()
    {
        m_gestionnaire.fermer();
    }

    void le_jour_par_defaut_est_le_premier()
    {
        DepotParametre depot(&m_gestionnaire);
        ServiceParametres service(&depot);
        QCOMPARE(service.jour_debut_mois(), 1);
    }

    void definir_puis_relire()
    {
        DepotParametre depot(&m_gestionnaire);
        ServiceParametres service(&depot);
        QVERIFY(service.definir_jour_debut_mois(15).est_succes());
        QCOMPARE(service.jour_debut_mois(), 15);
    }

    void les_deux_bornes_sont_acceptees()
    {
        DepotParametre depot(&m_gestionnaire);
        ServiceParametres service(&depot);
        QVERIFY(service.definir_jour_debut_mois(1).est_succes());
        QVERIFY(service.definir_jour_debut_mois(28).est_succes());
        QCOMPARE(service.jour_debut_mois(), 28);
    }

    void hors_bornes_refuse_et_ne_change_rien()
    {
        DepotParametre depot(&m_gestionnaire);
        ServiceParametres service(&depot);
        QVERIFY(service.definir_jour_debut_mois(10).est_succes());
        QVERIFY(!service.definir_jour_debut_mois(0).est_succes());
        QVERIFY(!service.definir_jour_debut_mois(29).est_succes());
        QVERIFY(!service.definir_jour_debut_mois(-3).est_succes());
        QCOMPARE(service.jour_debut_mois(), 10);
    }

    void une_valeur_abimee_en_base_donne_le_premier_jour()
    {
        DepotParametre depot(&m_gestionnaire);
        ServiceParametres service(&depot);
        QVERIFY(depot.definir(QStringLiteral("jour_debut_mois"), QStringLiteral("abc")));
        QCOMPARE(service.jour_debut_mois(), 1);
        // Juste au-dessus de la borne, et zero : les cas ou une erreur de comparaison se cache.
        QVERIFY(depot.definir(QStringLiteral("jour_debut_mois"), QStringLiteral("29")));
        QCOMPARE(service.jour_debut_mois(), 1);
        QVERIFY(depot.definir(QStringLiteral("jour_debut_mois"), QStringLiteral("0")));
        QCOMPARE(service.jour_debut_mois(), 1);
        QVERIFY(depot.definir(QStringLiteral("jour_debut_mois"), QStringLiteral("99")));
        QCOMPARE(service.jour_debut_mois(), 1);
    }

    // BO-4 (10/12) : le mode d'affichage (0 clair, 1 sombre). Ces cas verrouillent la seule
    // regle qui compte : le produit s'ouvre TOUJOURS, et en clair s'il ne comprend pas la
    // valeur enregistree. Une preference d'affichage ne doit jamais empecher le demarrage.
    void le_mode_par_defaut_est_le_clair()
    {
        DepotParametre depot(&m_gestionnaire);
        ServiceParametres service(&depot);
        QCOMPARE(service.mode_affichage(), int(ServiceParametres::MODE_CLAIR));
    }

    void le_mode_sombre_s_enregistre_et_se_relit()
    {
        DepotParametre depot(&m_gestionnaire);
        ServiceParametres service(&depot);
        QVERIFY(service.definir_mode_affichage(ServiceParametres::MODE_SOMBRE).est_succes());
        QCOMPARE(service.mode_affichage(), int(ServiceParametres::MODE_SOMBRE));
        QVERIFY(service.definir_mode_affichage(ServiceParametres::MODE_CLAIR).est_succes());
        QCOMPARE(service.mode_affichage(), int(ServiceParametres::MODE_CLAIR));
    }

    void une_valeur_de_mode_abimee_donne_le_clair()
    {
        DepotParametre depot(&m_gestionnaire);
        ServiceParametres service(&depot);
        QVERIFY(depot.definir(QStringLiteral("mode_affichage"), QStringLiteral("sombre !!")));
        QCOMPARE(service.mode_affichage(), int(ServiceParametres::MODE_CLAIR));
        QVERIFY(depot.definir(QStringLiteral("mode_affichage"), QStringLiteral("7")));
        QCOMPARE(service.mode_affichage(), int(ServiceParametres::MODE_CLAIR));
    }

    void un_mode_inconnu_est_refuse_et_ne_change_rien()
    {
        DepotParametre depot(&m_gestionnaire);
        ServiceParametres service(&depot);
        QVERIFY(service.definir_mode_affichage(ServiceParametres::MODE_SOMBRE).est_succes());
        QVERIFY(!service.definir_mode_affichage(2).est_succes());
        QVERIFY(!service.definir_mode_affichage(-1).est_succes());
        QCOMPARE(service.mode_affichage(), int(ServiceParametres::MODE_SOMBRE));
    }

    void le_signal_part_apres_un_succes_et_jamais_apres_un_echec()
    {
        DepotParametre depot(&m_gestionnaire);
        ServiceParametres service(&depot);
        QSignalSpy espion(&service, &ServiceParametres::parametres_modifies);
        QVERIFY(!service.definir_jour_debut_mois(40).est_succes());
        QCOMPARE(espion.count(), 0);
        QVERIFY(service.definir_jour_debut_mois(5).est_succes());
        QCOMPARE(espion.count(), 1);
    }

    void premier_lancement_defaut_ecriture_et_reinitialisation()
    {
        DepotParametre depot(&m_gestionnaire);
        ServiceParametres service(&depot);
        QVERIFY(!service.premier_lancement_fait());
        QVERIFY(service.definir_premier_lancement_fait(true).est_succes());
        QVERIFY(service.premier_lancement_fait());
        const int version = m_gestionnaire.version_schema();
        QVERIFY(m_gestionnaire.vider_donnees().est_succes());
        QVERIFY(service.premier_lancement_fait());
        QCOMPARE(m_gestionnaire.version_schema(), version);
        QVERIFY(service.definir_premier_lancement_fait(false).est_succes());
        QVERIFY(!service.premier_lancement_fait());
    }

    void le_message_d_erreur_cite_les_bornes()
    {
        DepotParametre depot(&m_gestionnaire);
        ServiceParametres service(&depot);
        const QString message = service.definir_jour_debut_mois(30).message();
        QVERIFY(message.contains(QStringLiteral("1")));
        QVERIFY(message.contains(QStringLiteral("28")));
    }
};

DECLARER_TEST(TestServiceParametres)
#include "test_service_parametres.moc"
