// ----------------------------------------------------------------------------
// test_depot_budget.cpp
// Rôle    : vérifie l'étage D de M5 (DepotBudget), étapes D1 et D2.
// Module  : M5 (budgets et réglages)   Exigences : EX-B2 · EX-B4 · RM-B2
// Auteur  : Fulbert                     Date : 03/12/2026
// Remarque: base « :memory: » à chaque test : aucun fichier partagé. Les règles métier
//           (RM-B1) ne sont PAS testées ici : elles appartiennent à ServiceBudget.
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QSqlQuery>

#include "core/donnees/depot_budget.h"
#include "core/donnees/gestionnaire_base.h"
#include "registre_tests.h"

// Les catégories par défaut ont les identifiants 1 à 9 sur une base neuve :
// 1 = Alimentation, 2 = Transport, 3 = Logement, 9 = Divers.
class TestDepotBudget : public QObject
{
    Q_OBJECT

private:
    GestionnaireBase m_gestionnaire;

    qint64 compter(const QString &table)
    {
        QSqlQuery requete(m_gestionnaire.base());
        if (!requete.exec(QStringLiteral("SELECT COUNT(*) FROM ") + table) || !requete.next()) {
            return -1;
        }
        return requete.value(0).toLongLong();
    }

    static Budget budget(const QString &nom, qint64 plafond, const QList<int> &categories)
    {
        Budget b;
        b.nom = nom;
        b.plafond = plafond;
        b.categories_ids = categories;
        return b;
    }

private slots:
    void init() { QVERIFY(m_gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes()); }
    void cleanup() { m_gestionnaire.fermer(); }

    void aucun_budget_au_depart()
    {
        DepotBudget depot(&m_gestionnaire);
        QVERIFY(depot.lister().isEmpty());
    }

    void inserer_puis_trouver_redonne_les_memes_valeurs()
    {
        DepotBudget depot(&m_gestionnaire);
        const int id =
            depot.inserer(budget(QStringLiteral("Courses"), 50000, QList<int>() << 1 << 2));
        QVERIFY(id > 0);

        const Budget lu = depot.trouver(id);
        QCOMPARE(lu.id, id);
        QCOMPARE(lu.nom, QStringLiteral("Courses"));
        QCOMPARE(lu.plafond, qint64(50000));
        QCOMPARE(lu.categories_ids, QList<int>() << 1 << 2);
    }

    void trouver_un_identifiant_inconnu_donne_id_zero()
    {
        DepotBudget depot(&m_gestionnaire);
        QCOMPARE(depot.trouver(999).id, 0);
    }

    void lister_garde_l_ordre_de_creation_et_les_categories_de_chacun()
    {
        DepotBudget depot(&m_gestionnaire);
        depot.inserer(budget(QStringLiteral("B1"), 1000, QList<int>() << 1));
        depot.inserer(budget(QStringLiteral("B2"), 2000, QList<int>() << 2 << 3));
        const QList<Budget> tous = depot.lister();
        QCOMPARE(tous.size(), 2);
        QCOMPARE(tous.at(0).nom, QStringLiteral("B1"));
        QCOMPARE(tous.at(0).categories_ids, QList<int>() << 1);
        QCOMPARE(tous.at(1).nom, QStringLiteral("B2"));
        QCOMPARE(tous.at(1).categories_ids, QList<int>() << 2 << 3);
    }

    void une_apostrophe_dans_le_nom_est_conservee()
    {
        DepotBudget depot(&m_gestionnaire);
        const int id =
            depot.inserer(budget(QStringLiteral("L'essentiel"), 1000, QList<int>() << 1));
        QCOMPARE(depot.trouver(id).nom, QStringLiteral("L'essentiel"));
    }

    void une_categorie_inconnue_fait_echouer_l_insertion()
    {
        DepotBudget depot(&m_gestionnaire);
        QCOMPARE(depot.inserer(budget(QStringLiteral("X"), 1000, QList<int>() << 999)), 0);
    }

    void le_depot_ne_peut_pas_effacer_seul_le_budget_deja_ecrit()
    {
        // Ce test DOCUMENTE la règle R-TX : sans transaction ouverte par le service, un
        // échec de liaison laisse le budget écrit. C'est pour cela que le service annule.
        DepotBudget depot(&m_gestionnaire);
        QCOMPARE(depot.inserer(budget(QStringLiteral("X"), 1000, QList<int>() << 999)), 0);
        QCOMPARE(compter(QStringLiteral("budgets")), qint64(1));
    }

