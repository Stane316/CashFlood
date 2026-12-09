// ----------------------------------------------------------------------------
// test_service_budget.cpp
// Rôle    : vérifie les règles RM-B1/RM-B2 et l'écriture atomique de ServiceBudget.
// Module  : M5 (budgets et réglages)   Exigences : EX-B2 à EX-B5 · RM-B1 · RM-B2
// Auteur  : Fulbert                     Date : 03/12/2026
// Remarque: base « :memory: » à chaque test. Le jeu d'essai de progression vient de la
//           fiche M5, partie 3.4 (catégories 1 = Alimentation, 2 = Transport, 9 = Divers).
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QSignalSpy>
#include <QSqlQuery>

#include "core/donnees/depot_budget.h"
#include "core/donnees/depot_parametre.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/modele/alerte_budget.h"
#include "core/modele/transaction.h"
#include "core/services/service_budget.h"
#include "core/services/service_parametres.h"
#include "registre_tests.h"

class TestServiceBudget : public QObject
{
    Q_OBJECT

private:
    GestionnaireBase m_gestionnaire;
    DepotBudget *m_depot_budget = nullptr;
    DepotParametre *m_depot_parametre = nullptr;
    DepotTransaction *m_depot_transaction = nullptr;
    ServiceParametres *m_parametres = nullptr;
    ServiceBudget *m_service = nullptr;
    int m_compte = 0;

    qint64 compter(const QString &table)
    {
        QSqlQuery requete(m_gestionnaire.base());
        if (!requete.exec(QStringLiteral("SELECT COUNT(*) FROM ") + table) || !requete.next()) {
            return -1;
        }
        return requete.value(0).toLongLong();
    }

    void ajouter(TypeTransaction type, qint64 montant, int categorie, const QDate &date)
    {
        Transaction t;
        t.compte_id = m_compte;
        t.categorie_id = categorie;
        t.type = type;
        t.montant = montant;
        t.date_operation = date;
        QVERIFY(m_depot_transaction->inserer(t) > 0);
    }

