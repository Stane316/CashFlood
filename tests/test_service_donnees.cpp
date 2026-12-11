// ----------------------------------------------------------------------------
// test_service_donnees.cpp
// Rôle    : vérifie la sauvegarde et la réinitialisation de ServiceDonnees (M7, S2).
// Module  : M7 (réinitialisation et sauvegarde)   Exigences : EX-D1 à EX-D3 · RM-D1 · RM-D2 · D-11
// Auteur  : Fulbert                     Date : 03/12/2026
// Remarque: un VRAI fichier dans un dossier temporaire : une sauvegarde copie un fichier, ce
//           qui est impossible à tester avec ":memory:".
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QFile>
#include <QFileInfo>
#include <QSignalSpy>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>

#include "core/donnees/depot_budget.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_parametre.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/services/service_donnees.h"
#include "registre_tests.h"

// Service dont la vérification de copie répond toujours faux : c'est le seul moyen de mettre à
// l'épreuve la garde de sauvegarder() (« la copie n'est renommée qu'une fois vérifiée »).
// Pas de Q_OBJECT : cette sous-classe n'ajoute ni signal ni slot.
class ServiceDonneesVerificationKO : public ServiceDonnees
{
public:
    using ServiceDonnees::ServiceDonnees;

    bool verifier_sauvegarde(const QString &) const override { return false; }
};

class TestServiceDonnees : public QObject
{
    Q_OBJECT

public:
    // Nombre de catégories créées par GestionnaireBase (décision PQ-5). Un enum, pas un
    // "static const int" : QCOMPARE prend ses arguments par référence.
    enum { NB_CATEGORIES_PAR_DEFAUT = 9 };

private:
    QTemporaryDir m_dossier;
    GestionnaireBase m_gestionnaire;
    DepotCompte *m_depot_compte = nullptr;
    DepotTransaction *m_depot_transaction = nullptr;
    DepotBudget *m_depot_budget = nullptr;
    DepotCategorie *m_depot_categorie = nullptr;
    ServiceDonnees *m_service = nullptr;

    QString chemin(const QString &nom) const { return m_dossier.filePath(nom); }

    // Exécute une requête SQL de préparation et renvoie l'id inséré.
    int executer(const QString &sql)
    {
        QSqlQuery requete(m_gestionnaire.base());
        if (!requete.exec(sql)) {
            return -1;
        }
        return requete.lastInsertId().toInt();
    }

    // Compte les lignes d'une table dans la base OUVERTE.
    int compter(const QString &table)
    {
        QSqlQuery requete(m_gestionnaire.base());
        if (!requete.exec(QStringLiteral("SELECT COUNT(*) FROM ") + table) || !requete.next()) {
            return -1;
        }
        return requete.value(0).toInt();
    }

    // Garnit la base : 1 compte, 2 transactions, 1 budget, 1 catégorie personnalisée, 1 réglage.
    void garnir()
    {
        // Les identifiants de catégories changent après une réinitialisation (AUTOINCREMENT) :
        // on prend une catégorie qui existe, au lieu d'écrire "1" en dur.
        QSqlQuery premiere(m_gestionnaire.base());
        QVERIFY(premiere.exec(QStringLiteral("SELECT MIN(id) FROM categories")) && premiere.next());
        const int categorie = premiere.value(0).toInt();
        premiere.finish();

        const int compte = executer(
            QStringLiteral("INSERT INTO comptes (nom, ordre) VALUES ('Mobile money', 1)"));
        QVERIFY(compte > 0);

        const int perso = executer(
            QStringLiteral("INSERT INTO categories (nom, est_systeme) VALUES ('Tontine', 0)"));
        QVERIFY(perso > 0);

        QVERIFY(executer(QStringLiteral("INSERT INTO transactions "
                                        "(compte_id, categorie_id, type, montant, date_operation) "
                                        "VALUES (%1, %2, 'depense', 1500, '2026-11-01')")
                             .arg(compte)
                             .arg(categorie))
                > 0);
        QVERIFY(executer(QStringLiteral("INSERT INTO transactions "
                                        "(compte_id, categorie_id, type, montant, date_operation) "
                                        "VALUES (%1, %2, 'revenu', 20000, '2026-11-02')")
                             .arg(compte)
                             .arg(perso))
                > 0);

        const int budget = executer(
            QStringLiteral("INSERT INTO budgets (nom, plafond) VALUES ('Mensuel', 50000)"));
        QVERIFY(budget > 0);
        QVERIFY(executer(QStringLiteral("INSERT INTO budget_categories (budget_id, categorie_id) "
                                        "VALUES (%1, %2)")
                             .arg(budget)
                             .arg(categorie))
                >= 0);

        DepotParametre depot(&m_gestionnaire);
        QVERIFY(depot.definir(QStringLiteral("jour_debut_mois"), QStringLiteral("15")));
    }