    void avec_la_transaction_du_service_l_annulation_ne_laisse_rien()
    {
        DepotBudget depot(&m_gestionnaire);
        QVERIFY(m_gestionnaire.commencer());
        QCOMPARE(depot.inserer(budget(QStringLiteral("X"), 1000, QList<int>() << 999)), 0);
        QVERIFY(m_gestionnaire.annuler());
        QCOMPARE(compter(QStringLiteral("budgets")), qint64(0));
        QCOMPARE(compter(QStringLiteral("budget_categories")), qint64(0));
    }

    void une_categorie_en_double_est_refusee_par_la_base()
    {
        // Défense en profondeur : le service retire les doublons, mais la base les
        // refuserait aussi.
        DepotBudget depot(&m_gestionnaire);
        QCOMPARE(depot.inserer(budget(QStringLiteral("X"), 1000, QList<int>() << 1 << 1)), 0);
    }

    void un_plafond_nul_est_refuse_par_la_base()
    {
        DepotBudget depot(&m_gestionnaire);
        QCOMPARE(depot.inserer(budget(QStringLiteral("X"), 0, QList<int>() << 1)), 0);
    }

    void mettre_a_jour_remplace_nom_plafond_et_categories()
    {
        DepotBudget depot(&m_gestionnaire);
        const int id = depot.inserer(budget(QStringLiteral("Avant"), 1000, QList<int>() << 1 << 2));
        Budget modifie = budget(QStringLiteral("Apres"), 2500, QList<int>() << 3);
        modifie.id = id;
        QVERIFY(depot.mettre_a_jour(modifie));

        const Budget lu = depot.trouver(id);
        QCOMPARE(lu.nom, QStringLiteral("Apres"));
        QCOMPARE(lu.plafond, qint64(2500));
        QCOMPARE(lu.categories_ids, QList<int>() << 3);
    }

    void mettre_a_jour_un_identifiant_inconnu_donne_faux()
    {
        DepotBudget depot(&m_gestionnaire);
        Budget fantome = budget(QStringLiteral("X"), 1000, QList<int>() << 1);
        fantome.id = 999;
        QVERIFY(!depot.mettre_a_jour(fantome));
    }

    void supprimer_efface_le_budget_et_ses_liaisons()
    {
        DepotBudget depot(&m_gestionnaire);
        const int id = depot.inserer(budget(QStringLiteral("X"), 1000, QList<int>() << 1 << 2));
        QVERIFY(depot.supprimer(id));
        QCOMPARE(compter(QStringLiteral("budgets")), qint64(0));
        QCOMPARE(compter(QStringLiteral("budget_categories")), qint64(0));
    }

    void supprimer_un_identifiant_inconnu_donne_faux()
    {
        DepotBudget depot(&m_gestionnaire);
        QVERIFY(!depot.supprimer(999));
    }

    void retirer_une_categorie_ne_touche_que_ce_budget()
    {
        DepotBudget depot(&m_gestionnaire);
        const int a = depot.inserer(budget(QStringLiteral("A"), 1000, QList<int>() << 1 << 2));
        const int b = depot.inserer(budget(QStringLiteral("B"), 1000, QList<int>() << 1));
        QVERIFY(depot.retirer_categorie(a, 1));
        QCOMPARE(depot.trouver(a).categories_ids, QList<int>() << 2);
        QCOMPARE(depot.trouver(b).categories_ids, QList<int>() << 1);
    }

    void retirer_une_categorie_absente_donne_faux()
    {
        DepotBudget depot(&m_gestionnaire);
        const int a = depot.inserer(budget(QStringLiteral("A"), 1000, QList<int>() << 1));
        QVERIFY(!depot.retirer_categorie(a, 2));
    }

    void supprimer_une_categorie_vide_la_liaison_mais_garde_le_budget()
    {
        // Ce test DOCUMENTE pourquoi la suppression d'une catégorie (M3, S7) doit elle-même
        // supprimer les budgets devenus vides (PQ-6) : la base, seule, les laisserait.
        DepotBudget depot(&m_gestionnaire);
        const int id = depot.inserer(budget(QStringLiteral("A"), 1000, QList<int>() << 1));
        QSqlQuery requete(m_gestionnaire.base());
        QVERIFY(requete.exec(QStringLiteral("DELETE FROM categories WHERE id = 1")));
        QCOMPARE(depot.trouver(id).id, id);
        QVERIFY(depot.trouver(id).categories_ids.isEmpty());
    }
};

DECLARER_TEST(TestDepotBudget)
#include "test_depot_budget.moc"
