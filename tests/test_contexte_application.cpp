// ---------------------------------------------------------------------------
// test_contexte_application.cpp
// Rôle : vérifier la structure ContexteApplication (M8, sous-sprint S2a) :
//        les six services sont là, la base est ouverte, et la copier ne détruit
//        rien — elle ne possède pas ce qu'elle désigne.
// Module : M8 (assemblage)   Exigences : RT-13   Auteur : Stane
// Date : 06/12/2026
// Remarque : aucun fichier .cpp n'est livré avec la structure. Ce test est donc
//            la seule preuve qu'elle tient debout.
// ---------------------------------------------------------------------------
#include <QString>
#include <QtTest>

#include "core/contexte_application.h"
#include "core/donnees/depot_budget.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_parametre.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/modele/resultat.h"
#include "core/services/service_budget.h"
#include "core/services/service_categorie.h"
#include "core/services/service_compte.h"
#include "core/services/service_donnees.h"
#include "core/services/service_parametres.h"
#include "core/services/service_transaction.h"
#include "registre_tests.h"

// S2a : la structure ContexteApplication, et rien d'autre. Trois vérifications,
// dans l'ordre où elles prennent un sens :
//   1. les six services sont là, tous non nuls ;
//   2. la base que la structure désigne est ouverte, et le chemin qu'elle garde
//      est bien celui qui a été demandé ;
//   3. copier la structure ne détruit rien — elle ne possède pas ce qu'elle
//      désigne. C'est l'erratum du Dossier 02 mis à l'épreuve, pas seulement
//      écrit dans un commentaire.
// Les objets sont montés exactement comme main() les montera au sous-sprint S2b :
// base en mémoire, dépôts, puis services. Aucune fenêtre n'est créée.
namespace {

class Montage
{
public:
    // L'ordre de déclaration des membres suit l'ordre des dépendances : la base,
    // les dépôts, puis les services (ServiceBudget reçoit ServiceParametres).
    Montage()
        : m_depot_comptes(&m_base),
          m_depot_transactions(&m_base),
          m_depot_categories(&m_base),
          m_depot_budgets(&m_base),
          m_depot_parametres(&m_base),
          m_service_comptes(&m_depot_comptes, &m_depot_transactions, &m_base),
          m_service_categories(&m_depot_categories, &m_depot_transactions, &m_base),
          m_service_transactions(&m_depot_transactions, &m_depot_comptes, &m_depot_categories),
          m_service_parametres(&m_depot_parametres),
          m_service_budgets(&m_depot_budgets, &m_depot_transactions, &m_service_parametres,
                            &m_base),
          m_service_donnees(&m_base, &m_depot_comptes, &m_depot_transactions, &m_depot_budgets,
                            &m_depot_categories)
    {
    }

    Resultat ouvrir() { return m_base.ouvrir(QStringLiteral(":memory:")); }

    // Non const : la structure porte des pointeurs NON const vers ces objets (elle les
    // designe pour etre utilises, pas pour etre lus seulement).
    ContexteApplication contexte()
    {
        ContexteApplication contexte_application;
        contexte_application.chemin_base = QStringLiteral(":memory:");
        contexte_application.base = &m_base;
        contexte_application.depot_comptes = &m_depot_comptes;
        contexte_application.depot_transactions = &m_depot_transactions;
        contexte_application.depot_categories = &m_depot_categories;
        contexte_application.depot_budgets = &m_depot_budgets;
        contexte_application.depot_parametres = &m_depot_parametres;
        contexte_application.comptes = &m_service_comptes;
        contexte_application.categories = &m_service_categories;
        contexte_application.transactions = &m_service_transactions;
        contexte_application.budgets = &m_service_budgets;
        contexte_application.donnees = &m_service_donnees;
        contexte_application.parametres = &m_service_parametres;
        return contexte_application;
    }

private:
    GestionnaireBase m_base;
    DepotCompte m_depot_comptes;
    DepotTransaction m_depot_transactions;
    DepotCategorie m_depot_categories;
    DepotBudget m_depot_budgets;
    DepotParametre m_depot_parametres;
    ServiceCompte m_service_comptes;
    ServiceCategorie m_service_categories;
    ServiceTransaction m_service_transactions;
    ServiceParametres m_service_parametres;
    ServiceBudget m_service_budgets;
    ServiceDonnees m_service_donnees;
};

} // namespace

