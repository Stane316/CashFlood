// ----------------------------------------------------------------------------
// test_service_transaction.cpp
// Role : tests de ServiceTransaction (etapes S1 a S6 de la fiche M4), sur une
//        base en memoire et les vrais depots.
// Module : M4 (transactions), etage S
// Auteur : Flavia    Date : 02/12/2026
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QSignalSpy>

#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/services/service_transaction.h"
#include "registre_tests.h"

class TestServiceTransaction : public QObject
{
    Q_OBJECT

private:
    GestionnaireBase *m_base = nullptr;
    DepotTransaction *m_depotTransaction = nullptr;
    DepotCompte *m_depotCompte = nullptr;
    DepotCategorie *m_depotCategorie = nullptr;
    ServiceTransaction *m_service = nullptr;

    int m_compte_id = 0;
    int m_autre_compte_id = 0;

    // Transaction valide par defaut : une depense de 1 500 FCFA chez Alimentation.
    Transaction transaction_valide() const
    {
        Transaction transaction;
        transaction.compte_id = m_compte_id;
        transaction.categorie_id = 1;                 // Alimentation (categorie par defaut)
        transaction.type = TypeTransaction::depense;
        transaction.montant = 1500;
        transaction.date_operation = QDate(2026, 11, 20);
        transaction.description = QStringLiteral("Dejeuner");
        return transaction;
    }

    int nombre_transactions() const
    {
        return m_depotTransaction->lister(FiltreTransactions()).size();
    }

    int creer_compte(const QString &nom, int ordre)
    {
        Compte compte;
        compte.nom = nom;
        compte.solde_initial = 0;
        compte.ordre = ordre;
        return m_depotCompte->inserer(compte);
    }

private slots:
    // Une base neuve et des depots neufs pour CHAQUE test : les tests ne se genent jamais.
    void init()
    {
        m_base = new GestionnaireBase();
        QVERIFY(m_base->ouvrir(QStringLiteral(":memory:")).est_succes());

        m_depotTransaction = new DepotTransaction(m_base);
        m_depotCompte = new DepotCompte(m_base);
        m_depotCategorie = new DepotCategorie(m_base);
        m_service = new ServiceTransaction(m_depotTransaction, m_depotCompte, m_depotCategorie);

        m_compte_id = creer_compte(QStringLiteral("Wave"), 1);
        m_autre_compte_id = creer_compte(QStringLiteral("Epargne"), 2);
        QVERIFY(m_compte_id > 0);
        QVERIFY(m_autre_compte_id > 0);
    }

    void cleanup()
    {
        delete m_service;
        m_service = nullptr;
        delete m_depotTransaction;
        m_depotTransaction = nullptr;
        delete m_depotCompte;
        m_depotCompte = nullptr;
        delete m_depotCategorie;
        m_depotCategorie = nullptr;
        delete m_base;
        m_base = nullptr;
    }

    // ---- S1 : montant (RM-T1) ----

    void ajouter_refuse_un_montant_nul()
    {
        Transaction transaction = transaction_valide();
        transaction.montant = 0;

        QVERIFY(!m_service->ajouter(transaction).est_succes());
        QCOMPARE(nombre_transactions(), 0);
    }

    void ajouter_refuse_un_montant_negatif()
    {
        Transaction transaction = transaction_valide();
        transaction.montant = -5;

        QVERIFY(!m_service->ajouter(transaction).est_succes());
        QCOMPARE(nombre_transactions(), 0);
    }

    void ajouter_accepte_le_montant_maximum()
    {
        Transaction transaction = transaction_valide();
        transaction.montant = Q_INT64_C(1000000000000);

        QVERIFY(m_service->ajouter(transaction).est_succes());
        QCOMPARE(nombre_transactions(), 1);
    }

    void ajouter_refuse_un_montant_trop_eleve()
    {
        Transaction transaction = transaction_valide();
        transaction.montant = Q_INT64_C(1000000000001);

        QVERIFY(!m_service->ajouter(transaction).est_succes());
        QCOMPARE(nombre_transactions(), 0);
    }

    // ---- S2 : date (RM-T2) ----