    // Lit la base de sauvegarde (autre fichier) et renvoie le nombre de comptes qu'elle contient.
    int comptes_dans(const QString &fichier)
    {
        int nombre = -1;
        {
            QSqlDatabase base = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"),
                                                           QStringLiteral("test_lecture"));
            base.setDatabaseName(fichier);
            // La copie se lit sans jamais être modifiée : c'est ce que fera la restauration.
            base.setConnectOptions(QStringLiteral("QSQLITE_OPEN_READONLY"));
            if (base.open()) {
                QSqlQuery requete(base);
                if (requete.exec(QStringLiteral("SELECT COUNT(*) FROM comptes")) &&
                    requete.next()) {
                    nombre = requete.value(0).toInt();
                }
                requete.finish();
                base.close();
            }
        }
        QSqlDatabase::removeDatabase(QStringLiteral("test_lecture"));
        return nombre;
    }

private slots:
    void initTestCase() { QVERIFY(m_dossier.isValid()); }

    void init()
    {
        QVERIFY(m_gestionnaire.ouvrir(chemin(QStringLiteral("base.db"))).est_succes());
        m_depot_compte = new DepotCompte(&m_gestionnaire);
        m_depot_transaction = new DepotTransaction(&m_gestionnaire);
        m_depot_budget = new DepotBudget(&m_gestionnaire);
        m_depot_categorie = new DepotCategorie(&m_gestionnaire);
        m_service = new ServiceDonnees(&m_gestionnaire, m_depot_compte, m_depot_transaction,
                                       m_depot_budget, m_depot_categorie);
    }

    void cleanup()
    {
        // Ordre inverse de la création : le service d'abord, les dépôts ensuite, puis fermer().
        // Une requête encore vivante empêcherait la fermeture propre (M1).
        delete m_service;
        delete m_depot_categorie;
        delete m_depot_budget;
        delete m_depot_transaction;
        delete m_depot_compte;
        m_gestionnaire.fermer();
        QFile::remove(chemin(QStringLiteral("base.db")));
        QFile::remove(chemin(QStringLiteral("copie.db")));
        QFile::remove(chemin(QStringLiteral("copie.db.partiel")));
        // Un test passe la base en mode WAL : SQLite laisse alors deux fichiers annexes, qui
        // feraient échouer le test suivant si on les oubliait.
        QFile::remove(chemin(QStringLiteral("base.db-wal")));
        QFile::remove(chemin(QStringLiteral("base.db-shm")));
    }

    // ---- résumé ----
    void resume_d_une_base_neuve_est_vide()
    {
        const ServiceDonnees::Resume resume = m_service->resume();
        QCOMPARE(resume.comptes, 0);
        QCOMPARE(resume.transactions, 0);
        QCOMPARE(resume.budgets, 0);
        QCOMPARE(resume.categories, int(NB_CATEGORIES_PAR_DEFAUT));
    }

    void resume_compte_les_donnees()
    {
        garnir();
        const ServiceDonnees::Resume resume = m_service->resume();
        QCOMPARE(resume.comptes, 1);
        QCOMPARE(resume.transactions, 2);
        QCOMPARE(resume.budgets, 1);
        QCOMPARE(resume.categories, int(NB_CATEGORIES_PAR_DEFAUT) + 1); // + "Tontine"
    }

    void nom_propose_contient_la_date()
    {
        QCOMPARE(m_service->nom_sauvegarde_propose(QDate(2026, 11, 28)),
                 QStringLiteral("cashflood_2026-11-28.db"));
    }

    void nom_propose_avec_une_date_invalide_utilise_le_jour()
    {
        const QString attendu =
            QStringLiteral("cashflood_%1.db")
                .arg(QDate::currentDate().toString(QStringLiteral("yyyy-MM-dd")));
        QCOMPARE(m_service->nom_sauvegarde_propose(QDate()), attendu);
    }

    // ---- sauvegarde ----
    void sauvegarde_cree_une_copie_lisible()
    {
        garnir();
        const Resultat resultat = m_service->sauvegarder(chemin(QStringLiteral("copie.db")));
        QVERIFY2(resultat.est_succes(), qPrintable(resultat.message()));
        QVERIFY(QFileInfo::exists(chemin(QStringLiteral("copie.db"))));
        QCOMPARE(comptes_dans(chemin(QStringLiteral("copie.db"))), 1);
        QVERIFY(m_service->verifier_sauvegarde(chemin(QStringLiteral("copie.db"))));
    }

    void sauvegarde_ne_laisse_pas_de_fichier_partiel()
    {
        QVERIFY(m_service->sauvegarder(chemin(QStringLiteral("copie.db"))).est_succes());
        QVERIFY(!QFileInfo::exists(chemin(QStringLiteral("copie.db.partiel"))));
    }

    void sauvegarde_remplace_un_fichier_existant()
    {
        QFile ancien(chemin(QStringLiteral("copie.db")));
        QVERIFY(ancien.open(QIODevice::WriteOnly));
        ancien.write("ancien contenu");
        ancien.close();

        garnir();
        QVERIFY(m_service->sauvegarder(chemin(QStringLiteral("copie.db"))).est_succes());
        QCOMPARE(comptes_dans(chemin(QStringLiteral("copie.db"))), 1);
    }

    void sauvegarde_ne_modifie_pas_la_base()
    {
        garnir();
        QVERIFY(m_service->sauvegarder(chemin(QStringLiteral("copie.db"))).est_succes());
        QCOMPARE(compter(QStringLiteral("transactions")), 2);
    }

    void sauvegarde_refuse_un_chemin_vide()
    {
        const Resultat vide = m_service->sauvegarder(QString());
        const Resultat espaces = m_service->sauvegarder(QStringLiteral(" "));
        QVERIFY(!vide.est_succes());
        QVERIFY(!espaces.est_succes());
        QVERIFY(!vide.message().isEmpty());
        QVERIFY(!espaces.message().isEmpty());
    }

    void sauvegarde_refuse_la_base_elle_meme()
    {
        garnir();
        const Resultat resultat = m_service->sauvegarder(chemin(QStringLiteral("base.db")));
        QVERIFY(!resultat.est_succes());
        QCOMPARE(compter(QStringLiteral("comptes")), 1); // la base est intacte
        QVERIFY(!QFileInfo::exists(chemin(QStringLiteral("base.db.partiel"))));
    }

    void sauvegarde_refuse_un_dossier()
    {
        const Resultat resultat = m_service->sauvegarder(m_dossier.path());
        QVERIFY(!resultat.est_succes());
        QVERIFY(resultat.message().contains(QStringLiteral("dossier")));
    }

    void sauvegarde_dans_un_dossier_inexistant_echoue()
    {
        const Resultat resultat = m_service->sauvegarder(chemin(QStringLiteral("absent/copie.db")));
        QVERIFY(!resultat.est_succes());
        QVERIFY(!resultat.message().isEmpty());
        QVERIFY(!QFileInfo::exists(chemin(QStringLiteral("absent"))));
    }

    void sauvegarde_d_une_base_en_memoire_est_refusee()
    {
        GestionnaireBase memoire;
        QVERIFY(memoire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCompte compte(&memoire);
        DepotTransaction transaction(&memoire);
        DepotBudget budget(&memoire);
        DepotCategorie categorie(&memoire);
        ServiceDonnees service(&memoire, &compte, &transaction, &budget, &categorie);

        const Resultat resultat = service.sauvegarder(chemin(QStringLiteral("copie.db")));
        QVERIFY(!resultat.est_succes());
        QVERIFY(resultat.message().contains(QStringLiteral("temporaire")));
        QVERIFY(!QFileInfo::exists(chemin(QStringLiteral("copie.db"))));
    }

    // ---- vérification ----
    void verifier_refuse_un_fichier_absent()
    {
        QVERIFY(!m_service->verifier_sauvegarde(chemin(QStringLiteral("nexiste_pas.db"))));
    }

    void verifier_refuse_un_chemin_vide()
    {
        QVERIFY(!m_service->verifier_sauvegarde(QString()));
        QVERIFY(!m_service->verifier_sauvegarde(QStringLiteral(" ")));
    }

    void verifier_refuse_un_fichier_qui_n_est_pas_une_base()
    {
        QFile faux(chemin(QStringLiteral("copie.db")));
        QVERIFY(faux.open(QIODevice::WriteOnly));
        faux.write(
            "ceci n'est pas une base SQLite, juste du texte assez long pour ne pas etre vide.");
        faux.close();
        QVERIFY(!m_service->verifier_sauvegarde(chemin(QStringLiteral("copie.db"))));
    }

    // ---- réinitialisation ----
    void reinitialiser_efface_tout_et_recree_les_categories()
    {
        garnir();
        const Resultat resultat = m_service->reinitialiser(chemin(QStringLiteral("copie.db")));
        QVERIFY2(resultat.est_succes(), qPrintable(resultat.message()));

        QCOMPARE(compter(QStringLiteral("comptes")), 0);
        QCOMPARE(compter(QStringLiteral("transactions")), 0);
        QCOMPARE(compter(QStringLiteral("budgets")), 0);
        QCOMPARE(compter(QStringLiteral("budget_categories")), 0);
        QVERIFY(compter(QStringLiteral("categories")) > 0); // EX-D2 : état initial utilisable

        // « Divers » est la catégorie système recréée, reconnue par est_systeme (jamais par son nom
        // seul : fiche M3, piège 3).
        QSqlQuery divers(m_gestionnaire.base());
        QVERIFY(divers.exec(QStringLiteral(
                    "SELECT COUNT(*) FROM categories WHERE nom = 'Divers' AND est_systeme = 1"))
                && divers.next());
        QCOMPARE(divers.value(0).toInt(), 1);

        QCOMPARE(m_service->resume().categories,
                 int(NB_CATEGORIES_PAR_DEFAUT)); // "Tontine" a disparu
    }

    void reinitialiser_sauvegarde_les_anciennes_donnees()
    {
        garnir();
        QVERIFY(m_service->reinitialiser(chemin(QStringLiteral("copie.db"))).est_succes());
        QCOMPARE(comptes_dans(chemin(QStringLiteral("copie.db"))), 1); // la copie garde l'AVANT
        QVERIFY(m_service->verifier_sauvegarde(chemin(QStringLiteral("copie.db"))));
    }

    void reinitialiser_conserve_les_parametres()
    {
        garnir();
        QVERIFY(m_service->reinitialiser_sans_sauvegarde().est_succes());
        DepotParametre depot(&m_gestionnaire);
        QCOMPARE(depot.valeur(QStringLiteral("jour_debut_mois")), QStringLiteral("15"));
    }

    void reinitialisation_reactive_accueil_efface_marqueurs_demo_et_garde_preferences()
    {
        garnir(); DepotParametre depot(&m_gestionnaire);
        QVERIFY(depot.definir(QStringLiteral("premier_lancement_fait"),QStringLiteral("1")));
        QVERIFY(depot.definir(QStringLiteral("profil_demo"),QStringLiteral("équilibré")));
        QVERIFY(depot.definir(QStringLiteral("comptes_demo"),QStringLiteral("12,13")));
        QVERIFY(m_service->reinitialiser_sans_sauvegarde().est_succes());
        QCOMPARE(depot.valeur(QStringLiteral("premier_lancement_fait")),QStringLiteral("reinitialise"));
        QVERIFY(depot.valeur(QStringLiteral("profil_demo")).isEmpty());
        QVERIFY(depot.valeur(QStringLiteral("comptes_demo")).isEmpty());
        QCOMPARE(depot.valeur(QStringLiteral("jour_debut_mois")),QStringLiteral("15"));
        m_gestionnaire.fermer();
        QVERIFY(m_gestionnaire.ouvrir(chemin(QStringLiteral("base.db"))).est_succes());
        QCOMPARE(depot.valeur(QStringLiteral("premier_lancement_fait")),QStringLiteral("reinitialise"));
        QVERIFY(depot.valeur(QStringLiteral("profil_demo")).isEmpty());
        QVERIFY(depot.valeur(QStringLiteral("comptes_demo")).isEmpty());
        QCOMPARE(depot.valeur(QStringLiteral("jour_debut_mois")),QStringLiteral("15"));
    }
    void echec_marqueur_annule_la_reinitialisation()
    {
        garnir(); DepotParametre depot(&m_gestionnaire);
        QVERIFY(depot.definir(QStringLiteral("premier_lancement_fait"),QStringLiteral("1")));
        QVERIFY(depot.definir(QStringLiteral("profil_demo"),QStringLiteral("équilibré")));
        QVERIFY(depot.definir(QStringLiteral("comptes_demo"),QStringLiteral("12,13")));
        QSqlQuery q(m_gestionnaire.base());
        QVERIFY(q.exec(QStringLiteral("CREATE TRIGGER bloquer_accueil BEFORE INSERT ON parametres WHEN NEW.cle='premier_lancement_fait' BEGIN SELECT RAISE(ABORT, 'refus'); END")));
        QSignalSpy espion(m_service, &ServiceDonnees::donnees_reinitialisees);
        QVERIFY(!m_service->reinitialiser_sans_sauvegarde().est_succes());
        QCOMPARE(compter(QStringLiteral("comptes")),1); QCOMPARE(compter(QStringLiteral("transactions")),2);
        QCOMPARE(depot.valeur(QStringLiteral("premier_lancement_fait")),QStringLiteral("1"));
        QCOMPARE(depot.valeur(QStringLiteral("profil_demo")),QStringLiteral("équilibré"));
        QCOMPARE(depot.valeur(QStringLiteral("comptes_demo")),QStringLiteral("12,13"));
        QCOMPARE(espion.count(),0);
    }

    void reinitialiser_emet_un_signal_apres_succes()
    {
        garnir();
        QSignalSpy espion(m_service, &ServiceDonnees::donnees_reinitialisees);
        QVERIFY(m_service->reinitialiser_sans_sauvegarde().est_succes());
        QCOMPARE(espion.count(), 1);
    }

    void sauvegarde_en_echec_n_efface_rien_et_n_emet_rien()
    {
        garnir();
        QSignalSpy espion(m_service, &ServiceDonnees::donnees_reinitialisees);

        const Resultat resultat =
            m_service->reinitialiser(chemin(QStringLiteral("absent/copie.db")));
        QVERIFY(!resultat.est_succes());
        QVERIFY(resultat.message().contains(QStringLiteral("Rien n'a été effacé")));
        QCOMPARE(compter(QStringLiteral("comptes")), 1);
        QCOMPARE(compter(QStringLiteral("transactions")), 2);
        QCOMPARE(espion.count(), 0);
    }

    void reinitialiser_deux_fois_de_suite_ne_plante_pas()
    {
        garnir();
        QVERIFY(m_service->reinitialiser_sans_sauvegarde().est_succes());
        QVERIFY(m_service->reinitialiser_sans_sauvegarde().est_succes());
        QCOMPARE(compter(QStringLiteral("comptes")), 0);
        QCOMPARE(m_service->resume().categories, int(NB_CATEGORIES_PAR_DEFAUT));
    }

    void apres_reinitialisation_on_peut_recreer_des_donnees()
    {
        garnir();
        QVERIFY(m_service->reinitialiser_sans_sauvegarde().est_succes());
        garnir(); // mêmes noms ("Mobile money", "Tontine") : plus de conflit d'unicité
        QCOMPARE(compter(QStringLiteral("transactions")), 2);
        QCOMPARE(m_service->resume().budgets, 1);
    }

    // ---- la copie n'est jamais renommée sans vérification (garde de sauvegarder) ----
    void sauvegarde_annulee_quand_la_copie_est_illisible()
    {
        garnir();
        ServiceDonneesVerificationKO service(&m_gestionnaire, m_depot_compte,
                                             m_depot_transaction, m_depot_budget,
                                             m_depot_categorie);

        const Resultat resultat = service.sauvegarder(chemin(QStringLiteral("copie.db")));
        QVERIFY(!resultat.est_succes());
        QCOMPARE(resultat.message(),
                 QStringLiteral("La sauvegarde créée est illisible : elle a été annulée."));
        // Ni fichier final, ni fichier provisoire : rien d'à moitié écrit ne reste.
        QVERIFY(!QFileInfo::exists(chemin(QStringLiteral("copie.db"))));
        QVERIFY(!QFileInfo::exists(chemin(QStringLiteral("copie.db.partiel"))));
        // Et la base de travail est intacte : refuser une copie n'efface rien.
        QCOMPARE(compter(QStringLiteral("comptes")), 1);
    }

    void sauvegarde_nettoie_un_fichier_partiel_perime()
    {
        // Reste d'une sauvegarde interrompue (coupure de courant, disque plein).
        QFile perime(chemin(QStringLiteral("copie.db.partiel")));
        QVERIFY(perime.open(QIODevice::WriteOnly));
        perime.write("reste d'une sauvegarde interrompue");
        perime.close();

        garnir();
        const Resultat resultat = m_service->sauvegarder(chemin(QStringLiteral("copie.db")));
        QVERIFY2(resultat.est_succes(), qPrintable(resultat.message()));
        QCOMPARE(comptes_dans(chemin(QStringLiteral("copie.db"))), 1);
        QVERIFY(!QFileInfo::exists(chemin(QStringLiteral("copie.db.partiel"))));
    }

    void sauvegarde_d_une_base_en_wal_garde_les_dernieres_ecritures()
    {
        // La base de l'application est en mode "delete", mais rien ne garantit qu'elle le reste.
        // En WAL, les dernières transactions vivent dans le fichier "-wal" : une copie du seul
        // ".db" les perdrait (mesuré au M7 : 1 compte dans la base, 0 dans la copie).
        QSqlQuery mode(m_gestionnaire.base());
        QVERIFY(mode.exec(QStringLiteral("PRAGMA journal_mode=WAL")) && mode.next());
        QCOMPARE(mode.value(0).toString().toLower(), QStringLiteral("wal"));
        mode.finish();

        garnir();
        const Resultat resultat = m_service->sauvegarder(chemin(QStringLiteral("copie.db")));
        QVERIFY2(resultat.est_succes(), qPrintable(resultat.message()));
        // La copie doit contenir ce que la base contient, y compris la dernière écriture.
        QCOMPARE(comptes_dans(chemin(QStringLiteral("copie.db"))), 1);
        QVERIFY(!QFileInfo::exists(chemin(QStringLiteral("copie.db.partiel"))));
    }

    // ---- messages (RM-D2 : un message clair, pas seulement un échec) ----
    void message_du_chemin_vide_est_explicite()
    {
        QCOMPARE(m_service->sauvegarder(QString()).message(),
                 QStringLiteral("Choisissez un emplacement pour la sauvegarde."));
    }

    void message_du_refus_de_la_base_elle_meme_est_explicite()
    {
        QCOMPARE(m_service->sauvegarder(chemin(QStringLiteral("base.db"))).message(),
                 QStringLiteral("Choisissez un autre fichier que la base elle-même."));
    }

    void message_du_refus_d_un_dossier_est_explicite()
    {
        QCOMPARE(m_service->sauvegarder(m_dossier.path()).message(),
                 QStringLiteral("Choisissez un fichier de sauvegarde, pas un dossier."));
    }

    // ---- robustesse (défense en profondeur) ----
    void service_sans_dependances_ne_plante_pas()
    {
        ServiceDonnees service(nullptr, nullptr, nullptr, nullptr, nullptr);

        const ServiceDonnees::Resume resume = service.resume();
        QCOMPARE(resume.comptes, 0);
        QCOMPARE(resume.transactions, 0);
        QCOMPARE(resume.budgets, 0);
        QCOMPARE(resume.categories, 0);

        QSignalSpy espion(&service, &ServiceDonnees::donnees_reinitialisees);
        QVERIFY(!service.sauvegarder(chemin(QStringLiteral("copie.db"))).est_succes());
        QVERIFY(!service.verifier_sauvegarde(chemin(QStringLiteral("copie.db"))));
        QVERIFY(!service.reinitialiser(chemin(QStringLiteral("copie.db"))).est_succes());
        QVERIFY(!service.reinitialiser_sans_sauvegarde().est_succes());
        QCOMPARE(espion.count(), 0);
        QVERIFY(!QFileInfo::exists(chemin(QStringLiteral("copie.db"))));
    }
};

DECLARER_TEST(TestServiceDonnees)
#include "test_service_donnees.moc"
