// ----------------------------------------------------------------------------
// test_service_compte.cpp
// Role : verifier les regles metier des comptes (RM-C1 a RM-C3) et le signal S5.
// Module : M2 (comptes) Exigences : EX-C1 a EX-C4, RM-C1 a RM-C3
// Auteur : audit du 02/12/2026 (etape B3) — ces tests n'existaient pas dans la branche
//          m2-comptes : le service y etait livre sans un seul cas de test (defaut M2-7).
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QSignalSpy>

#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/modele/transaction.h"
#include "core/services/service_compte.h"
#include "registre_tests.h"

class TestServiceCompte : public QObject
{
    Q_OBJECT

private:
    GestionnaireBase m_gestionnaire;
    DepotCompte *m_depotCompte = nullptr;
    DepotTransaction *m_depotTransaction = nullptr;
    ServiceCompte *m_service = nullptr;

    // Identifiants des comptes dans l'ordre d'affichage.
    QList<int> identifiants() const
    {
        QList<int> ids;
        for (const Compte &compte : m_service->lister())
            ids.append(compte.id);
        return ids;
    }

    // Ordres dans l'ordre d'affichage : « 1 2 3 ».
    QString ordres() const
    {
        QString texte;
        for (const Compte &compte : m_service->lister())
            texte += QString::number(compte.ordre) + QLatin1Char(' ');
        return texte.trimmed();
    }

