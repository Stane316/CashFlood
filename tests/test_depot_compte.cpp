// ----------------------------------------------------------------------------
// test_depot_compte.cpp
// Rôle : tests de DepotCompte (étapes D1 à D5 de la fiche M2), sur une base en mémoire.
// Module : M2 (comptes), étage D
// Auteur : Fulbert    Date : 30/11/2026
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QSqlQuery>
#include "core/donnees/depot_compte.h"
#include "core/donnees/gestionnaire_base.h"
#include "registre_tests.h"

class TestDepotCompte : public QObject
{
    Q_OBJECT

private slots:
    // Une base neuve et un dépôt neuf pour CHAQUE test : les tests ne se gênent jamais.
    void init()
    {
        m_base = new GestionnaireBase();
        QVERIFY(m_base->ouvrir(QStringLiteral(":memory:")).est_succes());
        m_depot = new DepotCompte(m_base);
    }

    void cleanup()
    {
        delete m_depot;
        m_depot = nullptr;
        delete m_base;
        m_base = nullptr;
    }

    // --- D1 : lister, inserer, trouver ---

    void lister_est_vide_au_depart()
    {
        QVERIFY(m_depot->lister().isEmpty());
    }

    void inserer_renvoie_un_identifiant_positif()
    {
        QVERIFY(m_depot->inserer(creer_compte(QStringLiteral("Wave"), 1000, 1)) > 0);
    }

    void trouver_redonne_le_compte_insere()
    {
        const int id = m_depot->inserer(creer_compte(QStringLiteral("Épargne"), -700, 1));
        const Compte compte = m_depot->trouver(id);

        QCOMPARE(compte.id, id);
        QCOMPARE(compte.nom, QStringLiteral("Épargne"));
        QCOMPARE(compte.solde_initial, qint64(-700)); // un solde négatif est accepté (PQ-3)
        QCOMPARE(compte.ordre, 1);
    }

    void trouver_un_identifiant_inconnu_renvoie_id_zero()
    {
        QCOMPARE(m_depot->trouver(999).id, 0);
    }

    void lister_trie_par_ordre_croissant()
    {
        // Insérés dans le désordre : c'est « ordre » qui décide, pas l'ordre d'insertion.
        m_depot->inserer(creer_compte(QStringLiteral("troisieme"), 0, 3));
        m_depot->inserer(creer_compte(QStringLiteral("premier"), 0, 1));
        m_depot->inserer(creer_compte(QStringLiteral("deuxieme"), 0, 2));

        const QList<Compte> comptes = m_depot->lister();
        QCOMPARE(comptes.size(), 3);
        QCOMPARE(comptes.at(0).nom, QStringLiteral("premier"));
        QCOMPARE(comptes.at(1).nom, QStringLiteral("deuxieme"));
        QCOMPARE(comptes.at(2).nom, QStringLiteral("troisieme"));
    }

    void inserer_refuse_un_nom_deja_pris_sans_tenir_compte_de_la_casse()
    {
        QVERIFY(m_depot->inserer(creer_compte(QStringLiteral("Wave"), 0, 1)) > 0);
        QCOMPARE(m_depot->inserer(creer_compte(QStringLiteral("WAVE"), 0, 2)), 0);
        QCOMPARE(m_depot->lister().size(), 1);
    }

    // --- D2 : mettre_a_jour, supprimer ---

    void mettre_a_jour_change_le_nom_et_le_solde()
    {
        const int id = m_depot->inserer(creer_compte(QStringLiteral("Wave"), 1000, 1));

        Compte modifie = creer_compte(QStringLiteral("Wave Pro"), 2500, 1);
        modifie.id = id;
        QVERIFY(m_depot->mettre_a_jour(modifie));

        const Compte relu = m_depot->trouver(id);
        QCOMPARE(relu.nom, QStringLiteral("Wave Pro"));
        QCOMPARE(relu.solde_initial, qint64(2500));
    }

    void mettre_a_jour_ne_change_pas_l_ordre()
    {
        m_depot->inserer(creer_compte(QStringLiteral("a"), 0, 1));
        const int id = m_depot->inserer(creer_compte(QStringLiteral("b"), 0, 2));

        // Le paramètre porte un ordre différent (9) : il doit être ignoré.
        Compte modifie = creer_compte(QStringLiteral("b renomme"), 0, 9);
        modifie.id = id;
        QVERIFY(m_depot->mettre_a_jour(modifie));

        QCOMPARE(m_depot->trouver(id).ordre, 2);
    }

    void mettre_a_jour_un_compte_inconnu_renvoie_false()
    {
        Compte fantome = creer_compte(QStringLiteral("x"), 0, 1);
        fantome.id = 999;
        QVERIFY(!m_depot->mettre_a_jour(fantome));
    }

    void supprimer_retire_le_compte()
    {
        const int id = m_depot->inserer(creer_compte(QStringLiteral("Wave"), 0, 1));
        QVERIFY(m_depot->supprimer(id));
        QCOMPARE(m_depot->trouver(id).id, 0);
        QVERIFY(m_depot->lister().isEmpty());
    }

    void supprimer_un_compte_inconnu_renvoie_false()
    {
        QVERIFY(!m_depot->supprimer(999));
    }

    // --- D3 : enregistrer_ordre ---