class TestContexteApplication : public QObject
{
    Q_OBJECT

private slots:
    void les_six_services_sont_presents();
    void la_base_est_ouverte_et_le_chemin_est_garde();
    void copier_la_structure_ne_detruit_rien();
};

// 1. Les six services du contexte sont construits et non nuls. Un pointeur nul
//    ici signifierait une page qui plante au premier clic, pas au démarrage.
void TestContexteApplication::les_six_services_sont_presents()
{
    Montage montage;
    QVERIFY2(montage.ouvrir().est_succes(), "la base en memoire doit s'ouvrir");

    const ContexteApplication contexte = montage.contexte();

    QVERIFY2(contexte.base != nullptr, "connexion absente du contexte");
    QVERIFY2(contexte.comptes != nullptr, "service des comptes absent du contexte");
    QVERIFY2(contexte.categories != nullptr, "service des categories absent du contexte");
    QVERIFY2(contexte.transactions != nullptr, "service des operations absent du contexte");
    QVERIFY2(contexte.budgets != nullptr, "service des budgets absent du contexte");
    QVERIFY2(contexte.donnees != nullptr, "service des donnees absent du contexte");
    QVERIFY2(contexte.parametres != nullptr, "service des reglages absent du contexte");
}

// 2. La base désignée est bien ouverte, au schéma livré (v3), et le chemin gardé
//    par la structure est celui qui a été ouvert. Sans cette vérification, un
//    contexte complet pourrait désigner une base fermée : six services vivants
//    qui échouent tous à la première écriture.
void TestContexteApplication::la_base_est_ouverte_et_le_chemin_est_garde()
{
    Montage montage;
    QVERIFY2(montage.ouvrir().est_succes(), "la base en memoire doit s'ouvrir");

    const ContexteApplication contexte = montage.contexte();

    QVERIFY2(contexte.base != nullptr, "connexion absente du contexte");
    QVERIFY2(contexte.base->base().isOpen(), "la base du contexte doit etre ouverte");
    // Sprint 08 : schema v5 (etiquettes et objectifs d’épargne).
    QCOMPARE(contexte.base->version_schema(), 6);
    QCOMPARE(contexte.chemin_base, QStringLiteral(":memory:"));
}

// 3. La structure ne possède rien : on la copie, la copie meurt, et tout ce
//    qu'elle désignait fonctionne encore. Le service des comptes en profite pour
//    écrire pour de vrai — c'est la preuve que le dépôt et la connexion sont
//    toujours là, pas seulement que les pointeurs se comparent.
void TestContexteApplication::copier_la_structure_ne_detruit_rien()
{
    Montage montage;
    QVERIFY2(montage.ouvrir().est_succes(), "la base en memoire doit s'ouvrir");

    const ContexteApplication contexte = montage.contexte();

    {
        // Une copie : mêmes adresses, aucun objet de plus, aucune allocation.
        ContexteApplication copie = contexte;
        QCOMPARE(copie.base, contexte.base);
        QCOMPARE(copie.comptes, contexte.comptes);
        QCOMPARE(copie.chemin_base, contexte.chemin_base);
    } // la copie meurt ici ; si la structure possédait ses objets, tout serait detruit

    QVERIFY2(contexte.comptes->lister().isEmpty(), "aucun compte au premier lancement");
    QVERIFY2(contexte.comptes->creer(QStringLiteral("Courant"), 0).est_succes(),
             "le service doit encore ecrire apres la mort de la copie");
    QCOMPARE(contexte.comptes->lister().size(), 1);
    QVERIFY2(contexte.base->base().isOpen(), "la connexion doit toujours etre ouverte");
}

DECLARER_TEST(TestContexteApplication)
#include "test_contexte_application.moc"
