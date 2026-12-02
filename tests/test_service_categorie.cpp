// ----------------------------------------------------------------------------
// test_service_categorie.cpp
// Rôle    : cas de test de ServiceCategorie (M3, étapes S1, S2, S3 et S6).
// Auteur  : Stane   Date : 01/12/2026
// Remarque: les étapes S4 (réaffectation), S5 (atomicité) et S7 (budgets) ne sont pas testées
//           ici : elles attendent DepotTransaction (M4-D) et DepotBudget (M5-D). Les cas
//           marqués « S4 » dans la fiche viendront s'ajouter à ce fichier à ce moment-là.
// ----------------------------------------------------------------------------
#include <QtTest>

#include "core/donnees/depot_categorie.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/services/service_categorie.h"
#include "registre_tests.h"

class TestServiceCategorie : public QObject
{
    Q_OBJECT

private:
    GestionnaireBase m_gestionnaire;
    DepotCategorie *m_depot = nullptr;
    ServiceCategorie *m_service = nullptr;

    // Retrouve une categorie par son nom, ou une valeur d'identifiant 0.
    Categorie par_nom(const QString &nom)
    {
        const QList<Categorie> toutes = m_service->lister();
        for (const Categorie &categorie : toutes) {
            if (categorie.nom == nom)
                return categorie;
        }
        return Categorie();
    }

private slots:
    void init()
    {
        QVERIFY(m_gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        m_depot = new DepotCategorie(&m_gestionnaire);
        m_service = new ServiceCategorie(m_depot);
    }

    void cleanup()
    {
        delete m_service;      // detruit avant le depot, qui est pret, jamais possede
        m_service = nullptr;
        delete m_depot;
        m_depot = nullptr;
        m_gestionnaire.fermer();
    }

    // ------------------------------------------------------------------ etat de depart

    void les_neuf_categories_par_defaut_sont_la()
    {
        const QList<Categorie> toutes = m_service->lister();
        QCOMPARE(toutes.size(), 9);
        QVERIFY(m_service->divers().id != 0);
        QVERIFY(m_service->divers().est_systeme);
    }

    // ------------------------------------------------------------------ S1 : creer

    void creer_retire_les_espaces_de_debut_et_de_fin()
    {
        const Resultat resultat = m_service->creer(QStringLiteral(" Abonnements "));
        QVERIFY(resultat.est_succes());
        QVERIFY(resultat.id_cree() > 0);
        QVERIFY(par_nom(QStringLiteral("Abonnements")).id == resultat.id_cree());
    }

    void creer_une_categorie_la_fait_apparaitre_dans_la_liste_et_elle_n_est_pas_systeme()
    {
        QCOMPARE(m_service->lister().size(), 9);
        QVERIFY(m_service->creer(QStringLiteral("Abonnements")).est_succes());
        QCOMPARE(m_service->lister().size(), 10);
        QVERIFY(!par_nom(QStringLiteral("Abonnements")).est_systeme);
    }

    void creer_refuse_un_nom_vide_ou_fait_d_espaces()
    {
        QVERIFY(!m_service->creer(QString()).est_succes());
        QVERIFY(!m_service->creer(QStringLiteral("   ")).est_succes());
        QVERIFY(!m_service->creer(QStringLiteral("\t\n")).est_succes());
        QCOMPARE(m_service->lister().size(), 9);   // rien n'a ete cree
    }

    void creer_accepte_quarante_caracteres_et_refuse_le_quarante_et_unieme()
    {
        const QString quarante = QString(40, QLatin1Char('a'));
        const QString quarante_et_un = QString(41, QLatin1Char('a'));

        QVERIFY(m_service->creer(quarante).est_succes());
        const Resultat trop_long = m_service->creer(quarante_et_un);
        QVERIFY(!trop_long.est_succes());
        QVERIFY(trop_long.message().contains(QStringLiteral("40")));
        QCOMPARE(m_service->lister().size(), 10);  // seule la bonne a ete creee
    }

    void creer_refuse_un_nom_deja_pris_sans_tenir_compte_de_la_casse()
    {
        // RM-K1 : « TRANSPORT » est le meme nom que « Transport ».
        const Resultat resultat = m_service->creer(QStringLiteral("TRANSPORT"));
        QVERIFY(!resultat.est_succes());
        QVERIFY(resultat.message().contains(QStringLiteral("existe déjà")));
        QCOMPARE(m_service->lister().size(), 9);
    }

    void creer_refuse_un_nom_deja_pris_sans_tenir_compte_des_accents()
    {
        // « éducation » et « Éducation » : SQLite (COLLATE NOCASE) ne saurait pas le voir.
        QVERIFY(!m_service->creer(QStringLiteral("éducation")).est_succes());
        QVERIFY(!m_service->creer(QStringLiteral("EDUCATION")).est_succes());
        QVERIFY(!m_service->creer(QStringLiteral("Education")).est_succes());
        QCOMPARE(m_service->lister().size(), 9);
    }

    void creer_deux_fois_le_meme_nom_echoue_la_seconde_fois()
    {
        QVERIFY(m_service->creer(QStringLiteral("Abonnements")).est_succes());
        QVERIFY(!m_service->creer(QStringLiteral("Abonnements")).est_succes());
        QCOMPARE(m_service->lister().size(), 10);
    }

    // ------------------------------------------------------------------ S2 : renommer

    void renommer_change_le_nom()
    {
        const int id = par_nom(QStringLiteral("Transport")).id;
        QVERIFY(m_service->renommer(id, QStringLiteral("Déplacements")).est_succes());
        QVERIFY(par_nom(QStringLiteral("Déplacements")).id == id);
        QVERIFY(par_nom(QStringLiteral("Transport")).id == 0);
    }

    void renommer_refuse_la_categorie_systeme()
    {
        const Resultat resultat = m_service->renommer(m_service->divers().id,
                                                      QStringLiteral("Autre"));
        QVERIFY(!resultat.est_succes());
        QVERIFY(resultat.message().contains(QStringLiteral("Divers")));
        QCOMPARE(par_nom(QStringLiteral("Divers")).nom, QStringLiteral("Divers"));
    }

    void renommer_accepte_de_changer_la_casse_de_son_propre_nom()
    {
        // Piege 4 : sans ignorer_id, la categorie se verrait elle-meme et refuserait.
        const int id = par_nom(QStringLiteral("Transport")).id;
        QVERIFY(m_service->renommer(id, QStringLiteral("transport")).est_succes());
        QCOMPARE(par_nom(QStringLiteral("transport")).id, id);
    }

    void renommer_refuse_le_nom_d_une_autre_categorie()
    {
        const int id = par_nom(QStringLiteral("Loisirs")).id;
        QVERIFY(!m_service->renommer(id, QStringLiteral("Transport")).est_succes());
        QCOMPARE(par_nom(QStringLiteral("Loisirs")).id, id);   // inchangee
    }

    void renommer_refuse_un_identifiant_inconnu()
    {
        const Resultat resultat = m_service->renommer(9999, QStringLiteral("Fantome"));
        QVERIFY(!resultat.est_succes());
        QVERIFY(resultat.message().contains(QStringLiteral("n'existe plus")));
    }

    void renommer_applique_rm_k1_au_nom_nouveau()
    {
        const int id = par_nom(QStringLiteral("Loisirs")).id;
        QVERIFY(!m_service->renommer(id, QStringLiteral("  ")).est_succes());
        QVERIFY(!m_service->renommer(id, QString(41, QLatin1Char('b'))).est_succes());
        QCOMPARE(par_nom(QStringLiteral("Loisirs")).id, id);
    }

    // ------------------------------------------------------------------ S3 : supprimer

    void supprimer_une_categorie_sans_transaction_reussit()
    {
        const int id = par_nom(QStringLiteral("Loisirs")).id;
        QVERIFY(m_service->supprimer(id).est_succes());
        QCOMPARE(m_service->lister().size(), 8);
        QVERIFY(par_nom(QStringLiteral("Loisirs")).id == 0);
    }

    void supprimer_refuse_la_categorie_systeme()
    {
        const Resultat resultat = m_service->supprimer(m_service->divers().id);
        QVERIFY(!resultat.est_succes());
        QVERIFY(resultat.message().contains(QStringLiteral("Divers")));
        QCOMPARE(m_service->lister().size(), 9);
    }

    void supprimer_refuse_un_identifiant_inconnu()
    {
        const Resultat resultat = m_service->supprimer(4242);
        QVERIFY(!resultat.est_succes());
        QVERIFY(resultat.message().contains(QStringLiteral("n'existe plus")));
        QCOMPARE(m_service->lister().size(), 9);
    }

    void une_categorie_creee_puis_supprimee_ramene_la_liste_a_neuf()
    {
        const Resultat creation = m_service->creer(QStringLiteral("Abonnements"));
        QVERIFY(creation.est_succes());
        QCOMPARE(m_service->lister().size(), 10);
        QVERIFY(m_service->supprimer(creation.id_cree()).est_succes());
        QCOMPARE(m_service->lister().size(), 9);
    }

    // ------------------------------------------------------------------ S6 : signal

    void le_signal_part_apres_chaque_succes_et_jamais_apres_un_echec()
    {
        QSignalSpy espion(m_service, &ServiceCategorie::categories_modifiees);
        QCOMPARE(espion.count(), 0);

        // Trois echecs : aucun signal.
        QVERIFY(!m_service->creer(QString()).est_succes());
        QVERIFY(!m_service->creer(QStringLiteral("TRANSPORT")).est_succes());
        QVERIFY(!m_service->supprimer(m_service->divers().id).est_succes());
        QCOMPARE(espion.count(), 0);

        // Un succes a la creation, un au renommage, un a la suppression : trois signaux.
        const Resultat creation = m_service->creer(QStringLiteral("Abonnements"));
        QVERIFY(creation.est_succes());
        QCOMPARE(espion.count(), 1);

        QVERIFY(m_service->renommer(creation.id_cree(), QStringLiteral("Abonnements divers")).est_succes());
        QCOMPARE(espion.count(), 2);

        QVERIFY(m_service->supprimer(creation.id_cree()).est_succes());
        QCOMPARE(espion.count(), 3);
    }
};

DECLARER_TEST(TestServiceCategorie)
#include "test_service_categorie.moc"