    void enregistrer_ordre_applique_l_ordre_de_la_liste()
    {
        const int a = m_depot->inserer(creer_compte(QStringLiteral("a"), 0, 1));
        const int b = m_depot->inserer(creer_compte(QStringLiteral("b"), 0, 2));
        const int c = m_depot->inserer(creer_compte(QStringLiteral("c"), 0, 3));

        QVERIFY(m_depot->enregistrer_ordre(QList<int>() << c << a << b));

        const QList<Compte> comptes = m_depot->lister();
        QCOMPARE(comptes.size(), 3);
        QCOMPARE(comptes.at(0).id, c);
        QCOMPARE(comptes.at(0).ordre, 1);
        QCOMPARE(comptes.at(1).id, a);
        QCOMPARE(comptes.at(1).ordre, 2);
        QCOMPARE(comptes.at(2).id, b);
        QCOMPARE(comptes.at(2).ordre, 3);
    }

    void enregistrer_ordre_refuse_un_identifiant_inconnu()
    {
        const int a = m_depot->inserer(creer_compte(QStringLiteral("a"), 0, 1));
        QVERIFY(!m_depot->enregistrer_ordre(QList<int>() << a << 999));
    }

    // --- D4 : nom_existe ---

    void nom_existe_est_faux_sans_aucun_compte()
    {
        QVERIFY(!m_depot->nom_existe(QStringLiteral("Wave")));
    }

    void nom_existe_ignore_la_casse()
    {
        m_depot->inserer(creer_compte(QStringLiteral("Wave"), 0, 1));
        QVERIFY(m_depot->nom_existe(QStringLiteral("wave")));
        QVERIFY(m_depot->nom_existe(QStringLiteral("WAVE")));
        QVERIFY(!m_depot->nom_existe(QStringLiteral("Wavy")));
    }

    void nom_existe_ignore_la_casse_des_lettres_accentuees()
    {
        // Le cas que SQLite rate : « é » et « É » doivent être vus comme identiques.
        m_depot->inserer(creer_compte(QStringLiteral("Épargne"), 0, 1));
        QVERIFY(m_depot->nom_existe(QStringLiteral("épargne")));
    }

    void nom_existe_ignore_les_accents()
    {
        // Décision de Stane (02/12/2026) : ni la casse NI les accents ne comptent.
        // « Épargne », « épargne », « Epargne » et « EPARGNE » sont le même nom.
        m_depot->inserer(creer_compte(QStringLiteral("Épargne"), 0, 1));
        QVERIFY(m_depot->nom_existe(QStringLiteral("Epargne")));
        QVERIFY(m_depot->nom_existe(QStringLiteral("EPARGNE")));
        QVERIFY(m_depot->nom_existe(QStringLiteral("epargne")));
        QVERIFY(!m_depot->nom_existe(QStringLiteral("Epargnee")));
    }

    void nom_existe_exclut_le_compte_indique()
    {
        const int id = m_depot->inserer(creer_compte(QStringLiteral("Wave"), 0, 1));
        // Renommer « Wave » en « wave » ne doit pas être refusé : c'est le même compte.
        QVERIFY(!m_depot->nom_existe(QStringLiteral("wave"), id));
        // Mais un AUTRE compte ne peut pas prendre ce nom.
        QVERIFY(m_depot->nom_existe(QStringLiteral("wave"), id + 1));
    }

    void nom_existe_accepte_l_apostrophe()
    {
        const int id = m_depot->inserer(creer_compte(QStringLiteral("L'épargne"), 0, 1));
        QVERIFY(id > 0);
        QVERIFY(m_depot->nom_existe(QStringLiteral("l'ÉPARGNE")));
    }

    // --- D5 : cascade (vérifiée avec du SQL direct tant que DepotTransaction n'existe pas) ---

    void supprimer_un_compte_supprime_ses_transactions()
    {
        const int id = m_depot->inserer(creer_compte(QStringLiteral("Wave"), 0, 1));
        inserer_transaction_brute(id);
        inserer_transaction_brute(id);
        QCOMPARE(compter_transactions(), 2);

        QVERIFY(m_depot->supprimer(id));
        QCOMPARE(compter_transactions(), 0);
    }

private:
    static Compte creer_compte(const QString &nom, qint64 solde_initial, int ordre)
    {
        Compte compte;
        compte.nom = nom;
        compte.solde_initial = solde_initial;
        compte.ordre = ordre;
        return compte;
    }

    // Insère une transaction sans passer par un dépôt (DepotTransaction vient plus tard).
    void inserer_transaction_brute(int compte_id)
    {
        QSqlQuery requete(m_base->base());
        QVERIFY(requete.prepare(QStringLiteral(
            "INSERT INTO transactions (compte_id, categorie_id, type, montant, date_operation) "
            "VALUES (?, (SELECT id FROM categories WHERE nom = 'Divers'), 'depense', 100, "
            "'2026-12-01')")));
        requete.addBindValue(compte_id);
        QVERIFY(requete.exec());
    }

    int compter_transactions()
    {
        QSqlQuery requete(m_base->base());
        if (!requete.exec(QStringLiteral("SELECT COUNT(*) FROM transactions")) || !requete.next()) {
            return -1;
        }
        return requete.value(0).toInt();
    }

    GestionnaireBase *m_base = nullptr;
    DepotCompte *m_depot = nullptr;
};

DECLARER_TEST(TestDepotCompte)
#include "test_depot_compte.moc"
