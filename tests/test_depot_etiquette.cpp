// ----------------------------------------------------------------------------
// test_depot_etiquette.cpp
// Role    : l'etage D des etiquettes (schema v4) : CRUD, liaisons many-to-many, cascades,
//           et le filtre par etiquette cote requete.
// Module  : BO-3 (sprint 08)   Auteur : Stane   Date : 13/12/2026
// Remarque: base « :memory: » a chaque test. Aucune regle metier ici (elles sont dans
//           test_service_etiquette) : ce fichier verifie ce que le SQL fait vraiment,
//           y compris les deux cascades, qui ne se voient pas dans le code C++.
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

#include "core/donnees/depot_etiquette.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/modele/filtre_transactions.h"
#include "registre_tests.h"

class TestDepotEtiquette : public QObject
{
    Q_OBJECT

private:
    static qint64 compter(const QSqlDatabase &base, const QString &sql)
    {
        QSqlQuery requete(base);
        if (!requete.exec(sql) || !requete.next()) {
            return -1;
        }
        return requete.value(0).toLongLong();
    }

    static int creer_compte(const QSqlDatabase &base, const QString &nom)
    {
        QSqlQuery requete(base);
        requete.prepare(QStringLiteral("INSERT INTO comptes (nom, ordre) VALUES (?, 1)"));
        requete.addBindValue(nom);
        return requete.exec() ? requete.lastInsertId().toInt() : -1;
    }

    // Les noms de categorie utilises dans ce fichier (« Restaurant », « Carburant ») ne font
    // PAS partie des neuf categories par defaut : la table porte UNIQUE COLLATE NOCASE, et
    // « Alimentation » serait refusee a l'insertion.
    static int creer_categorie(const QSqlDatabase &base, const QString &nom)
    {
        QSqlQuery requete(base);
        requete.prepare(QStringLiteral("INSERT INTO categories (nom, est_systeme) VALUES (?, 0)"));
        requete.addBindValue(nom);
        return requete.exec() ? requete.lastInsertId().toInt() : -1;
    }

    static Transaction une_transaction(int compte_id, int categorie_id, const QString &date)
    {
        Transaction transaction;
        transaction.compte_id = compte_id;
        transaction.categorie_id = categorie_id;
        transaction.type = TypeTransaction::depense;
        transaction.montant = 1500;
        transaction.date_operation = QDate::fromString(date, Qt::ISODate);
        transaction.description = QStringLiteral("Courses");
        return transaction;
    }

    static Etiquette une_etiquette(const QString &nom, const QString &couleur)
    {
        Etiquette etiquette;
        etiquette.nom = nom;
        etiquette.couleur = couleur;
        return etiquette;
    }

private slots:
    // --- Le schema ---------------------------------------------------------
    void la_base_neuve_est_en_v4_avec_les_deux_tables()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        QCOMPARE(base.version_schema(), 4);

