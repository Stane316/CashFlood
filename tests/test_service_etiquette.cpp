// ----------------------------------------------------------------------------
// test_service_etiquette.cpp
// Role    : les regles METIER des etiquettes (BO-3, sprint 08) : nom, unicite, couleur,
//           suppression protegee, liaisons.
// Module  : BO-3   Auteur : Stane   Date : 13/12/2026
// Remarque: le service est construit sur une vraie base « :memory: » : ce sont les regles
//           qui sont testees, mais elles s'appliquent a de vraies lignes -- un service
//           teste sur un faux depot ne prouverait rien du comportement livre.
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QSignalSpy>
#include <QSqlQuery>

#include "core/donnees/depot_etiquette.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/services/service_etiquette.h"
#include "registre_tests.h"

class TestServiceEtiquette : public QObject
{
    Q_OBJECT

private:
    static int creer_compte(const QSqlDatabase &base, const QString &nom)
    {
        QSqlQuery requete(base);
        requete.prepare(QStringLiteral("INSERT INTO comptes (nom, ordre) VALUES (?, 1)"));
        requete.addBindValue(nom);
        return requete.exec() ? requete.lastInsertId().toInt() : -1;
    }

    // « Restaurant » n'est pas une categorie par defaut : la table porte UNIQUE COLLATE
    // NOCASE, et « Alimentation » serait refusee a l'insertion.
    static int creer_categorie(const QSqlDatabase &base, const QString &nom)
    {
        QSqlQuery requete(base);
        requete.prepare(QStringLiteral("INSERT INTO categories (nom, est_systeme) VALUES (?, 0)"));
        requete.addBindValue(nom);
        return requete.exec() ? requete.lastInsertId().toInt() : -1;
    }

    static int creer_operation(DepotTransaction &depot, int compte_id, int categorie_id)
    {
        Transaction transaction;
        transaction.compte_id = compte_id;
        transaction.categorie_id = categorie_id;
        transaction.type = TypeTransaction::depense;
        transaction.montant = 2500;
        transaction.date_operation = QDate::fromString(QStringLiteral("2026-12-05"), Qt::ISODate);
        transaction.description = QStringLiteral("Restaurant");
        return depot.inserer(transaction);
    }

private slots:
    // --- Le nom ------------------------------------------------------------
    void un_nom_vide_est_refuse()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotEtiquette depot(&base);
        ServiceEtiquette service(&depot, &base);

