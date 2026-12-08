// ----------------------------------------------------------------------------
// test_agregats_graphiques.cpp
// Rôle    : les deux series des graphiques (BO-1, S11b) disent-elles la verite ?
// Module  : BO-1 (graphiques sous garde)   Auteur : Stane   Date : 08/12/2026
//
// Ces tests vivent dans tests.pro : ils ne creent aucun widget, seulement des donnees.
// C'est la contrepartie de la regle du produit — une somme se teste dans le service,
// pas dans une page.
// ----------------------------------------------------------------------------
#include <QtTest>

#include <QDate>
#include <QSqlQuery>

#include "core/donnees/depot_budget.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_parametre.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/modele/categorie.h"
#include "core/modele/compte.h"
#include "core/modele/transaction.h"
#include "core/services/service_budget.h"
#include "core/services/service_parametres.h"
#include "registre_tests.h"

class TestAgregatsGraphiques : public QObject
{
    Q_OBJECT

private:
    GestionnaireBase m_gestionnaire;
    DepotCompte *m_depot_comptes = nullptr;
    DepotCategorie *m_depot_categories = nullptr;
    DepotTransaction *m_depot_transactions = nullptr;
    DepotBudget *m_depot_budgets = nullptr;
    DepotParametre *m_depot_parametres = nullptr;
    ServiceParametres *m_parametres = nullptr;
    ServiceBudget *m_service = nullptr;
    int m_compte = 0;
    int m_courses = 0;
    int m_mobilite = 0;

    int creer_categorie(const QString &nom, const QString &couleur)
    {
        Categorie categorie;
        categorie.nom = nom;
        categorie.couleur = couleur;
        categorie.ordre = 1;
        return m_depot_categories->inserer(categorie);
    }

    void ajouter(TypeTransaction type, qint64 montant, int categorie, const QDate &date)
    {
        Transaction transaction;
        transaction.compte_id = m_compte;
        transaction.categorie_id = categorie;
        transaction.type = type;
        transaction.montant = montant;
        transaction.date_operation = date;
        QVERIFY(m_depot_transactions->inserer(transaction) > 0);
    }