    void ajouter_refuse_une_date_invalide()
    {
        Transaction transaction = transaction_valide();
        transaction.date_operation = QDate();

        QVERIFY(!m_service->ajouter(transaction).est_succes());
        QCOMPARE(nombre_transactions(), 0);
    }

    void ajouter_accepte_une_date_future()
    {
        Transaction transaction = transaction_valide();
        transaction.date_operation = QDate::currentDate().addYears(1);

        QVERIFY(m_service->ajouter(transaction).est_succes());
        QCOMPARE(nombre_transactions(), 1);
    }

    // ---- S3 : compte, categorie, description (RM-T3) ----

    void ajouter_refuse_un_compte_inexistant()
    {
        Transaction transaction = transaction_valide();
        transaction.compte_id = 999;

        QVERIFY(!m_service->ajouter(transaction).est_succes());
        QCOMPARE(nombre_transactions(), 0);
    }

    void ajouter_refuse_une_categorie_inexistante()
    {
        Transaction transaction = transaction_valide();
        transaction.categorie_id = 999;

        QVERIFY(!m_service->ajouter(transaction).est_succes());
        QCOMPARE(nombre_transactions(), 0);
    }

    void ajouter_accepte_une_description_de_200_caracteres()
    {
        Transaction transaction = transaction_valide();
        transaction.description = QString(200, QLatin1Char('a'));

        QVERIFY(m_service->ajouter(transaction).est_succes());
    }

    void ajouter_refuse_une_description_de_201_caracteres()
    {
        Transaction transaction = transaction_valide();
        transaction.description = QString(201, QLatin1Char('a'));

        QVERIFY(!m_service->ajouter(transaction).est_succes());
        QCOMPARE(nombre_transactions(), 0);
    }

    void ajouter_enregistre_une_description_d_espaces_comme_vide()
    {
        Transaction transaction = transaction_valide();
        transaction.description = QStringLiteral("   ");

        QVERIFY(m_service->ajouter(transaction).est_succes());

        const QList<Transaction> transactions = m_depotTransaction->lister(FiltreTransactions());
        QCOMPARE(transactions.size(), 1);
        QVERIFY(transactions.at(0).description.isEmpty());
    }

    // ---- S4 : modifier (RM-T4) ----

    void modifier_change_les_valeurs()
    {
        const Resultat creation = m_service->ajouter(transaction_valide());
        QVERIFY(creation.est_succes());

        Transaction transaction = m_depotTransaction->trouver(int(creation.id_cree()));
        transaction.montant = 2500;
        transaction.description = QStringLiteral("Dejeuner corrige");
        QVERIFY(m_service->modifier(transaction).est_succes());

        const Transaction relue = m_depotTransaction->trouver(transaction.id);
        QCOMPARE(relue.montant, qint64(2500));
        QCOMPARE(relue.description, QStringLiteral("Dejeuner corrige"));
    }

    void modifier_permet_de_changer_de_compte()
    {
        const Resultat creation = m_service->ajouter(transaction_valide());
        QVERIFY(creation.est_succes());

        Transaction transaction = m_depotTransaction->trouver(int(creation.id_cree()));
        transaction.compte_id = m_autre_compte_id;
        QVERIFY(m_service->modifier(transaction).est_succes());

        QCOMPARE(m_depotTransaction->trouver(transaction.id).compte_id, m_autre_compte_id);
    }

    void modifier_un_identifiant_inconnu_echoue()
    {
        Transaction transaction = transaction_valide();
        transaction.id = 999;

        QVERIFY(!m_service->modifier(transaction).est_succes());
    }

    // ---- S5 : supprimer et rechercher ----

    void supprimer_retire_la_transaction()
    {
        const Resultat creation = m_service->ajouter(transaction_valide());
        QVERIFY(creation.est_succes());

        QVERIFY(m_service->supprimer(int(creation.id_cree())).est_succes());
        QCOMPARE(nombre_transactions(), 0);
    }

    void supprimer_un_identifiant_inconnu_echoue()
    {
        QVERIFY(!m_service->supprimer(999).est_succes());
    }

    void rechercher_un_filtre_vide_renvoie_tout()
    {
        QVERIFY(m_service->ajouter(transaction_valide()).est_succes());
        QVERIFY(m_service->ajouter(transaction_valide()).est_succes());

        QCOMPARE(m_service->rechercher(FiltreTransactions()).size(), 2);
    }