        const Resultat resultat = service.creer(QString());
        QVERIFY(!resultat.est_succes());
        QVERIFY(resultat.message().contains(QStringLiteral("obligatoire")));
        QVERIFY(service.lister().isEmpty());
    }

    void un_nom_d_espaces_est_refuse()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotEtiquette depot(&base);
        ServiceEtiquette service(&depot, &base);

        const Resultat resultat = service.creer(QStringLiteral("   \t  "));
        QVERIFY(!resultat.est_succes());
        QVERIFY(service.lister().isEmpty());
    }

    void un_nom_trop_long_est_refuse()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotEtiquette depot(&base);
        ServiceEtiquette service(&depot, &base);

        const QString trop_long(ServiceEtiquette::LONGUEUR_NOM_MAX + 1, QChar('a'));
        const Resultat resultat = service.creer(trop_long);
        QVERIFY(!resultat.est_succes());
        QVERIFY(resultat.message().contains(QString::number(ServiceEtiquette::LONGUEUR_NOM_MAX)));

        // A la limite exacte : accepte, et les espaces de debut et de fin sont retires.
        const QString limite(ServiceEtiquette::LONGUEUR_NOM_MAX, QChar('b'));
        QVERIFY(service.creer(QStringLiteral(" ") + limite + QStringLiteral(" ")).est_succes());
        QCOMPARE(service.lister().first().nom, limite);
    }

    void un_doublon_de_casse_est_refuse()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotEtiquette depot(&base);
        ServiceEtiquette service(&depot, &base);

        QVERIFY(service.creer(QStringLiteral("Maison")).est_succes());
        const Resultat resultat = service.creer(QStringLiteral("MAISON"));
        QVERIFY(!resultat.est_succes());
        // Le message explique la regle, il ne se contente pas de refuser.
        QVERIFY(resultat.message().contains(QStringLiteral("majuscules")));
        QCOMPARE(service.lister().size(), 1);
    }

    void un_doublon_d_accents_est_refuse()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotEtiquette depot(&base);
        ServiceEtiquette service(&depot, &base);

        QVERIFY(service.creer(QStringLiteral("Épargne")).est_succes());
        // SQLite ne compare sans casse que l'ASCII : sans le controle en C++, « epargne »
        // passerait, et l'utilisateur verrait deux fois la meme etiquette.
        QVERIFY(!service.creer(QStringLiteral("epargne")).est_succes());
        QCOMPARE(service.lister().size(), 1);
    }

    // --- La couleur --------------------------------------------------------
    void une_couleur_invalide_est_refusee()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotEtiquette depot(&base);
        ServiceEtiquette service(&depot, &base);

        const Resultat resultat = service.creer(QStringLiteral("Maison"),
                                                QStringLiteral("rouge"));
        QVERIFY(!resultat.est_succes());
        QVERIFY(resultat.message().contains(QStringLiteral("#RRGGBB")));
        QVERIFY(service.lister().isEmpty());
    }

    void une_couleur_vide_recoit_la_premiere_teinte_libre()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotEtiquette depot(&base);
        ServiceEtiquette service(&depot, &base);

        QCOMPARE(int(service.creer(QStringLiteral("Maison")).id_cree()), 1);
        const QString premiere = service.lister().at(0).couleur;
        QVERIFY(!premiere.isEmpty());

        // La deuxieme etiquette ne recoit PAS la meme teinte : c'est tout l'objet de CO-6.
        QVERIFY(service.creer(QStringLiteral("Projet")).est_succes());
        const QList<Etiquette> liste = service.lister();
        QCOMPARE(liste.size(), 2);
        QVERIFY(liste.at(0).couleur != liste.at(1).couleur);

        // Une couleur donnee est enregistree en minuscules (normalisation).
        QVERIFY(service.creer(QStringLiteral("Sable"), QStringLiteral("#B0895F")).est_succes());
        QCOMPARE(service.lister().at(2).couleur, QStringLiteral("#b0895f"));
    }

    // --- Le renommage ------------------------------------------------------
    void renommer_sa_propre_casse_est_permis()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotEtiquette depot(&base);
        ServiceEtiquette service(&depot, &base);

        const int id = int(service.creer(QStringLiteral("Maison")).id_cree());
        // Sans ignorer_id, l'etiquette se verrait elle-meme et rien ne serait renommable.
        QVERIFY(service.renommer(id, QStringLiteral("MAISON")).est_succes());
        QCOMPARE(service.trouver(id).nom, QStringLiteral("MAISON"));

        // En revanche, le nom d'une AUTRE etiquette est toujours refuse.
        QVERIFY(service.creer(QStringLiteral("Projet")).est_succes());
        QVERIFY(!service.renommer(id, QStringLiteral("projet")).est_succes());
    }

    void renommer_sans_couleur_conserve_la_couleur()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotEtiquette depot(&base);
        ServiceEtiquette service(&depot, &base);

        const int id = int(service.creer(QStringLiteral("Maison"),
                                         QStringLiteral("#5e5ce6")).id_cree());
        QVERIFY(service.renommer(id, QStringLiteral("Logement")).est_succes());
        QCOMPARE(service.trouver(id).couleur, QStringLiteral("#5e5ce6"));

        // Une couleur mal ecrite est refusee ET rien n'est modifie.
        QVERIFY(!service.renommer(id, QStringLiteral("Logement"), QStringLiteral("#12345")).est_succes());
        QCOMPARE(service.trouver(id).nom, QStringLiteral("Logement"));
        QCOMPARE(service.trouver(id).couleur, QStringLiteral("#5e5ce6"));
    }

    // --- La suppression ----------------------------------------------------
    void une_etiquette_systeme_ne_se_supprime_pas()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotEtiquette depot(&base);
        ServiceEtiquette service(&depot, &base);

        // Aucune etiquette systeme n'existe dans le produit : on en fabrique une en base,
        // pour prouver que la regle est ecrite et qu'elle ne depend pas du hasard.
        {
            QSqlQuery requete(base.base());
            QVERIFY(requete.exec(QStringLiteral(
                "INSERT INTO etiquettes (nom, couleur, ordre, est_systeme) "
                "VALUES ('Système', '#8e8e93', 99, 1)")));
        }

        const Etiquette systeme = service.lister().first();
        QVERIFY(systeme.est_systeme);
        const Resultat resultat = service.supprimer(systeme.id);
        QVERIFY(!resultat.est_succes());
        QVERIFY(resultat.message().contains(QStringLiteral("fournie avec l'application")));
        QCOMPARE(service.lister().size(), 1);
    }

    void supprimer_une_etiquette_utilisee_garde_les_operations()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotEtiquette depot(&base);
        DepotTransaction transactions(&base);
        ServiceEtiquette service(&depot, &base);

        const int compte = creer_compte(base.base(), QStringLiteral("Courant"));
        const int categorie = creer_categorie(base.base(), QStringLiteral("Restaurant"));
        const int operation = creer_operation(transactions, compte, categorie);
        const int id = int(service.creer(QStringLiteral("Maison")).id_cree());

        QVERIFY(service.affecter(operation, QList<int>() << id).est_succes());
        QCOMPARE(service.nombre_transactions(id), 1);

        // Le nombre annonce a l'utilisateur avant confirmation est le nombre reel.
        QVERIFY(service.supprimer(id).est_succes());
        QCOMPARE(service.lister().size(), 0);
        // L'operation, elle, est toujours la -- la fiche le dit mot pour mot.
        QVERIFY(transactions.trouver(operation).id == operation);
        QVERIFY(transactions.trouver(operation).etiquettes_ids.isEmpty());
    }

    // --- Les liaisons ------------------------------------------------------
    void affecter_remplace_la_selection()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotEtiquette depot(&base);
        DepotTransaction transactions(&base);
        ServiceEtiquette service(&depot, &base);

        const int compte = creer_compte(base.base(), QStringLiteral("Courant"));
        const int categorie = creer_categorie(base.base(), QStringLiteral("Restaurant"));
        const int operation = creer_operation(transactions, compte, categorie);
        const int maison = int(service.creer(QStringLiteral("Maison")).id_cree());
        const int remb = int(service.creer(QStringLiteral("Remboursable")).id_cree());

        QVERIFY(service.affecter(operation, QList<int>() << maison << remb).est_succes());
        QCOMPARE(service.etiquettes_de(operation).size(), 2);

        // On decoche « Maison » : elle doit disparaitre, pas rester par oubli.
        QVERIFY(service.affecter(operation, QList<int>() << remb).est_succes());
        QCOMPARE(service.etiquettes_de(operation), QList<int>() << remb);

        // Tout decocher est licite : une operation sans etiquette est un cas normal.
        QVERIFY(service.affecter(operation, QList<int>()).est_succes());
        QVERIFY(service.etiquettes_de(operation).isEmpty());
    }

    void les_noms_sortent_dans_l_ordre_d_affichage()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotEtiquette depot(&base);
        DepotTransaction transactions(&base);
        ServiceEtiquette service(&depot, &base);

        const int compte = creer_compte(base.base(), QStringLiteral("Courant"));
        const int categorie = creer_categorie(base.base(), QStringLiteral("Restaurant"));
        const int operation = creer_operation(transactions, compte, categorie);
        const int premiere = int(service.creer(QStringLiteral("Maison")).id_cree());
        const int seconde = int(service.creer(QStringLiteral("Remboursable")).id_cree());

        // Cochees dans le desordre : la lecture rend l'ordre des etiquettes.
        QVERIFY(service.affecter(operation, QList<int>() << seconde << premiere).est_succes());
        QCOMPARE(service.noms_de(operation),
                 QStringList() << QStringLiteral("Maison") << QStringLiteral("Remboursable"));
    }

    // --- Les signaux -------------------------------------------------------
    void les_modifications_emettent_le_signal()
    {
        GestionnaireBase base;
        QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotEtiquette depot(&base);
        ServiceEtiquette service(&depot, &base);

        QSignalSpy espion(&service, &ServiceEtiquette::etiquettes_modifiees);
        QVERIFY(service.creer(QStringLiteral("Maison")).est_succes());
        QCOMPARE(espion.count(), 1);

        const int id = service.lister().first().id;
        QVERIFY(service.renommer(id, QStringLiteral("Logement")).est_succes());
        QCOMPARE(espion.count(), 2);

        QVERIFY(service.supprimer(id).est_succes());
        QCOMPARE(espion.count(), 3);

        // Un ECHEC n'emet rien (RT-17) : c'est ce qui evite un rafraichissement pour rien.
        QVERIFY(!service.creer(QString()).est_succes());
        QCOMPARE(espion.count(), 3);
    }
};

DECLARER_TEST(TestServiceEtiquette)
#include "test_service_etiquette.moc"