    // Le mois de reference est fixe : un test qui dependrait du jour ou on l'execute
    // echouerait le 1er du mois, et personne ne comprendrait pourquoi.
    static QDate jour_de_reference()
    {
        return QDate(2026, 11, 15);
    }

private slots:
    void init()
    {
        QVERIFY(m_gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        QSqlQuery requete(m_gestionnaire.base());
        QVERIFY(requete.exec(
            QStringLiteral("INSERT INTO comptes (nom, ordre) VALUES ('Caisse', 1)")));
        m_compte = requete.lastInsertId().toInt();
        requete.finish();

        m_depot_comptes = new DepotCompte(&m_gestionnaire);
        m_depot_categories = new DepotCategorie(&m_gestionnaire);
        m_depot_transactions = new DepotTransaction(&m_gestionnaire);
        m_depot_budgets = new DepotBudget(&m_gestionnaire);
        m_depot_parametres = new DepotParametre(&m_gestionnaire);
        m_parametres = new ServiceParametres(m_depot_parametres);
        m_service = new ServiceBudget(m_depot_budgets, m_depot_transactions, m_parametres,
                                      &m_gestionnaire, m_depot_categories);
        m_courses = creer_categorie(QStringLiteral("Courses"), QStringLiteral("#ff453a"));
        m_mobilite = creer_categorie(QStringLiteral("Mobilité"), QString());
    }

    void cleanup()
    {
        delete m_service;
        delete m_parametres;
        delete m_depot_parametres;
        delete m_depot_budgets;
        delete m_depot_transactions;
        delete m_depot_categories;
        delete m_depot_comptes;
        m_gestionnaire.fermer();
    }

    void le_camembert_est_vide_sans_transaction()
    {
        QVERIFY(m_service->depenses_par_categorie(jour_de_reference()).isEmpty());
    }

    void le_camembert_trie_du_plus_gros_au_plus_petit_et_porte_les_couleurs()
    {
        ajouter(TypeTransaction::depense, 5000, m_courses, QDate(2026, 11, 3));
        ajouter(TypeTransaction::depense, 4000, m_courses, QDate(2026, 11, 9));
        ajouter(TypeTransaction::depense, 12000, m_mobilite, QDate(2026, 11, 10));

        const QList<ServiceBudget::DepenseCategorie> parts =
            m_service->depenses_par_categorie(jour_de_reference());

        QCOMPARE(parts.size(), 2);
        // Le plus gros d'abord : c'est l'ordre que le depot garantit deja, et le
        // camembert le reprend tel quel.
        QCOMPARE(parts.at(0).id, m_mobilite);
        QCOMPARE(parts.at(0).montant, qint64(12000));
        QCOMPARE(parts.at(1).id, m_courses);
        QCOMPARE(parts.at(1).montant, qint64(9000));
        // Les noms et les couleurs viennent du depot des categories : sans eux, la legende
        // afficherait des numeros.
        QCOMPARE(parts.at(1).nom, QStringLiteral("Courses"));
        QCOMPARE(parts.at(1).couleur, QStringLiteral("#ff453a"));
        // Une categorie sans couleur reste sans couleur : la vue choisit alors une teinte
        // de la palette, mais elle ne l'invente pas ici.
        QVERIFY(parts.at(0).couleur.isEmpty());
    }

    void le_camembert_ne_compte_que_les_depenses()
    {
        // Remarque de schema : transactions.categorie_id est NOT NULL et REFERENCES
        // categories(id). Une depense « sans categorie » n'existe donc pas dans cette
        // base — le service garde malgre tout l'exclusion de l'identifiant 0, par
        // precaution, mais aucun jeu d'essai ne peut la produire ici.
        ajouter(TypeTransaction::depense, 3000, m_courses, QDate(2026, 11, 5));
        ajouter(TypeTransaction::revenu, 99000, m_courses, QDate(2026, 11, 6));

        const QList<ServiceBudget::DepenseCategorie> parts =
            m_service->depenses_par_categorie(jour_de_reference());

        QCOMPARE(parts.size(), 1);
        QCOMPARE(parts.at(0).id, m_courses);
        // 3 000 et non 102 000 : un revenu n'est pas une depense, et le camembert ne
        // montre que les depenses de la periode.
        QCOMPARE(parts.at(0).montant, qint64(3000));
    }

    void les_barres_couvrent_six_mois_du_plus_ancien_au_plus_recent()
    {
        ajouter(TypeTransaction::revenu, 120000, m_courses, QDate(2026, 11, 1));
        ajouter(TypeTransaction::depense, 30000, m_courses, QDate(2026, 11, 2));
        ajouter(TypeTransaction::depense, 5000, m_courses, QDate(2026, 10, 20));

        const QList<ServiceBudget::TotauxMois> mois =
            m_service->totaux_par_mois(jour_de_reference(), 6);

        QCOMPARE(mois.size(), 6);
        // Juin 2026 ... novembre 2026 : le plus ancien en tete, le mois de reference en
        // dernier — l'ordre de lecture d'un graphique en barres.
        QCOMPARE(mois.first().annee, 2026);
        QCOMPARE(mois.first().mois, 6);
        QCOMPARE(mois.last().mois, 11);
        QCOMPARE(mois.last().revenus, qint64(120000));
        QCOMPARE(mois.last().depenses, qint64(30000));
        // Octobre porte la seule depense de la fenetre hors novembre.
        QCOMPARE(mois.at(4).mois, 10);
        QCOMPARE(mois.at(4).depenses, qint64(5000));
        // Un mois vide rend zero, jamais une absence : la barre doit exister.
        QCOMPARE(mois.at(0).revenus, qint64(0));
    }

    void les_barres_ignorent_ce_qui_est_hors_de_la_fenetre()
    {
        ajouter(TypeTransaction::depense, 11111, m_courses, QDate(2026, 5, 31)); // avant
        ajouter(TypeTransaction::depense, 22222, m_courses, QDate(2026, 12, 1)); // apres
        ajouter(TypeTransaction::depense, 3333, m_courses, QDate(2026, 6, 1));   // borne basse

        const QList<ServiceBudget::TotauxMois> mois =
            m_service->totaux_par_mois(jour_de_reference(), 6);

        qint64 total = 0;
        for (const ServiceBudget::TotauxMois &un_mois : mois) {
            total += un_mois.depenses;
        }
        // Seul le 1er juin compte : le 31 mai est avant la fenetre, le 1er decembre apres.
        QCOMPARE(total, qint64(3333));
    }

    void les_series_repondent_zero_sans_service_pret()
    {
        // Un service construit sans depot doit repondre par une liste vide, jamais
        // planter : meme convention que les trois chiffres de S9a.
        ServiceBudget orphelin(nullptr, nullptr, nullptr, nullptr);
        QVERIFY(orphelin.depenses_par_categorie(jour_de_reference()).isEmpty());
        QVERIFY(orphelin.totaux_par_mois(jour_de_reference(), 6).isEmpty());
    }
};

DECLARER_TEST(TestAgregatsGraphiques)
#include "test_agregats_graphiques.moc"
