// ----------------------------------------------------------------------------
// test_depot_transaction.cpp
// Rôle    : vérifie l'étage D de M4 (DepotTransaction), étapes D1 à D7.
// Module  : M4 (transactions)         Exigences : EX-T1 à T5 · EX-R2
// Auteur  : Fulbert                   Date : 02/12/2026
// Remarque: base « :memory: » à chaque test : aucun fichier partagé, aucun test
//           ne dépend de l'ordre des autres. Les règles métier (RM-T1 à RM-T4)
//           ne sont PAS testées ici : elles appartiennent à ServiceTransaction.
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "registre_tests.h"

class TestDepotTransaction : public QObject
{
    Q_OBJECT

private:
    struct JeuEssai
    {
        int compte = 0;
        int alimentation = 0;
        int divers = 0;
    };

    // Nombre de lignes renvoyées par une requête « SELECT COUNT(*) ... ».
    static qint64 compter(const QSqlDatabase &base, const QString &sql)
    {
        QSqlQuery requete(base);
        if (!requete.exec(sql) || !requete.next()) {
            return -1;
        }
        return requete.value(0).toLongLong();
    }

    static QString lire_texte(const QSqlDatabase &base, const QString &sql)
    {
        QSqlQuery requete(base);
        if (!requete.exec(sql) || !requete.next()) {
            return QString();
        }
        return requete.value(0).toString();
    }

    // Crée un compte minimal : une transaction a toujours besoin d'un compte.
    static int creer_compte(const QSqlDatabase &base, const QString &nom)
    {
        QSqlQuery requete(base);
        requete.prepare(QStringLiteral("INSERT INTO comptes (nom, ordre) VALUES (?, 1)"));
        requete.addBindValue(nom);
        return requete.exec() ? requete.lastInsertId().toInt() : -1;
    }

    // Identifiant d'une catégorie par son nom, ou -1 : sert à préparer les tests,
    // jamais à vérifier un comportement du dépôt.
    static int identifiant_categorie(const QSqlDatabase &base, const QString &nom)
    {
        QSqlQuery requete(base);
        requete.prepare(QStringLiteral("SELECT id FROM categories WHERE nom = ?"));
        requete.addBindValue(nom);
        return (requete.exec() && requete.next()) ? requete.value(0).toInt() : -1;
    }

    static bool ajouter(DepotTransaction &depot,
                        int compte_id,
                        int categorie_id,
                        TypeTransaction type,
                        qint64 montant,
                        const QDate &date,
                        const QString &description)
    {
        Transaction transaction;
        transaction.compte_id = compte_id;
        transaction.categorie_id = categorie_id;
        transaction.type = type;
        transaction.montant = montant;
        transaction.date_operation = date;
        transaction.description = description;
        return depot.inserer(transaction) > 0;
    }

    // Jeu d'essai commun de la fiche M4, § 3.2 : six transactions, un compte.
    static bool preparer_jeu(GestionnaireBase &gestionnaire,
                             DepotTransaction &depot,
                             JeuEssai &jeu)
    {
        jeu.compte = creer_compte(gestionnaire.base(), QStringLiteral("Courant"));
        jeu.alimentation = identifiant_categorie(gestionnaire.base(),
                                                  QStringLiteral("Alimentation"));
        jeu.divers = identifiant_categorie(gestionnaire.base(), QStringLiteral("Divers"));

        if (jeu.compte <= 0 || jeu.alimentation <= 0 || jeu.divers <= 0) {
            return false;
        }

        return ajouter(depot, jeu.compte, jeu.alimentation, TypeTransaction::revenu,
                       5000, QDate(2026, 11, 20), QStringLiteral("Salaire"))
            && ajouter(depot, jeu.compte, jeu.alimentation, TypeTransaction::depense,
                       1500, QDate(2026, 11, 20), QStringLiteral("Courses"))
            && ajouter(depot, jeu.compte, jeu.alimentation, TypeTransaction::depense,
                       500, QDate(2026, 11, 20), QStringLiteral("Essence"))
            && ajouter(depot, jeu.compte, jeu.divers, TypeTransaction::depense,
                       300, QDate(2026, 11, 21), QStringLiteral("Déjeuner"))
            && ajouter(depot, jeu.compte, jeu.divers, TypeTransaction::depense,
                       300, QDate(2026, 11, 21), QStringLiteral("Taxi"))
            && ajouter(depot, jeu.compte, jeu.alimentation, TypeTransaction::depense,
                       1000, QDate(2026, 12, 1), QStringLiteral("Loyer"));
    }

private slots:
    // --- D1 : inserer, trouver ---