    // ---- S6 : signal transactions_modifiees ----

    void signal_emis_apres_chaque_succes()
    {
        QSignalSpy espion(m_service, &ServiceTransaction::transactions_modifiees);

        const Resultat creation = m_service->ajouter(transaction_valide());
        QVERIFY(creation.est_succes());
        QCOMPARE(espion.count(), 1);

        Transaction transaction = m_depotTransaction->trouver(int(creation.id_cree()));
        QVERIFY(m_service->modifier(transaction).est_succes());
        QCOMPARE(espion.count(), 2);

        QVERIFY(m_service->supprimer(transaction.id).est_succes());
        QCOMPARE(espion.count(), 3);
    }

    void signal_jamais_emis_apres_un_echec()
    {
        QSignalSpy espion(m_service, &ServiceTransaction::transactions_modifiees);

        Transaction invalide = transaction_valide();
        invalide.montant = 0;
        QVERIFY(!m_service->ajouter(invalide).est_succes());

        QVERIFY(!m_service->supprimer(999).est_succes());
        QCOMPARE(espion.count(), 0);
    }
    // ---- Durcissement demande par la revue du 03/12 ----

    void l_ordre_des_controles_commence_par_le_montant()
    {
        Transaction transaction = transaction_valide();
        transaction.montant = 0;
        transaction.date_operation = QDate();            // date invalide en plus du montant

        const Resultat resultat = m_service->ajouter(transaction);
        QVERIFY(!resultat.est_succes());
        QCOMPARE(resultat.message(), QStringLiteral("Le montant doit être strictement positif."));
        QCOMPARE(nombre_transactions(), 0);
    }

    void l_ordre_des_controles_va_du_compte_a_la_categorie()
    {
        Transaction transaction = transaction_valide();
        transaction.compte_id = 999;
        transaction.categorie_id = 999;

        const Resultat resultat = m_service->ajouter(transaction);
        QVERIFY(!resultat.est_succes());
        QCOMPARE(resultat.message(), QStringLiteral("Choisissez un compte existant."));
        QCOMPARE(nombre_transactions(), 0);
    }

    void modifier_refuse_un_montant_invalide_sans_toucher_la_base()
    {
        const Resultat creation = m_service->ajouter(transaction_valide());
        QVERIFY(creation.est_succes());
        const int id = int(creation.id_cree());

        Transaction transaction = m_depotTransaction->trouver(id);
        transaction.montant = 0;
        QVERIFY(!m_service->modifier(transaction).est_succes());
        QCOMPARE(m_depotTransaction->trouver(id).montant, qint64(1500));
    }

    void modifier_refuse_un_compte_inexistant_sans_toucher_la_base()
    {
        const Resultat creation = m_service->ajouter(transaction_valide());
        QVERIFY(creation.est_succes());
        const int id = int(creation.id_cree());

        Transaction transaction = m_depotTransaction->trouver(id);
        transaction.compte_id = 999;
        QVERIFY(!m_service->modifier(transaction).est_succes());
        QCOMPARE(m_depotTransaction->trouver(id).compte_id, m_compte_id);
    }

    // ------------------------------------------------------------------
    // Sprint 07 (N-6) : la suppression annulable
    // ------------------------------------------------------------------

    void supprimer_puis_restaurer_rend_une_transaction_identique()
    {
        Transaction a_enregistrer = transaction_valide();
        a_enregistrer.description = QStringLiteral("Courses du marché");
        QVERIFY(m_service->ajouter(a_enregistrer).est_succes());
        const Transaction avant = m_depotTransaction->lister(FiltreTransactions()).first();
        QVERIFY(avant.id > 0);

        QVERIFY(m_service->supprimer_reversiblement(avant.id).est_succes());
        QCOMPARE(nombre_transactions(), 0);
        QVERIFY(m_service->peut_restaurer());
        // La ligne a VRAIMENT quitte la base : aucun fantome, meme si l'application est tuee.
        QCOMPARE(m_depotTransaction->trouver(avant.id).id, 0);

        QVERIFY(m_service->restaurer().est_succes());
        QCOMPARE(nombre_transactions(), 1);

        const Transaction apres = m_depotTransaction->trouver(avant.id);
        QCOMPARE(apres.id, avant.id);                       // MEME identifiant
        QCOMPARE(apres.compte_id, avant.compte_id);
        QCOMPARE(apres.categorie_id, avant.categorie_id);
        QCOMPARE(apres.type, avant.type);
        QCOMPARE(apres.montant, avant.montant);
        QCOMPARE(apres.date_operation, avant.date_operation);
        QCOMPARE(apres.description, avant.description);
        QVERIFY(!m_service->peut_restaurer());
    }