    // Le jeu d'essai commun aux tests de progression (voir la fiche M5, partie 3.4).
    void remplir_le_jeu_d_essai()
    {
        ajouter(TypeTransaction::depense, 20000, 1, QDate(2026, 11, 3));
        ajouter(TypeTransaction::depense, 5000, 1, QDate(2026, 11, 10));
        ajouter(TypeTransaction::depense, 7000, 1, QDate(2026, 10, 31));
        ajouter(TypeTransaction::depense, 9000, 1, QDate(2026, 12, 1));
        ajouter(TypeTransaction::depense, 8000, 2, QDate(2026, 11, 12));
        ajouter(TypeTransaction::depense, 1000, 2, QDate(2026, 11, 25));
        ajouter(TypeTransaction::depense, 3000, 9, QDate(2026, 11, 5));
        ajouter(TypeTransaction::revenu, 99000, 1, QDate(2026, 11, 20));
        QVERIFY(m_service->creer(QStringLiteral("Courses"), 50000, QList<int>() << 1).est_succes());
        QVERIFY(m_service->creer(QStringLiteral("Mobilité"), 8000, QList<int>() << 2).est_succes());
        QVERIFY(m_service->creer(QStringLiteral("Quotidien"), 40000,
                                 QList<int>() << 1 << 2)
                    .est_succes());
    }

private slots:
    void init()
    {
        QVERIFY(m_gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        QSqlQuery requete(m_gestionnaire.base());
        QVERIFY(
            requete.exec(QStringLiteral("INSERT INTO comptes (nom, ordre) VALUES ('Caisse', 1)")));
        m_compte = requete.lastInsertId().toInt();
        requete.finish();

        m_depot_budget = new DepotBudget(&m_gestionnaire);
        m_depot_parametre = new DepotParametre(&m_gestionnaire);
        m_depot_transaction = new DepotTransaction(&m_gestionnaire);
        m_parametres = new ServiceParametres(m_depot_parametre);
        m_service = new ServiceBudget(m_depot_budget, m_depot_transaction, m_parametres,
                                      &m_gestionnaire);
    }

    void cleanup()
    {
        delete m_service;
        delete m_parametres;
        delete m_depot_transaction;
        delete m_depot_parametre;
        delete m_depot_budget;
        m_gestionnaire.fermer();
    }

    // ---- créer : les règles RM-B1 ----
    void creer_un_budget_valide()
    {
        const Resultat r = m_service->creer(QStringLiteral("Courses"), 50000, QList<int>() << 1);
        QVERIFY(r.est_succes());
        QVERIFY(r.id_cree() > 0);
        QCOMPARE(m_service->lister().size(), 1);
    }

    void un_nom_vide_ou_d_espaces_est_refuse()
    {
        QVERIFY(!m_service->creer(QString(), 1000, QList<int>() << 1).est_succes());
        QVERIFY(!m_service->creer(QStringLiteral(" "), 1000, QList<int>() << 1).est_succes());
        QCOMPARE(compter(QStringLiteral("budgets")), qint64(0));
    }

    void le_nom_est_nettoye_des_espaces()
    {
        QVERIFY(
            m_service->creer(QStringLiteral(" Courses "), 1000, QList<int>() << 1).est_succes());
        QCOMPARE(m_service->lister().first().nom, QStringLiteral("Courses"));
    }

    void un_nom_de_50_caracteres_passe_51_est_refuse()
    {
        QVERIFY(
            m_service->creer(QString(50, QLatin1Char('a')), 1000, QList<int>() << 1).est_succes());
        QVERIFY(
            !m_service->creer(QString(51, QLatin1Char('a')), 1000, QList<int>() << 1).est_succes());
    }

    void le_plafond_doit_etre_strictement_positif()
    {
        // On vérifie aussi le MESSAGE : sans cela, c'est la contrainte de la base qui
        // refuserait, avec un message générique, et le test passerait quand même.
        const Resultat nul = m_service->creer(QStringLiteral("X"), 0, QList<int>() << 1);
        QVERIFY(!nul.est_succes());
        QVERIFY(nul.message().contains(QStringLiteral("plafond")));
        QVERIFY(!m_service->creer(QStringLiteral("X"), -500, QList<int>() << 1).est_succes());
        QVERIFY(m_service->creer(QStringLiteral("X"), 1, QList<int>() << 1).est_succes());
    }

    void le_plafond_maximal_passe_un_de_plus_est_refuse()
    {
        QVERIFY(m_service->creer(QStringLiteral("A"), ServiceBudget::plafond_max(),
                                 QList<int>() << 1)
                    .est_succes());
        QVERIFY(!m_service->creer(QStringLiteral("B"), ServiceBudget::plafond_max() + 1,
                                  QList<int>() << 1)
                     .est_succes());
    }

    void au_moins_une_categorie_est_exigee()
    {
        QVERIFY(!m_service->creer(QStringLiteral("X"), 1000, QList<int>()).est_succes());
        QCOMPARE(compter(QStringLiteral("budgets")), qint64(0));
    }

    void une_categorie_d_identifiant_nul_donne_le_message_six()
    {
        // La fiche ne prévoit que six messages : un identifiant qui n'existe pas (0, négatif,
        // ou 999) est une catégorie inconnue, donc le message 6, et rien ne reste en base.
        const Resultat r = m_service->creer(QStringLiteral("X"), 1000, QList<int>() << 0);
        QVERIFY(!r.est_succes());
        QCOMPARE(r.message(),
                 QStringLiteral("Impossible d'enregistrer le budget. Vérifiez que les "
                                "catégories choisies existent encore."));
        QCOMPARE(compter(QStringLiteral("budgets")), qint64(0));
        QCOMPARE(compter(QStringLiteral("budget_categories")), qint64(0));
    }

    void un_doublon_avec_un_identifiant_nul_donne_aussi_le_message_six()
    {
        // Le retrait des doublons ne doit pas masquer l'erreur : la liste reste refusée.
        const Resultat r = m_service->creer(QStringLiteral("X"), 1000, QList<int>() << 0 << 0 << 1);
        QVERIFY(!r.est_succes());
        QVERIFY(r.message().startsWith(QStringLiteral("Impossible d'enregistrer le budget.")));
        QCOMPARE(compter(QStringLiteral("budgets")), qint64(0));
    }

    void les_doublons_de_categories_sont_retires()
    {
        QVERIFY(
            m_service->creer(QStringLiteral("X"), 1000, QList<int>() << 1 << 1 << 2).est_succes());
        QCOMPARE(m_service->lister().first().categories_ids, QList<int>() << 1 << 2);
    }

    void une_categorie_inconnue_est_refusee_et_ne_laisse_aucun_budget()
    {
        // Le cœur de l'atomicité (E15) : le budget est écrit AVANT l'échec de la liaison,
        // et la transaction du service l'efface.
        const Resultat r = m_service->creer(QStringLiteral("X"), 1000, QList<int>() << 1 << 999);
        QVERIFY(!r.est_succes());
        QVERIFY(!r.message().isEmpty());
        QCOMPARE(compter(QStringLiteral("budgets")), qint64(0));
        QCOMPARE(compter(QStringLiteral("budget_categories")), qint64(0));
    }

    // ---- modifier ----
    void modifier_change_les_valeurs()
    {
        const int id =
            int(m_service->creer(QStringLiteral("Avant"), 1000, QList<int>() << 1).id_cree());
        Budget b = m_service->lister().first();
        QCOMPARE(b.id, id);
        b.nom = QStringLiteral("Apres");
        b.plafond = 2000;
        b.categories_ids = QList<int>() << 2 << 3;
        QVERIFY(m_service->modifier(b).est_succes());
        const Budget lu = m_service->lister().first();
        QCOMPARE(lu.nom, QStringLiteral("Apres"));
        QCOMPARE(lu.plafond, qint64(2000));
        QCOMPARE(lu.categories_ids, QList<int>() << 2 << 3);
    }

    void modifier_un_budget_inconnu_donne_une_erreur()
    {
        Budget b;
        b.id = 999;
        b.nom = QStringLiteral("X");
        b.plafond = 1000;
        b.categories_ids = QList<int>() << 1;
        QVERIFY(!m_service->modifier(b).est_succes());
    }

    void une_modification_refusee_ne_change_rien()
    {
        // Les catégories sont effacées PUIS remises : si la remise échoue, la transaction
        // doit rendre au budget ses anciennes catégories.
        m_service->creer(QStringLiteral("Avant"), 1000, QList<int>() << 1 << 2);
        Budget b = m_service->lister().first();
        b.nom = QStringLiteral("Apres");
        b.categories_ids = QList<int>() << 3 << 999;
        QVERIFY(!m_service->modifier(b).est_succes());
        const Budget lu = m_service->lister().first();
        QCOMPARE(lu.nom, QStringLiteral("Avant"));
        QCOMPARE(lu.categories_ids, QList<int>() << 1 << 2);
    }

    void modifier_refuse_les_memes_saisies_que_creer()
    {
        m_service->creer(QStringLiteral("A"), 1000, QList<int>() << 1);
        Budget b = m_service->lister().first();
        b.plafond = 0;
        QVERIFY(!m_service->modifier(b).est_succes());
        b.plafond = 1000;
        b.categories_ids.clear();
        QVERIFY(!m_service->modifier(b).est_succes());
    }

    // ---- supprimer ----
    void supprimer_un_budget()
    {
        const int id =
            int(m_service->creer(QStringLiteral("A"), 1000, QList<int>() << 1).id_cree());
        QVERIFY(m_service->supprimer(id).est_succes());
        QVERIFY(m_service->lister().isEmpty());
    }

    void supprimer_un_budget_inconnu_donne_une_erreur()
    {
        QVERIFY(!m_service->supprimer(999).est_succes());
    }

    // ---- signal ----
    void le_signal_part_une_fois_par_succes_et_jamais_par_echec()
    {
        QSignalSpy espion(m_service, &ServiceBudget::budgets_modifies);
        QVERIFY(!m_service->creer(QString(), 1000, QList<int>() << 1).est_succes());
        QVERIFY(!m_service->creer(QStringLiteral("X"), 1000, QList<int>() << 999).est_succes());
        QCOMPARE(espion.count(), 0);

        const int id =
            int(m_service->creer(QStringLiteral("X"), 1000, QList<int>() << 1).id_cree());
        QCOMPARE(espion.count(), 1);
        Budget b = m_service->lister().first();
        b.nom = QStringLiteral("Y");
        QVERIFY(m_service->modifier(b).est_succes());
        QCOMPARE(espion.count(), 2);
        QVERIFY(m_service->supprimer(id).est_succes());
        QCOMPARE(espion.count(), 3);
        QVERIFY(!m_service->supprimer(id).est_succes());
        QCOMPARE(espion.count(), 3);
    }

    // ---- progressions (RM-B2) ----
    void aucune_progression_sans_budget()
    {
        QVERIFY(m_service->progressions(QDate(2026, 11, 15)).isEmpty());
    }

    void progressions_mois_calendaire()
    {
        remplir_le_jeu_d_essai();
        const QList<ProgressionBudget> p = m_service->progressions(QDate(2026, 11, 15));
        QCOMPARE(p.size(), 3);
        QCOMPARE(p.at(0).periode.debut(), QDate(2026, 11, 1));
        QCOMPARE(p.at(0).periode.fin(), QDate(2026, 11, 30));

        // Courses : 20 000 + 5 000 (le 31 octobre et le 1er décembre sont hors période ;
        // le revenu de 99 000 n'est pas une dépense).
        QCOMPARE(p.at(0).depense, qint64(25000));
        QCOMPARE(p.at(0).reste(), qint64(25000));
        QCOMPARE(p.at(0).pourcentage(), 50);
        QVERIFY(!p.at(0).est_depasse());

        // Mobilité : 8 000 + 1 000 = 9 000 pour un plafond de 8 000 -> dépassé.
        QCOMPARE(p.at(1).depense, qint64(9000));
        QCOMPARE(p.at(1).reste(), qint64(-1000));
        QCOMPARE(p.at(1).pourcentage(), 113);
        QVERIFY(p.at(1).est_depasse());

        // Quotidien : alimentation + transport = 25 000 + 9 000 ; le Divers (3 000) n'y est
        // pas.
        QCOMPARE(p.at(2).depense, qint64(34000));
        QCOMPARE(p.at(2).pourcentage(), 85);
        QVERIFY(!p.at(2).est_depasse());
    }

    void progressions_avec_un_jour_de_debut_personnalise()
    {
        remplir_le_jeu_d_essai();
        QVERIFY(m_parametres->definir_jour_debut_mois(15).est_succes());

        // Le 15 novembre : période du 15 novembre au 14 décembre.
        QList<ProgressionBudget> p = m_service->progressions(QDate(2026, 11, 15));
        QCOMPARE(p.at(0).periode.debut(), QDate(2026, 11, 15));
        QCOMPARE(p.at(0).periode.fin(), QDate(2026, 12, 14));
        QCOMPARE(p.at(0).depense, qint64(9000));  // le 1er décembre
        QCOMPARE(p.at(1).depense, qint64(1000));  // le 25 novembre
        QCOMPARE(p.at(2).depense, qint64(10000));

        // Le 14 novembre : on est encore dans la période précédente (15 octobre au
        // 14 novembre).
        p = m_service->progressions(QDate(2026, 11, 14));
        QCOMPARE(p.at(0).periode.debut(), QDate(2026, 10, 15));
        QCOMPARE(p.at(0).depense, qint64(32000)); // 7 000 + 20 000 + 5 000
        QCOMPARE(p.at(1).depense, qint64(8000));
        QCOMPARE(p.at(2).depense, qint64(40000));
        QCOMPARE(p.at(2).pourcentage(), 100);
        QVERIFY(!p.at(2).est_depasse());         // 40 000 = plafond : PAS dépassé
    }

    void la_periode_courante_suit_le_reglage()
    {
        QCOMPARE(m_service->periode_courante(QDate(2026, 11, 15)).debut(), QDate(2026, 11, 1));
        QVERIFY(m_parametres->definir_jour_debut_mois(20).est_succes());
        const PeriodeBudgetaire p = m_service->periode_courante(QDate(2026, 11, 15));
        QCOMPARE(p.debut(), QDate(2026, 10, 20));
        QCOMPARE(p.fin(), QDate(2026, 11, 19));
    }

    void un_budget_sans_depense_affiche_zero()
    {
        QVERIFY(m_service->creer(QStringLiteral("Vide"), 1000, QList<int>() << 3).est_succes());
        const QList<ProgressionBudget> p = m_service->progressions(QDate(2026, 11, 15));
        QCOMPARE(p.first().depense, qint64(0));
        QCOMPARE(p.first().pourcentage(), 0);
    }

    // ---- données entrantes invalides ----
    void une_date_invalide_ne_somme_jamais_toutes_les_transactions()
    {
        // Sans ce garde-fou, PeriodeBudgetaire::contenant() renvoie une période invalide,
        // DepotTransaction::total_depenses() ignore alors les bornes et additionne tout.
        ajouter(TypeTransaction::depense, 20000, 1, QDate(2026, 11, 3));
        QVERIFY(m_service->creer(QStringLiteral("Courses"), 50000, QList<int>() << 1).est_succes());
        QVERIFY(m_service->progressions(QDate()).isEmpty());
    }

    void la_periode_d_une_date_invalide_est_invalide()
    {
        QVERIFY(!m_service->periode_courante(QDate()).est_valide());
    }

    void supprimer_un_identifiant_invalide_ne_touche_rien()
    {
        const int id =
            int(m_service->creer(QStringLiteral("A"), 1000, QList<int>() << 1).id_cree());
        QVERIFY(!m_service->supprimer(0).est_succes());
        QVERIFY(!m_service->supprimer(-5).est_succes());
        QCOMPARE(m_service->lister().size(), 1);
        QCOMPARE(m_service->lister().first().id, id);
    }

    // ---- gardes : un service construit avant ses dépôts (revue du 03/12) ----

    void un_service_sans_depot_ne_plante_pas()
    {
        // Même convention que ServiceTransaction (M4-S2) : un message, jamais un plantage.
        // Avant ce garde, lister() donnait une segmentation fault.
        ServiceBudget sans_depot(nullptr, nullptr, nullptr, nullptr);

        QVERIFY(sans_depot.lister().isEmpty());
        QVERIFY(sans_depot.progressions(QDate(2026, 11, 15)).isEmpty());
        QVERIFY(!sans_depot.periode_courante(QDate(2026, 11, 15)).est_valide());

        const QString attendu = QStringLiteral("Le service des budgets n'est pas initialisé.");
        QCOMPARE(sans_depot.creer(QStringLiteral("X"), 1000, QList<int>() << 1).message(), attendu);
        QCOMPARE(sans_depot.supprimer(1).message(), attendu);

        Budget b;
        b.id = 1;
        b.nom = QStringLiteral("X");
        b.plafond = 1000;
        b.categories_ids = QList<int>() << 1;
        QCOMPARE(sans_depot.modifier(b).message(), attendu);
    }

    void un_service_sans_depot_n_emet_aucun_signal()
    {
        ServiceBudget sans_depot(nullptr, nullptr, nullptr, nullptr);
        QSignalSpy espion(&sans_depot, &ServiceBudget::budgets_modifies);
        sans_depot.creer(QStringLiteral("X"), 1000, QList<int>() << 1);
        sans_depot.supprimer(1);
        QCOMPARE(espion.count(), 0);
    }

    // ---- PQ-6 : un budget dont la dernière catégorie a été supprimée ----------

    void un_budget_sans_categorie_ne_compte_pas_tout_l_historique()
    {
        // Tant que M3-S7 n'existe pas, un budget peut survivre sans catégorie. Sa
        // progression doit alors valoir 0 — et surtout pas la somme de toutes les dépenses,
        // ce que ferait un total_depenses() appelé sans filtre de catégorie.
        QVERIFY(m_service->creer(QStringLiteral("Seul"), 1000, QList<int>() << 1).est_succes());
        ajouter(TypeTransaction::depense, 7000, 2, QDate(2026, 11, 10));

        QSqlQuery requete(m_gestionnaire.base());
        QVERIFY(requete.exec(QStringLiteral("DELETE FROM categories WHERE id = 1")));
        requete.finish();

        const QList<ProgressionBudget> p = m_service->progressions(QDate(2026, 11, 15));
        QCOMPARE(p.size(), 1);
        QVERIFY(p.first().budget.categories_ids.isEmpty());
        QCOMPARE(p.first().depense, qint64(0));
        QCOMPARE(p.first().pourcentage(), 0);
    }

    // ---- RM-B1 : la longueur se compte en caractères, pas en octets -----------

    void un_nom_de_cinquante_caracteres_accentues_passe()
    {
        // « é » fait deux octets en UTF-8 et une seule unité en QString : une borne comptée
        // en octets refuserait un nom parfaitement valide.
        QVERIFY(m_service->creer(QStringLiteral("é").repeated(50), 1000, QList<int>() << 1)
                    .est_succes());
        const Resultat trop_long =
            m_service->creer(QStringLiteral("é").repeated(51), 1000, QList<int>() << 1);
        QVERIFY(!trop_long.est_succes());
        QCOMPARE(trop_long.message(),
                 QStringLiteral("Le nom du budget ne peut pas dépasser 50 caractères."));
    }

    // ------------------------------------------------------------------
    // Sprint 07 (N-6) : ce qu'une depense fait franchir
    //
    // La question se pose APRES l'enregistrement : la transaction est deja en base, donc
    // deja comptee par progressions(). C'est la situation reelle, et c'est ce que ces cas
    // reproduisent. La date de reference est passee explicitement pour que les cas ne
    // dependent pas du jour ou ils tournent.
    // ------------------------------------------------------------------

    void une_depense_qui_franchit_80_pour_cent_est_signalee()
    {
        QVERIFY(m_service->creer(QStringLiteral("Courses"), 50000, QList<int>() << 1).est_succes());
        ajouter(TypeTransaction::depense, 38000, 1, QDate(2026, 11, 10));
        ajouter(TypeTransaction::depense, 5000, 1, QDate(2026, 11, 12));   // 43 000 / 50 000

        const QList<AlerteBudget> alertes = m_service->alertes_de_depense(
            TypeTransaction::depense, 1, 5000, QDate(2026, 11, 12), QDate(2026, 11, 12));
        QCOMPARE(alertes.size(), 1);
        QCOMPARE(alertes.first().nom, QStringLiteral("Courses"));
        QCOMPARE(alertes.first().type, AlerteBudget::Type::seuil_80);
        QCOMPARE(alertes.first().pourcentage, 86);
        QCOMPARE(alertes.first().depassement, qint64(0));
    }

    void l_alerte_de_80_pour_cent_ne_se_repete_pas_dans_la_periode()
    {
        QVERIFY(m_service->creer(QStringLiteral("Courses"), 50000, QList<int>() << 1).est_succes());
        ajouter(TypeTransaction::depense, 38000, 1, QDate(2026, 11, 10));
        ajouter(TypeTransaction::depense, 5000, 1, QDate(2026, 11, 12));
        QCOMPARE(m_service->alertes_de_depense(TypeTransaction::depense, 1, 5000,
                                               QDate(2026, 11, 12), QDate(2026, 11, 12)).size(),
                 1);

        // Une deuxieme depense qui reste au-dessus de 80 % ne redit rien.
        ajouter(TypeTransaction::depense, 1000, 1, QDate(2026, 11, 13));
        const QList<AlerteBudget> secondes = m_service->alertes_de_depense(
            TypeTransaction::depense, 1, 1000, QDate(2026, 11, 13), QDate(2026, 11, 13));
        QCOMPARE(secondes.size(), 0);

        // Mais un depassement, lui, se signale toujours.
        ajouter(TypeTransaction::depense, 8000, 1, QDate(2026, 11, 14));   // 52 000
        const QList<AlerteBudget> depassement = m_service->alertes_de_depense(
            TypeTransaction::depense, 1, 8000, QDate(2026, 11, 14), QDate(2026, 11, 14));
        QCOMPARE(depassement.size(), 1);
        QCOMPARE(depassement.first().type, AlerteBudget::Type::depassement);
        QCOMPARE(depassement.first().depassement, qint64(2000));
    }

    void chaque_depense_au_dessus_du_plafond_est_signalee()
    {
        QVERIFY(m_service->creer(QStringLiteral("Courses"), 10000, QList<int>() << 1).est_succes());
        ajouter(TypeTransaction::depense, 9000, 1, QDate(2026, 11, 5));
        // 80 % franchi : 9 000 / 10 000 = 90 %
        QCOMPARE(m_service->alertes_de_depense(TypeTransaction::depense, 1, 9000,
                                               QDate(2026, 11, 5), QDate(2026, 11, 5)).size(),
                 1);

        ajouter(TypeTransaction::depense, 2000, 1, QDate(2026, 11, 6));    // 11 000 : depasse
        const QList<AlerteBudget> premier = m_service->alertes_de_depense(
            TypeTransaction::depense, 1, 2000, QDate(2026, 11, 6), QDate(2026, 11, 6));
        QCOMPARE(premier.size(), 1);
        QCOMPARE(premier.first().depassement, qint64(1000));

        ajouter(TypeTransaction::depense, 500, 1, QDate(2026, 11, 7));     // 11 500 : encore
        const QList<AlerteBudget> second = m_service->alertes_de_depense(
            TypeTransaction::depense, 1, 500, QDate(2026, 11, 7), QDate(2026, 11, 7));
        QCOMPARE(second.size(), 1);
        QCOMPARE(second.first().depassement, qint64(1500));
    }

    void un_budget_sans_plafond_ne_peut_pas_exister()
    {
        // Cas limite de la fiche : « budget sans plafond (0) -> aucune alerte ».
        // Le schema repond avant le code : la colonne est « CHECK (plafond > 0) ». Un tel
        // budget ne peut donc pas naitre, ni par le service (RM-B1) ni par le depot.
        // La garde « plafond <= 0 » de alertes_de_depense() reste ECRITE, en defense : elle
        // ne sera jamais atteinte par une donnee de la base, et c'est tant mieux.
        Budget impossible;
        impossible.nom = QStringLiteral("Sans plafond");
        impossible.plafond = 0;
        impossible.categories_ids = QList<int>() << 1;
        QCOMPARE(m_depot_budget->inserer(impossible), 0);
        QVERIFY(!m_service->creer(QStringLiteral("Sans plafond"), 0,
                                  QList<int>() << 1)
                     .est_succes());
        QCOMPARE(m_service->lister().size(), 0);
    }

    void une_depense_hors_de_la_periode_de_reference_ne_signale_rien()
    {
        QVERIFY(m_service->creer(QStringLiteral("Courses"), 10000, QList<int>() << 1).est_succes());
        ajouter(TypeTransaction::depense, 9500, 1, QDate(2026, 10, 5));    // mois precedent
        QCOMPARE(m_service->alertes_de_depense(TypeTransaction::depense, 1, 9500,
                                               QDate(2026, 10, 5), QDate(2026, 11, 12)).size(),
                 0);
    }

    void un_revenu_ne_signale_rien()
    {
        QVERIFY(m_service->creer(QStringLiteral("Courses"), 10000, QList<int>() << 1).est_succes());
        ajouter(TypeTransaction::revenu, 50000, 1, QDate(2026, 11, 12));
        QCOMPARE(m_service->alertes_de_depense(TypeTransaction::revenu, 1, 50000,
                                               QDate(2026, 11, 12), QDate(2026, 11, 12)).size(),
                 0);
    }

    void une_categorie_non_couverte_ne_signale_rien()
    {
        QVERIFY(m_service->creer(QStringLiteral("Courses"), 10000, QList<int>() << 1).est_succes());
        ajouter(TypeTransaction::depense, 9500, 7, QDate(2026, 11, 12));   // categorie 7
        QCOMPARE(m_service->alertes_de_depense(TypeTransaction::depense, 7, 9500,
                                               QDate(2026, 11, 12), QDate(2026, 11, 12)).size(),
                 0);
    }

    void deux_budgets_franchis_par_une_seule_depense_donnent_deux_alertes()
    {
        // « Courses » couvre la categorie 1, « Quotidien » couvre 1 et 2 : une depense de la
        // categorie 1 doit avertir les DEUX. C'est la pile de toasts qui les empilera.
        QVERIFY(m_service->creer(QStringLiteral("Courses"), 10000, QList<int>() << 1).est_succes());
        QVERIFY(m_service->creer(QStringLiteral("Quotidien"), 10000,
                                 QList<int>() << 1 << 2)
                    .est_succes());
        ajouter(TypeTransaction::depense, 9000, 1, QDate(2026, 11, 12));   // 90 % des deux

        const QList<AlerteBudget> alertes = m_service->alertes_de_depense(
            TypeTransaction::depense, 1, 9000, QDate(2026, 11, 12), QDate(2026, 11, 12));
        QCOMPARE(alertes.size(), 2);
    }

    void oublier_les_alertes_permet_de_signaler_a_nouveau()
    {
        // Apres une reinitialisation des donnees, les alertes de la session precedente ne
        // doivent pas empecher la premiere alerte des donnees neuves.
        QVERIFY(m_service->creer(QStringLiteral("Courses"), 10000, QList<int>() << 1).est_succes());
        ajouter(TypeTransaction::depense, 9000, 1, QDate(2026, 11, 12));
        QCOMPARE(m_service->alertes_de_depense(TypeTransaction::depense, 1, 9000,
                                               QDate(2026, 11, 12), QDate(2026, 11, 12)).size(),
                 1);
        m_service->oublier_alertes();
        QCOMPARE(m_service->alertes_de_depense(TypeTransaction::depense, 1, 9000,
                                               QDate(2026, 11, 12), QDate(2026, 11, 12)).size(),
                 1);
    }

    void le_seuil_du_produit_est_80_pour_cent()
    {
        // Une seule verite : tableau de bord, page Budgets et notifications lisent ce seuil.
        QCOMPARE(ServiceBudget::seuil_alerte(), 80);
    }
};

DECLARER_TEST(TestServiceBudget)
#include "test_service_budget.moc"