        DepotEtiquette depot(&base);
        QVERIFY(depot.tables_presentes());
        QCOMPARE(compter(base.base(), QStringLiteral("SELECT COUNT(*) FROM etiquettes")),
                 qint64(0));
        QCOMPARE(compter(base.base(),
                         QStringLiteral("SELECT COUNT(*) FROM transaction_etiquettes")),
                 qint64(0));
    }

    // --- CRUD --------------------------------------------------------------
    void inserer_lister_trouver()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotEtiquette depot(&base);

        const int maison = depot.inserer(une_etiquette(QStringLiteral("Maison"),
                                                        QStringLiteral("#ff9f0a")));
        const int projet = depot.inserer(une_etiquette(QStringLiteral("Projet"),
                                                        QStringLiteral("#0a84ff")));
        QVERIFY(maison > 0);
        QVERIFY(projet > maison);

        const QList<Etiquette> liste = depot.lister();
        QCOMPARE(liste.size(), 2);
        // Le rang est calcule par le depot : 1, puis 2. Deux creations de suite ne peuvent
        // donc pas partager un rang.
        QCOMPARE(liste.at(0).nom, QStringLiteral("Maison"));
        QCOMPARE(liste.at(0).ordre, 1);
        QCOMPARE(liste.at(1).nom, QStringLiteral("Projet"));
        QCOMPARE(liste.at(1).ordre, 2);

        const Etiquette retrouvee = depot.trouver(projet);
        QCOMPARE(retrouvee.nom, QStringLiteral("Projet"));
        QCOMPARE(retrouvee.couleur, QStringLiteral("#0a84ff"));
        QVERIFY(!retrouvee.est_systeme);

        // Identifiant inconnu : id == 0, la convention du projet.
        QCOMPARE(depot.trouver(9999).id, 0);
    }

    void nom_existe_ignore_casse_et_accents()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotEtiquette depot(&base);
        const int epargne = depot.inserer(une_etiquette(QStringLiteral("Épargne"),
                                                         QStringLiteral("#32d74b")));

        QVERIFY(depot.nom_existe(QStringLiteral("Épargne")));
        QVERIFY(depot.nom_existe(QStringLiteral("épargne")));
        QVERIFY(depot.nom_existe(QStringLiteral("EPARGNE")));
        QVERIFY(depot.nom_existe(QStringLiteral("epargne")));
        QVERIFY(!depot.nom_existe(QStringLiteral("Epargne ")));
        QVERIFY(!depot.nom_existe(QStringLiteral("Maison")));

        // Une etiquette ne se voit pas elle-meme : c'est ce qui permet de changer sa casse.
        QVERIFY(!depot.nom_existe(QStringLiteral("epargne"), epargne));
    }

    void mettre_a_jour_change_nom_et_couleur()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotEtiquette depot(&base);
        const int id = depot.inserer(une_etiquette(QStringLiteral("Maison"),
                                                    QStringLiteral("#ff9f0a")));

        Etiquette etiquette = depot.trouver(id);
        etiquette.nom = QStringLiteral("Logement");
        etiquette.couleur = QStringLiteral("#5e5ce6");
        QVERIFY(depot.mettre_a_jour(etiquette));

        const Etiquette relue = depot.trouver(id);
        QCOMPARE(relue.nom, QStringLiteral("Logement"));
        QCOMPARE(relue.couleur, QStringLiteral("#5e5ce6"));
        // La mise a jour ne touche ni au rang ni a est_systeme.
        QCOMPARE(relue.ordre, 1);
        QVERIFY(!relue.est_systeme);

        // Identifiant inconnu : refus, pas de plantage.
        etiquette.id = 424242;
        QVERIFY(!depot.mettre_a_jour(etiquette));
    }

    // --- Les liaisons ------------------------------------------------------
    void lier_delier_et_definir()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotEtiquette depot(&base);
        DepotTransaction transactions(&base);

        const int compte = creer_compte(base.base(), QStringLiteral("Courant"));
        const int categorie = creer_categorie(base.base(), QStringLiteral("Restaurant"));
        const int operation = transactions.inserer(une_transaction(compte, categorie,
                                                                    QStringLiteral("2026-12-01")));
        QVERIFY(operation > 0);

        const int maison = depot.inserer(une_etiquette(QStringLiteral("Maison"),
                                                        QStringLiteral("#ff9f0a")));
        const int remb = depot.inserer(une_etiquette(QStringLiteral("Remboursable"),
                                                      QStringLiteral("#32d74b")));

        QVERIFY(depot.lier(operation, maison));
        QVERIFY(depot.lier(operation, remb));
        // Lier deux fois n'est pas une faute (INSERT OR IGNORE) : la cle est composee.
        QVERIFY(depot.lier(operation, remb));
        QCOMPARE(depot.etiquettes_de(operation).size(), 2);
        QCOMPARE(depot.compter_transactions(maison), 1);

        QVERIFY(depot.delier(operation, remb));
        QCOMPARE(depot.etiquettes_de(operation), QList<int>() << maison);

        // definir_etiquettes REMPLACE : c'est ce que fait le dialogue, qui envoie toujours
        // l'etat complet de sa selection.
        QVERIFY(depot.definir_etiquettes(operation, QList<int>() << remb));
        QCOMPARE(depot.etiquettes_de(operation), QList<int>() << remb);

        // Liste vide : plus aucune etiquette, l'operation reste.
        QVERIFY(depot.definir_etiquettes(operation, QList<int>()));
        QVERIFY(depot.etiquettes_de(operation).isEmpty());
        QVERIFY(transactions.trouver(operation).id == operation);
    }

    void toutes_les_liaisons_en_une_requete()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotEtiquette depot(&base);
        DepotTransaction transactions(&base);

        const int compte = creer_compte(base.base(), QStringLiteral("Courant"));
        const int categorie = creer_categorie(base.base(), QStringLiteral("Restaurant"));
        const int une = transactions.inserer(
            une_transaction(compte, categorie, QStringLiteral("2026-12-01")));
        const int autre = transactions.inserer(
            une_transaction(compte, categorie, QStringLiteral("2026-12-02")));
        const int maison = depot.inserer(une_etiquette(QStringLiteral("Maison"),
                                                        QStringLiteral("#ff9f0a")));
        QVERIFY(depot.lier(une, maison));

        const QHash<int, QList<int> > liaisons = depot.toutes_les_liaisons();
        QCOMPARE(liaisons.size(), 1);
        QCOMPARE(liaisons.value(une), QList<int>() << maison);
        QVERIFY(!liaisons.contains(autre));
    }

    // --- Les deux cascades -------------------------------------------------
    void supprimer_une_etiquette_retire_ses_liaisons_et_garde_les_operations()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotEtiquette depot(&base);
        DepotTransaction transactions(&base);

        const int compte = creer_compte(base.base(), QStringLiteral("Courant"));
        const int categorie = creer_categorie(base.base(), QStringLiteral("Restaurant"));
        const int operation = transactions.inserer(
            une_transaction(compte, categorie, QStringLiteral("2026-12-01")));
        const int maison = depot.inserer(une_etiquette(QStringLiteral("Maison"),
                                                        QStringLiteral("#ff9f0a")));
        QVERIFY(depot.lier(operation, maison));

        QVERIFY(depot.supprimer(maison));

        // La liaison est partie (ON DELETE CASCADE sur etiquette_id)...
        QCOMPARE(compter(base.base(),
                         QStringLiteral("SELECT COUNT(*) FROM transaction_etiquettes")),
                 qint64(0));
        // ...et l'operation est intacte : elle ne depend pas de son etiquette.
        QCOMPARE(compter(base.base(), QStringLiteral("SELECT COUNT(*) FROM transactions")),
                 qint64(1));
        QVERIFY(transactions.trouver(operation).id == operation);
    }

    void supprimer_une_operation_retire_ses_liaisons()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotEtiquette depot(&base);
        DepotTransaction transactions(&base);

        const int compte = creer_compte(base.base(), QStringLiteral("Courant"));
        const int categorie = creer_categorie(base.base(), QStringLiteral("Restaurant"));
        const int operation = transactions.inserer(
            une_transaction(compte, categorie, QStringLiteral("2026-12-01")));
        const int maison = depot.inserer(une_etiquette(QStringLiteral("Maison"),
                                                        QStringLiteral("#ff9f0a")));
        QVERIFY(depot.lier(operation, maison));

        QVERIFY(transactions.supprimer(operation));

        // La cascade inverse : l'etiquette reste, sa liaison part.
        QCOMPARE(compter(base.base(),
                         QStringLiteral("SELECT COUNT(*) FROM transaction_etiquettes")),
                 qint64(0));
        QCOMPARE(compter(base.base(), QStringLiteral("SELECT COUNT(*) FROM etiquettes")),
                 qint64(1));
    }

    // --- Les nombres -------------------------------------------------------
    void compter_et_lister_avec_nombres()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotEtiquette depot(&base);
        DepotTransaction transactions(&base);

        const int compte = creer_compte(base.base(), QStringLiteral("Courant"));
        const int categorie = creer_categorie(base.base(), QStringLiteral("Restaurant"));
        const int maison = depot.inserer(une_etiquette(QStringLiteral("Maison"),
                                                        QStringLiteral("#ff9f0a")));
        depot.inserer(une_etiquette(QStringLiteral("Projet"), QStringLiteral("#0a84ff")));

        for (int i = 0; i < 3; ++i) {
            const int operation = transactions.inserer(
                une_transaction(compte, categorie,
                                QStringLiteral("2026-12-%1").arg(i + 1, 2, 10, QLatin1Char('0'))));
            QVERIFY(depot.lier(operation, maison));
        }

        QCOMPARE(depot.compter_transactions(maison), 3);

        const QList<Etiquette> liste = depot.lister_avec_nombres();
        QCOMPARE(liste.size(), 2);
        QCOMPARE(liste.at(0).utilisations, 3);
        QCOMPARE(liste.at(1).utilisations, 0);
    }

    // --- L'enregistrement d'une operation porte ses etiquettes -------------
    void l_enregistrement_d_une_operation_porte_ses_etiquettes()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotEtiquette depot(&base);
        DepotTransaction transactions(&base);

        const int compte = creer_compte(base.base(), QStringLiteral("Courant"));
        const int categorie = creer_categorie(base.base(), QStringLiteral("Restaurant"));
        const int maison = depot.inserer(une_etiquette(QStringLiteral("Maison"),
                                                        QStringLiteral("#ff9f0a")));
        const int remb = depot.inserer(une_etiquette(QStringLiteral("Remboursable"),
                                                      QStringLiteral("#32d74b")));

        Transaction operation = une_transaction(compte, categorie,
                                                QStringLiteral("2026-12-01"));
        operation.etiquettes_ids = QList<int>() << maison << remb;
        const int id = transactions.inserer(operation);
        QVERIFY(id > 0);

        // Relue : les etiquettes reviennent, dans l'ordre d'affichage.
        Transaction relue = transactions.trouver(id);
        QCOMPARE(relue.etiquettes_ids, QList<int>() << maison << remb);
        // Et la liste aussi (une seule requete pour toutes les lignes).
        QCOMPARE(transactions.lister(FiltreTransactions()).first().etiquettes_ids.size(), 2);

        // Modification SANS etiquette : la structure fait foi, tout est retire.
        relue.etiquettes_ids.clear();
        QVERIFY(transactions.mettre_a_jour(relue));
        QVERIFY(transactions.trouver(id).etiquettes_ids.isEmpty());

        // Restauration (sprint 07) : l'operation revient avec ses etiquettes.
        Transaction a_restaurer = transactions.trouver(id);
        a_restaurer.etiquettes_ids = QList<int>() << remb;
        QVERIFY(transactions.supprimer(id));
        QCOMPARE(transactions.inserer_avec_identifiant(a_restaurer), id);
        QCOMPARE(transactions.trouver(id).etiquettes_ids, QList<int>() << remb);
    }

    // --- Le filtre ---------------------------------------------------------
    void le_filtre_par_etiquette_et_ses_combinaisons()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotEtiquette depot(&base);
        DepotTransaction transactions(&base);

        const int compte = creer_compte(base.base(), QStringLiteral("Courant"));
        const int alimentation = creer_categorie(base.base(), QStringLiteral("Restaurant"));
        const int transport = creer_categorie(base.base(), QStringLiteral("Carburant"));
        const int maison = depot.inserer(une_etiquette(QStringLiteral("Maison"),
                                                        QStringLiteral("#ff9f0a")));
        const int remb = depot.inserer(une_etiquette(QStringLiteral("Remboursable"),
                                                      QStringLiteral("#32d74b")));

        Transaction une = une_transaction(compte, alimentation, QStringLiteral("2026-12-01"));
        une.etiquettes_ids = QList<int>() << maison;
        const int id_une = transactions.inserer(une);

        Transaction deux = une_transaction(compte, transport, QStringLiteral("2026-12-02"));
        deux.etiquettes_ids = QList<int>() << maison << remb;
        const int id_deux = transactions.inserer(deux);

        const int id_trois = transactions.inserer(
            une_transaction(compte, alimentation, QStringLiteral("2026-12-03")));

        // Etiquette seule.
        FiltreTransactions filtre;
        filtre.etiquette_id = maison;
        QCOMPARE(transactions.lister(filtre).size(), 2);

        // Etiquette + categorie : le ET des criteres, pas un OU.
        filtre.categorie_id = alimentation;
        const QList<Transaction> combinees = transactions.lister(filtre);
        QCOMPARE(combinees.size(), 1);
        QCOMPARE(combinees.first().id, id_une);

        // Etiquette inexistante : aucune ligne, pas une erreur.
        filtre = FiltreTransactions();
        filtre.etiquette_id = 9999;
        QVERIFY(transactions.lister(filtre).isEmpty());

        // Sans critere : tout revient (aucune ligne perdue par le filtre).
        QCOMPARE(transactions.lister(FiltreTransactions()).size(), 3);
        QVERIFY(id_deux > 0);
        QVERIFY(id_trois > 0);
    }
};

DECLARER_TEST(TestDepotEtiquette)
#include "test_depot_etiquette.moc"