    void restaurer_sans_suppression_annulable_echoue()
    {
        const Resultat resultat = m_service->restaurer();
        QVERIFY(!resultat.est_succes());
        QCOMPARE(resultat.message(), QStringLiteral("Il n'y a plus rien à annuler."));
    }

    void restaurer_deux_fois_ne_recree_pas_de_doublon()
    {
        QVERIFY(m_service->ajouter(transaction_valide()).est_succes());
        const int id = m_depotTransaction->lister(FiltreTransactions()).first().id;
        QVERIFY(m_service->supprimer_reversiblement(id).est_succes());
        QVERIFY(m_service->restaurer().est_succes());

        const Resultat second = m_service->restaurer();
        QVERIFY(!second.est_succes());
        QCOMPARE(nombre_transactions(), 1);
    }

    void une_suppression_definitive_efface_l_annulation_precedente()
    {
        // Deux suppressions successives : seule la derniere doit etre annulable. Sans cela,
        // « Annuler » pourrait ramener une operation que l'utilisateur ne voit plus.
        QVERIFY(m_service->ajouter(transaction_valide()).est_succes());
        const int premier = m_depotTransaction->lister(FiltreTransactions()).first().id;
        QVERIFY(m_service->supprimer_reversiblement(premier).est_succes());

        Transaction seconde = transaction_valide();
        seconde.description = QStringLiteral("Taxi");
        QVERIFY(m_service->ajouter(seconde).est_succes());
        const int second_id = m_depotTransaction->lister(FiltreTransactions()).first().id;
        QVERIFY(m_service->supprimer(second_id).est_succes());

        QVERIFY(!m_service->peut_restaurer());
        QVERIFY(!m_service->restaurer().est_succes());
        QCOMPARE(nombre_transactions(), 0);
    }

    void la_suppression_definitive_ne_laisse_rien_a_restaurer()
    {
        QVERIFY(m_service->ajouter(transaction_valide()).est_succes());
        const int id = m_depotTransaction->lister(FiltreTransactions()).first().id;
        QVERIFY(m_service->supprimer(id).est_succes());
        QVERIFY(!m_service->peut_restaurer());
    }

    void ajouter_emet_le_signal_avec_la_transaction_enregistree()
    {
        // La fenetre s'en sert pour interroger les budgets : le signal doit porter la
        // transaction COMPLETE, identifiant compris, et seulement apres un succes.
        QSignalSpy espion(m_service, &ServiceTransaction::transaction_ajoutee);
        Transaction a_enregistrer = transaction_valide();
        const Resultat resultat = m_service->ajouter(a_enregistrer);
        QVERIFY(resultat.est_succes());
        QCOMPARE(espion.count(), 1);

        Transaction refusee = transaction_valide();
        refusee.montant = 0;                                  // refusee par RM-T1
        QVERIFY(!m_service->ajouter(refusee).est_succes());
        QCOMPARE(espion.count(), 1);                          // aucun signal sur un echec
    }

    void restaurer_n_emet_pas_le_signal_d_ajout()
    {
        // Annuler une suppression n'est pas une nouvelle depense : re-signaler une alerte de
        // budget a ce moment-la serait faux.
        QVERIFY(m_service->ajouter(transaction_valide()).est_succes());
        const int id = m_depotTransaction->lister(FiltreTransactions()).first().id;
        QVERIFY(m_service->supprimer_reversiblement(id).est_succes());

        QSignalSpy espion(m_service, &ServiceTransaction::transaction_ajoutee);
        QVERIFY(m_service->restaurer().est_succes());
        QCOMPARE(espion.count(), 0);
    }
};

DECLARER_TEST(TestServiceTransaction)
#include "test_service_transaction.moc"