    void inserer_renvoie_un_identifiant_et_trouver_relit_les_valeurs()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);

        const int compte = creer_compte(gestionnaire.base(), QStringLiteral("Courant"));
        const int alimentation = identifiant_categorie(gestionnaire.base(),
                                                        QStringLiteral("Alimentation"));
        QVERIFY(compte > 0);
        QVERIFY(alimentation > 0);

        Transaction transaction;
        transaction.compte_id = compte;
        transaction.categorie_id = alimentation;
        transaction.type = TypeTransaction::revenu;
        transaction.montant = 5000;
        transaction.date_operation = QDate(2026, 11, 20);
        transaction.description = QStringLiteral("Salaire");

        const int identifiant = depot.inserer(transaction);
        QVERIFY(identifiant > 0);

        const Transaction relue = depot.trouver(identifiant);
        QCOMPARE(relue.id, identifiant);
        QCOMPARE(relue.compte_id, compte);
        QCOMPARE(relue.categorie_id, alimentation);
        QVERIFY(relue.type == TypeTransaction::revenu);
        QCOMPARE(relue.montant, qint64(5000));
        QCOMPARE(relue.date_operation, QDate(2026, 11, 20));
        QCOMPARE(relue.description, QStringLiteral("Salaire"));
    }

    void inserer_accepte_une_description_vide()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);

        const int compte = creer_compte(gestionnaire.base(), QStringLiteral("Courant"));
        const int divers = identifiant_categorie(gestionnaire.base(), QStringLiteral("Divers"));
        QVERIFY(compte > 0);
        QVERIFY(divers > 0);

        Transaction transaction;
        transaction.compte_id = compte;
        transaction.categorie_id = divers;
        transaction.type = TypeTransaction::depense;
        transaction.montant = 100;
        transaction.date_operation = QDate(2026, 11, 21);
        // QString() est « nulle » : le dépôt doit la convertir en chaîne vide,
        // sinon la colonne NOT NULL refuserait l'insertion.
        transaction.description = QString();

        const int identifiant = depot.inserer(transaction);
        QVERIFY(identifiant > 0);
        QVERIFY(depot.trouver(identifiant).description.isEmpty());
    }

    void inserer_accepte_une_description_avec_apostrophe()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);

        const int compte = creer_compte(gestionnaire.base(), QStringLiteral("Courant"));
        const int divers = identifiant_categorie(gestionnaire.base(), QStringLiteral("Divers"));
        QVERIFY(compte > 0);
        QVERIFY(divers > 0);

        Transaction transaction;
        transaction.compte_id = compte;
        transaction.categorie_id = divers;
        transaction.type = TypeTransaction::depense;
        transaction.montant = 800;
        transaction.date_operation = QDate(2026, 11, 22);
        transaction.description = QStringLiteral("L'achat d'Élise");

        const int identifiant = depot.inserer(transaction);
        QVERIFY(identifiant > 0);
        // L'apostrophe est le piège des requêtes concaténées (RT-05) : elle doit
        // passer par addBindValue, à l'écriture comme à la lecture.
        QCOMPARE(depot.trouver(identifiant).description, QStringLiteral("L'achat d'Élise"));
    }

    void inserer_accepte_une_date_future()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);

        const int compte = creer_compte(gestionnaire.base(), QStringLiteral("Courant"));
        const int divers = identifiant_categorie(gestionnaire.base(), QStringLiteral("Divers"));
        QVERIFY(compte > 0);
        QVERIFY(divers > 0);

        Transaction transaction;
        transaction.compte_id = compte;
        transaction.categorie_id = divers;
        transaction.type = TypeTransaction::depense;
        transaction.montant = 1000;
        transaction.date_operation = QDate(2030, 1, 1);
        transaction.description = QStringLiteral("Date future acceptée (PQ-7)");

        const int identifiant = depot.inserer(transaction);
        QVERIFY(identifiant > 0);
        QCOMPARE(depot.trouver(identifiant).date_operation, QDate(2030, 1, 1));
    }

    void inserer_refuse_un_compte_inexistant()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);

        const int divers = identifiant_categorie(gestionnaire.base(), QStringLiteral("Divers"));
        QVERIFY(divers > 0);

        Transaction transaction;
        transaction.compte_id = 9999; // clé étrangère inexistante
        transaction.categorie_id = divers;
        transaction.type = TypeTransaction::depense;
        transaction.montant = 100;
        transaction.date_operation = QDate(2026, 11, 21);

        QCOMPARE(depot.inserer(transaction), 0);
    }

    void trouver_un_identifiant_inconnu_renvoie_id_zero()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);

        const Transaction absente = depot.trouver(9999);

        QCOMPARE(absente.id, 0);
        QCOMPARE(absente.compte_id, 0);
        QCOMPARE(absente.categorie_id, 0);
        QVERIFY(absente.description.isEmpty());
    }

    // --- D2 : comptages, sommes, réaffectation ---

    void compter_par_compte_et_par_categorie()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);
        JeuEssai jeu;
        QVERIFY(preparer_jeu(gestionnaire, depot, jeu));

        QCOMPARE(depot.compter_par_compte(jeu.compte), 6);
        QCOMPARE(depot.compter_par_compte(9999), 0);

        QCOMPARE(depot.compter_par_categorie(jeu.alimentation), 4);
        QCOMPARE(depot.compter_par_categorie(jeu.divers), 2);
        QCOMPARE(depot.compter_par_categorie(9999), 0);
    }

    void somme_par_compte_et_par_type()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);
        JeuEssai jeu;
        QVERIFY(preparer_jeu(gestionnaire, depot, jeu));

        QCOMPARE(depot.somme(jeu.compte, TypeTransaction::revenu), qint64(5000));
        QCOMPARE(depot.somme(jeu.compte, TypeTransaction::depense), qint64(3600));
        QCOMPARE(depot.somme(9999, TypeTransaction::depense), qint64(0));
    }

    void reaffecter_categorie_change_toutes_les_transactions()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);
        JeuEssai jeu;
        QVERIFY(preparer_jeu(gestionnaire, depot, jeu));

        QVERIFY(depot.reaffecter_categorie(jeu.divers, jeu.alimentation));

        QCOMPARE(depot.compter_par_categorie(jeu.divers), 0);
        QCOMPARE(depot.compter_par_categorie(jeu.alimentation), 6);
        QCOMPARE(compter(gestionnaire.base(),
                         QStringLiteral("SELECT COUNT(*) FROM transactions WHERE categorie_id = %1")
                             .arg(jeu.divers)),
                 qint64(0));
    }

    void reaffecter_categorie_sans_transaction_reussit()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);

        const int transport = identifiant_categorie(gestionnaire.base(),
                                                     QStringLiteral("Transport"));
        const int divers = identifiant_categorie(gestionnaire.base(), QStringLiteral("Divers"));
        QVERIFY(transport > 0);
        QVERIFY(divers > 0);

        // Aucune transaction dans « Transport » : la requête réussit quand même.
        // Un false ici empêcherait ServiceCategorie de supprimer une catégorie vide.
        QVERIFY(depot.reaffecter_categorie(transport, divers));
    }

    // --- D3 : mettre_a_jour ---

    void mettre_a_jour_change_les_valeurs_et_modifie_le()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);
        JeuEssai jeu;
        QVERIFY(preparer_jeu(gestionnaire, depot, jeu));

        const QList<Transaction> transactions = depot.lister(FiltreTransactions());
        QVERIFY(!transactions.isEmpty());
        Transaction transaction = transactions.first();

        // On force une ancienne valeur pour vérifier que la mise à jour la change,
        // sans dépendre de la résolution à la seconde de CURRENT_TIMESTAMP.
        {
            QSqlQuery requete(gestionnaire.base());
            requete.prepare(QStringLiteral(
                "UPDATE transactions SET modifie_le = '2000-01-01 00:00:00' WHERE id = ?"));
            requete.addBindValue(transaction.id);
            QVERIFY(requete.exec());
        }

        const int autre_compte = creer_compte(gestionnaire.base(), QStringLiteral("Épargne"));
        QVERIFY(autre_compte > 0);

        transaction.compte_id = autre_compte;
        transaction.categorie_id = jeu.divers;
        transaction.type = TypeTransaction::depense;
        transaction.montant = 1234;
        transaction.date_operation = QDate(2026, 12, 2);
        transaction.description = QStringLiteral("Modifiée");

        QVERIFY(depot.mettre_a_jour(transaction));

        const Transaction relue = depot.trouver(transaction.id);
        QCOMPARE(relue.compte_id, autre_compte);
        QCOMPARE(relue.categorie_id, jeu.divers);
        QVERIFY(relue.type == TypeTransaction::depense);
        QCOMPARE(relue.montant, qint64(1234));
        QCOMPARE(relue.date_operation, QDate(2026, 12, 2));
        QCOMPARE(relue.description, QStringLiteral("Modifiée"));

        const QString modifie_le = lire_texte(
            gestionnaire.base(),
            QStringLiteral("SELECT modifie_le FROM transactions WHERE id = %1")
                .arg(transaction.id));
        QVERIFY(!modifie_le.isEmpty());
        QVERIFY(modifie_le != QStringLiteral("2000-01-01 00:00:00"));
    }

    void mettre_a_jour_renvoie_faux_pour_un_identifiant_inconnu()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);

        Transaction inconnue;
        inconnue.id = 9999;
        inconnue.compte_id = 1;
        inconnue.categorie_id = 1;
        inconnue.type = TypeTransaction::depense;
        inconnue.montant = 100;
        inconnue.date_operation = QDate(2026, 11, 21);

        QVERIFY(!depot.mettre_a_jour(inconnue));
    }

    // --- D4 : supprimer ---

    void supprimer_une_transaction_reussit()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);
        JeuEssai jeu;
        QVERIFY(preparer_jeu(gestionnaire, depot, jeu));

        const int identifiant = depot.lister(FiltreTransactions()).first().id;
        QVERIFY(depot.supprimer(identifiant));

        QCOMPARE(depot.trouver(identifiant).id, 0);
        QCOMPARE(depot.compter_par_compte(jeu.compte), 5);
    }

    void supprimer_renvoie_faux_pour_un_identifiant_inconnu()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);

        QVERIFY(!depot.supprimer(9999));
    }

    void supprimer_un_compte_supprime_ses_transactions()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);

        const int compte = creer_compte(gestionnaire.base(), QStringLiteral("Courant"));
        const int divers = identifiant_categorie(gestionnaire.base(), QStringLiteral("Divers"));
        QVERIFY(compte > 0);
        QVERIFY(divers > 0);
        QVERIFY(ajouter(depot, compte, divers, TypeTransaction::depense,
                        1000, QDate(2026, 11, 21), QStringLiteral("A")));
        QVERIFY(ajouter(depot, compte, divers, TypeTransaction::depense,
                        2000, QDate(2026, 11, 22), QStringLiteral("B")));

        QCOMPARE(compter(gestionnaire.base(),
                         QStringLiteral("SELECT COUNT(*) FROM transactions")),
                 qint64(2));

        // En attendant la fusion de DepotCompte, on déclenche la suppression du
        // compte par SQL : la cascade est portée par le schéma (ON DELETE CASCADE).
        QSqlQuery requete(gestionnaire.base());
        requete.prepare(QStringLiteral("DELETE FROM comptes WHERE id = ?"));
        requete.addBindValue(compte);
        QVERIFY(requete.exec());

        QCOMPARE(compter(gestionnaire.base(),
                         QStringLiteral("SELECT COUNT(*) FROM transactions")),
                 qint64(0));
        QCOMPARE(depot.compter_par_compte(compte), 0);
    }

    void supprimer_un_compte_ne_touche_pas_les_transactions_des_autres()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);

        const int compte_a = creer_compte(gestionnaire.base(), QStringLiteral("Courant"));
        const int compte_b = creer_compte(gestionnaire.base(), QStringLiteral("Épargne"));
        const int divers = identifiant_categorie(gestionnaire.base(), QStringLiteral("Divers"));
        QVERIFY(compte_a > 0);
        QVERIFY(compte_b > 0);
        QVERIFY(divers > 0);
        QVERIFY(ajouter(depot, compte_a, divers, TypeTransaction::depense,
                        1000, QDate(2026, 11, 21), QStringLiteral("A")));
        QVERIFY(ajouter(depot, compte_b, divers, TypeTransaction::depense,
                        2000, QDate(2026, 11, 22), QStringLiteral("B")));

        QSqlQuery requete(gestionnaire.base());
        requete.prepare(QStringLiteral("DELETE FROM comptes WHERE id = ?"));
        requete.addBindValue(compte_a);
        QVERIFY(requete.exec());

        QCOMPARE(compter(gestionnaire.base(),
                         QStringLiteral("SELECT COUNT(*) FROM transactions")),
                 qint64(1));
        QCOMPARE(depot.compter_par_compte(compte_b), 1);
    }

    // --- D5 : lister avec critères ---

    void lister_sans_critere_renvoie_tout_trie_par_date_et_identifiant_decroissants()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);
        JeuEssai jeu;
        QVERIFY(preparer_jeu(gestionnaire, depot, jeu));

        const QList<Transaction> transactions = depot.lister(FiltreTransactions());

        QCOMPARE(transactions.size(), 6);
        QCOMPARE(transactions.first().date_operation, QDate(2026, 12, 1));
        QCOMPARE(transactions.at(1).date_operation, QDate(2026, 11, 21));
        QCOMPARE(transactions.at(2).date_operation, QDate(2026, 11, 21));
        // À date égale, l'identifiant le plus grand (le plus récent) passe d'abord.
        QVERIFY(transactions.at(1).id > transactions.at(2).id);
    }

    void lister_est_vide_si_aucune_transaction()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);

        QVERIFY(depot.lister(FiltreTransactions()).isEmpty());
    }

    void lister_filtre_par_compte()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);

        const int compte_a = creer_compte(gestionnaire.base(), QStringLiteral("Courant"));
        const int compte_b = creer_compte(gestionnaire.base(), QStringLiteral("Épargne"));
        const int divers = identifiant_categorie(gestionnaire.base(), QStringLiteral("Divers"));
        QVERIFY(compte_a > 0);
        QVERIFY(compte_b > 0);
        QVERIFY(divers > 0);

        QVERIFY(ajouter(depot, compte_a, divers, TypeTransaction::depense,
                        100, QDate(2026, 11, 10), QStringLiteral("A1")));
        QVERIFY(ajouter(depot, compte_a, divers, TypeTransaction::depense,
                        200, QDate(2026, 11, 11), QStringLiteral("A2")));
        QVERIFY(ajouter(depot, compte_b, divers, TypeTransaction::depense,
                        300, QDate(2026, 11, 12), QStringLiteral("B1")));

        FiltreTransactions filtre;
        filtre.compte_id = compte_a;
        const QList<Transaction> transactions = depot.lister(filtre);

        QCOMPARE(transactions.size(), 2);
        for (const Transaction &transaction : transactions) {
            QCOMPARE(transaction.compte_id, compte_a);
        }
    }

    void lister_filtre_par_type()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);
        JeuEssai jeu;
        QVERIFY(preparer_jeu(gestionnaire, depot, jeu));

        FiltreTransactions revenus;
        revenus.type = TypeFiltre::revenu;
        QCOMPARE(depot.lister(revenus).size(), 1);

        FiltreTransactions depenses;
        depenses.type = TypeFiltre::depense;
        QCOMPARE(depot.lister(depenses).size(), 5);
    }

    void lister_filtre_par_dates_bornes_incluses()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);
        JeuEssai jeu;
        QVERIFY(preparer_jeu(gestionnaire, depot, jeu));

        FiltreTransactions un_jour;
        un_jour.date_min = QDate(2026, 11, 21);
        un_jour.date_max = QDate(2026, 11, 21);
        QCOMPARE(depot.lister(un_jour).size(), 2);

        FiltreTransactions a_partir_du_21;
        a_partir_du_21.date_min = QDate(2026, 11, 21);
        QCOMPARE(depot.lister(a_partir_du_21).size(), 3);

        FiltreTransactions jusqu_au_21;
        jusqu_au_21.date_max = QDate(2026, 11, 21);
        QCOMPARE(depot.lister(jusqu_au_21).size(), 5);
    }

    void lister_filtre_par_montants_bornes_incluses()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);
        JeuEssai jeu;
        QVERIFY(preparer_jeu(gestionnaire, depot, jeu));

        FiltreTransactions entre_1000_et_1500;
        entre_1000_et_1500.montant_min = 1000;
        entre_1000_et_1500.montant_max = 1500;
        QCOMPARE(depot.lister(entre_1000_et_1500).size(), 2);
    }

    void lister_filtre_par_categorie_et_type()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);
        JeuEssai jeu;
        QVERIFY(preparer_jeu(gestionnaire, depot, jeu));

        FiltreTransactions alimentation_depenses;
        alimentation_depenses.categorie_id = jeu.alimentation;
        alimentation_depenses.type = TypeFiltre::depense;
        QCOMPARE(depot.lister(alimentation_depenses).size(), 3);
    }

    void lister_combine_plusieurs_criteres()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);
        JeuEssai jeu;
        QVERIFY(preparer_jeu(gestionnaire, depot, jeu));

        FiltreTransactions combine;
        combine.compte_id = jeu.compte;
        combine.categorie_id = jeu.alimentation;
        combine.type = TypeFiltre::depense;
        combine.date_min = QDate(2026, 11, 1);
        combine.date_max = QDate(2026, 11, 30);
        combine.montant_min = 500;
        combine.montant_max = 1500;
        QCOMPARE(depot.lister(combine).size(), 2);
    }

    void lister_ignore_le_texte_qui_releve_de_m6()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);
        JeuEssai jeu;
        QVERIFY(preparer_jeu(gestionnaire, depot, jeu));

        FiltreTransactions avec_texte;
        avec_texte.texte = QStringLiteral("Salaire");
        // Le texte est un critère de M6, pas du socle M4 : il ne filtre pas ici.
        QCOMPARE(depot.lister(avec_texte).size(), 6);
    }

    // --- D6 : total_depenses ---

    void total_depenses_une_categorie_sur_novembre()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);
        JeuEssai jeu;
        QVERIFY(preparer_jeu(gestionnaire, depot, jeu));

        QList<int> categories;
        categories << jeu.alimentation;
        QCOMPARE(depot.total_depenses(categories, QDate(2026, 11, 1), QDate(2026, 11, 30)),
                 qint64(2000));
    }

    void total_depenses_inclut_la_borne_de_fin()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);
        JeuEssai jeu;
        QVERIFY(preparer_jeu(gestionnaire, depot, jeu));

        QList<int> categories;
        categories << jeu.alimentation;
        QCOMPARE(depot.total_depenses(categories, QDate(2026, 11, 1), QDate(2026, 12, 31)),
                 qint64(3000));
    }

    void total_depenses_plusieurs_categories()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);
        JeuEssai jeu;
        QVERIFY(preparer_jeu(gestionnaire, depot, jeu));

        QList<int> categories;
        categories << jeu.alimentation << jeu.divers;
        QCOMPARE(depot.total_depenses(categories, QDate(2026, 11, 1), QDate(2026, 11, 30)),
                 qint64(2600));
    }

    void total_depenses_inclut_tous_les_comptes()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);

        const int compte_a = creer_compte(gestionnaire.base(), QStringLiteral("Courant"));
        const int compte_b = creer_compte(gestionnaire.base(), QStringLiteral("Épargne"));
        const int divers = identifiant_categorie(gestionnaire.base(), QStringLiteral("Divers"));
        QVERIFY(compte_a > 0);
        QVERIFY(compte_b > 0);
        QVERIFY(divers > 0);

        QVERIFY(ajouter(depot, compte_a, divers, TypeTransaction::depense,
                        100, QDate(2026, 11, 10), QStringLiteral("A")));
        QVERIFY(ajouter(depot, compte_b, divers, TypeTransaction::depense,
                        250, QDate(2026, 11, 11), QStringLiteral("B")));
        // Un revenu de la même catégorie ne doit pas entrer dans le total.
        QVERIFY(ajouter(depot, compte_b, divers, TypeTransaction::revenu,
                        999, QDate(2026, 11, 12), QStringLiteral("Salaire")));

        QList<int> categories;
        categories << divers;
        QCOMPARE(depot.total_depenses(categories, QDate(2026, 11, 1), QDate(2026, 11, 30)),
                 qint64(350));
    }

    void total_depenses_liste_vide_renvoie_zero()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);
        JeuEssai jeu;
        QVERIFY(preparer_jeu(gestionnaire, depot, jeu));

        QCOMPARE(depot.total_depenses(QList<int>(), QDate(2026, 11, 1), QDate(2026, 11, 30)),
                 qint64(0));
    }

    void total_depenses_categorie_sans_depense_renvoie_zero()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);
        JeuEssai jeu;
        QVERIFY(preparer_jeu(gestionnaire, depot, jeu));

        const int transport = identifiant_categorie(gestionnaire.base(),
                                                     QStringLiteral("Transport"));
        QVERIFY(transport > 0);
        QList<int> categories;
        categories << transport;
        QCOMPARE(depot.total_depenses(categories, QDate(2026, 11, 1), QDate(2026, 12, 31)),
                 qint64(0));
    }

    void total_depenses_bornes_incluses()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotTransaction depot(&gestionnaire);
        JeuEssai jeu;
        QVERIFY(preparer_jeu(gestionnaire, depot, jeu));

        QList<int> categories;
        categories << jeu.divers;
        QCOMPARE(depot.total_depenses(categories, QDate(2026, 11, 21), QDate(2026, 11, 21)),
                 qint64(600));
    }
};

DECLARER_TEST(TestDepotTransaction)
#include "test_depot_transaction.moc"