    Compte compte_nomme(const QString &nom) const
    {
        for (const Compte &compte : m_service->lister()) {
            if (compte.nom == nom)
                return compte;
        }
        return Compte();
    }

private slots:
    void init()
    {
        QVERIFY(m_gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        m_depotCompte = new DepotCompte(&m_gestionnaire);
        m_depotTransaction = new DepotTransaction(&m_gestionnaire);
        m_service = new ServiceCompte(m_depotCompte, m_depotTransaction, &m_gestionnaire);
    }

    void cleanup()
    {
        delete m_service;
        delete m_depotTransaction;
        delete m_depotCompte;
        m_service = nullptr;
        m_depotTransaction = nullptr;
        m_depotCompte = nullptr;
        m_gestionnaire.fermer();
    }

    // --- RM-C1 : le nom ---

    void lister_est_vide_au_depart()
    {
        QVERIFY(m_service->lister().isEmpty());
    }

    void nom_vide_est_refuse()
    {
        const Resultat resultat = m_service->creer(QString(), 0);
        QVERIFY(!resultat.est_succes());
        QCOMPARE(resultat.message(), QStringLiteral("Le nom du compte est obligatoire."));
        QVERIFY(m_service->lister().isEmpty());
    }

    void nom_fait_d_espaces_est_refuse()
    {
        // Les espaces sont retires AVANT la verification : il ne reste rien.
        const Resultat resultat = m_service->creer(QStringLiteral("    "), 0);
        QVERIFY(!resultat.est_succes());
        QCOMPARE(resultat.message(), QStringLiteral("Le nom du compte est obligatoire."));
    }

    void nom_de_cinquante_caracteres_est_accepte()
    {
        const QString nom(50, QLatin1Char('a'));
        QVERIFY(m_service->creer(nom, 0).est_succes());
        QCOMPARE(m_service->lister().size(), 1);
    }

    void nom_de_cinquante_et_un_caracteres_est_refuse()
    {
        const QString nom(51, QLatin1Char('a'));
        const Resultat resultat = m_service->creer(nom, 0);
        QVERIFY(!resultat.est_succes());
        QCOMPARE(resultat.message(),
                 QStringLiteral("Le nom du compte ne peut pas dépasser 50 caractères."));
    }

    void le_nom_est_nettoye_des_espaces()
    {
        QVERIFY(m_service->creer(QStringLiteral("  Wave  "), 0).est_succes());
        QCOMPARE(m_service->lister().at(0).nom, QStringLiteral("Wave"));
    }

    void doublon_sans_tenir_compte_de_la_casse()
    {
        QVERIFY(m_service->creer(QStringLiteral("Wave"), 0).est_succes());
        const Resultat resultat = m_service->creer(QStringLiteral("WAVE"), 0);
        QVERIFY(!resultat.est_succes());
        QCOMPARE(resultat.message(), QStringLiteral("Un compte porte déjà ce nom."));
        QCOMPARE(m_service->lister().size(), 1);
    }

    void doublon_avec_lettre_accentuee()
    {
        QVERIFY(m_service->creer(QStringLiteral("Épargne"), 0).est_succes());
        QVERIFY(!m_service->creer(QStringLiteral("épargne"), 0).est_succes());
    }

    void doublon_apres_nettoyage()
    {
        QVERIFY(m_service->creer(QStringLiteral("Wave"), 0).est_succes());
        QVERIFY(!m_service->creer(QStringLiteral("   wave   "), 0).est_succes());
    }

    // --- RM-C3 : l'ordre ---

    void la_creation_place_le_compte_en_dernier()
    {
        QVERIFY(m_service->creer(QStringLiteral("A"), 0).est_succes());
        QVERIFY(m_service->creer(QStringLiteral("B"), 0).est_succes());
        QVERIFY(m_service->creer(QStringLiteral("C"), 0).est_succes());

        QCOMPARE(ordres(), QStringLiteral("1 2 3"));
        QCOMPARE(m_service->lister().last().nom, QStringLiteral("C"));
    }

    void la_creation_resiste_a_un_trou_dans_les_ordres()
    {
        // Deux comptes poses avec des ordres 5 et 6 (comme apres une suppression faite
        // par le depot, sans recompaction). « taille + 1 » donnerait 3 et passerait devant.
        Compte premier;
        premier.nom = QStringLiteral("Premier");
        premier.ordre = 5;
        QVERIFY(m_depotCompte->inserer(premier) > 0);

        Compte second;
        second.nom = QStringLiteral("Second");
        second.ordre = 6;
        QVERIFY(m_depotCompte->inserer(second) > 0);

        QVERIFY(m_service->creer(QStringLiteral("Nouveau"), 0).est_succes());

        QCOMPARE(m_service->lister().last().nom, QStringLiteral("Nouveau"));
        QCOMPARE(m_service->lister().last().ordre, 7);
    }

    void deplacer_aux_extremites_ne_change_rien()
    {
        QVERIFY(m_service->creer(QStringLiteral("A"), 0).est_succes());
        QVERIFY(m_service->creer(QStringLiteral("B"), 0).est_succes());
        const QList<int> avant = identifiants();

        QSignalSpy espion(m_service, SIGNAL(comptes_modifies()));

        QVERIFY(m_service->deplacer(avant.first(), haut).est_succes());
        QVERIFY(m_service->deplacer(avant.last(), bas).est_succes());

        QCOMPARE(identifiants(), avant);
        QCOMPARE(ordres(), QStringLiteral("1 2"));
        // Rien n'a change : aucun signal ne doit etre emis.
        QCOMPARE(espion.count(), 0);
    }

    void deplacer_echange_deux_voisins()
    {
        QVERIFY(m_service->creer(QStringLiteral("A"), 0).est_succes());
        QVERIFY(m_service->creer(QStringLiteral("B"), 0).est_succes());
        QVERIFY(m_service->creer(QStringLiteral("C"), 0).est_succes());
        const QList<int> avant = identifiants();

        QVERIFY(m_service->deplacer(avant.at(1), haut).est_succes());

        const QList<int> apres = identifiants();
        QCOMPARE(apres.at(0), avant.at(1));
        QCOMPARE(apres.at(1), avant.at(0));
        QCOMPARE(apres.at(2), avant.at(2));
        QCOMPARE(ordres(), QStringLiteral("1 2 3"));
    }

    void deplacer_un_compte_inconnu_est_refuse()
    {
        QVERIFY(m_service->creer(QStringLiteral("A"), 0).est_succes());
        const Resultat resultat = m_service->deplacer(9999, haut);
        QVERIFY(!resultat.est_succes());
        QCOMPARE(resultat.message(), QStringLiteral("Ce compte n'existe plus."));
    }

    void la_suppression_recompacte_les_ordres()
    {
        QVERIFY(m_service->creer(QStringLiteral("A"), 0).est_succes());
        QVERIFY(m_service->creer(QStringLiteral("B"), 0).est_succes());
        QVERIFY(m_service->creer(QStringLiteral("C"), 0).est_succes());
        QVERIFY(m_service->creer(QStringLiteral("D"), 0).est_succes());

        QVERIFY(m_service->supprimer(identifiants().at(1)).est_succes());

        QCOMPARE(m_service->lister().size(), 3);
        QCOMPARE(ordres(), QStringLiteral("1 2 3"));
        QVERIFY(compte_nomme(QStringLiteral("B")).id == 0);
    }

    void supprimer_un_compte_inconnu_est_refuse()
    {
        const Resultat resultat = m_service->supprimer(9999);
        QVERIFY(!resultat.est_succes());
        QCOMPARE(resultat.message(), QStringLiteral("Ce compte n'existe plus."));
    }

    void la_suppression_emporte_les_transactions_du_compte()
    {
        // Comportement attendu du depot (D-07, cascade). Ce que le service NE fait PAS :
        // demander confirmation ou annoncer le nombre de transactions (defaut M2-9, a
        // traiter en M2-U3). Ce test fixe le comportement actuel pour le rendre visible.
        QVERIFY(m_service->creer(QStringLiteral("Wave"), 0).est_succes());
        const int id = identifiants().first();

        Transaction transaction;
        transaction.compte_id = id;
        transaction.categorie_id = 1;               // « Alimentation », creee au premier lancement
        transaction.type = TypeTransaction::depense;
        transaction.montant = 1200;
        transaction.date_operation = QDate(2026, 11, 20);
        transaction.description = QStringLiteral("Courses");
        QVERIFY(m_depotTransaction->inserer(transaction) > 0);
        QCOMPARE(m_depotTransaction->compter_par_compte(id), 1);

        QVERIFY(m_service->supprimer(id).est_succes());
        QCOMPARE(m_depotTransaction->compter_par_compte(id), 0);
    }

    // --- modification ---

    void la_modification_ne_change_pas_l_ordre()
    {
        QVERIFY(m_service->creer(QStringLiteral("A"), 0).est_succes());
        QVERIFY(m_service->creer(QStringLiteral("B"), 0).est_succes());

        Compte second = compte_nomme(QStringLiteral("B"));
        second.nom = QStringLiteral("Bis");
        QVERIFY(m_service->modifier(second).est_succes());

        QCOMPARE(compte_nomme(QStringLiteral("Bis")).ordre, 2);
        QCOMPARE(ordres(), QStringLiteral("1 2"));
    }

    void la_modification_accepte_un_solde_negatif()
    {
        QVERIFY(m_service->creer(QStringLiteral("Wave"), 0).est_succes());

        Compte compte = compte_nomme(QStringLiteral("Wave"));
        compte.solde_initial = -2500;
        QVERIFY(m_service->modifier(compte).est_succes());

        QCOMPARE(compte_nomme(QStringLiteral("Wave")).solde_initial, qint64(-2500));
    }

    void modifier_un_compte_inconnu_est_refuse()
    {
        QVERIFY(m_service->creer(QStringLiteral("Wave"), 0).est_succes());
        Compte compte = compte_nomme(QStringLiteral("Wave"));
        QVERIFY(m_depotCompte->supprimer(compte.id));

        const Resultat resultat = m_service->modifier(compte);
        QVERIFY(!resultat.est_succes());
        QCOMPARE(resultat.message(), QStringLiteral("Ce compte n'existe plus."));
    }

    void modifier_refuse_un_nom_deja_pris()
    {
        QVERIFY(m_service->creer(QStringLiteral("Wave"), 0).est_succes());
        QVERIFY(m_service->creer(QStringLiteral("Moov"), 0).est_succes());

        Compte second = compte_nomme(QStringLiteral("Moov"));
        second.nom = QStringLiteral("wave");
        const Resultat resultat = m_service->modifier(second);
        QVERIFY(!resultat.est_succes());
        QCOMPARE(resultat.message(), QStringLiteral("Un compte porte déjà ce nom."));
    }

    // --- S5 : le signal ---

    void la_creation_reussie_emet_un_signal()
    {
        QSignalSpy espion(m_service, SIGNAL(comptes_modifies()));
        QVERIFY(m_service->creer(QStringLiteral("Wave"), 0).est_succes());
        QCOMPARE(espion.count(), 1);

        QVERIFY(m_service->creer(QStringLiteral("Moov"), 0).est_succes());
        QCOMPARE(espion.count(), 2);
    }

    void une_creation_refusee_n_emet_aucun_signal()
    {
        QSignalSpy espion(m_service, SIGNAL(comptes_modifies()));
        QVERIFY(!m_service->creer(QString(), 0).est_succes());
        QVERIFY(!m_service->creer(QStringLiteral("    "), 0).est_succes());
        QCOMPARE(espion.count(), 0);
    }
    // --- S2c : les deux lectures que les pages faisaient a travers le depot ---

    void le_solde_additionne_revenus_et_depenses()
    {
        // Depuis S2c, la page des comptes ne calcule plus le solde elle-meme : elle appelle
        // ce service. Le calcul deplace est donc fixe ici, une fois pour toutes.
        QVERIFY(m_service->creer(QStringLiteral("Courant"), 10000).est_succes());
        const Compte compte = m_service->lister().first();

        Transaction revenu;
        revenu.compte_id = compte.id;
        revenu.categorie_id = 1;  // « Alimentation », creee au premier lancement
        revenu.type = TypeTransaction::revenu;
        revenu.montant = 2500;
        revenu.date_operation = QDate(2026, 11, 20);
        QVERIFY(m_depotTransaction->inserer(revenu) > 0);

        Transaction depense = revenu;
        depense.type = TypeTransaction::depense;
        depense.montant = 700;
        QVERIFY(m_depotTransaction->inserer(depense) > 0);

        // 10000 de solde initial, plus 2500 de revenus, moins 700 de depenses.
        QCOMPARE(m_service->solde(compte), qint64(11800));

        // Un compte sans operation : le solde est exactement son solde initial.
        QVERIFY(m_service->creer(QStringLiteral("Livret"), -300).est_succes());
        QCOMPARE(m_service->solde(m_service->lister().last()), qint64(-300));
    }

    void le_nombre_de_transactions_est_celui_du_depot()
    {
        // S2c : c'est le nombre que la confirmation de suppression annonce avant d'agir.
        QVERIFY(m_service->creer(QStringLiteral("Livret"), 0).est_succes());
        const Compte compte = m_service->lister().first();
        QCOMPARE(m_service->nombre_transactions(compte.id), 0);

        Transaction transaction;
        transaction.compte_id = compte.id;
        transaction.categorie_id = 1;
        transaction.type = TypeTransaction::depense;
        transaction.montant = 500;
        transaction.date_operation = QDate(2026, 11, 21);
        QVERIFY(m_depotTransaction->inserer(transaction) > 0);
        QVERIFY(m_depotTransaction->inserer(transaction) > 0);

        QCOMPARE(m_service->nombre_transactions(compte.id), 2);
    }
};

DECLARER_TEST(TestServiceCompte)
#include "test_service_compte.moc"
