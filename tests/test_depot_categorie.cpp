// ----------------------------------------------------------------------------
// test_depot_categorie.cpp
// Rôle    : vérifie l'étage D de M3 (DepotCategorie), étapes D1 à D3 de la fiche.
// Module  : M3 (catégories)          Exigences : EX-B1 · PQ-2 · PQ-5
// Auteur  : Stane                    Date : 30/11/2026
// Remarque: base « :memory: » à chaque test : aucun fichier partagé, aucun test ne dépend
//           de l'ordre des autres. Les règles métier (RM-K1, RM-K2) ne sont PAS testées
//           ici : elles appartiennent à ServiceCategorie (étage S).
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

#include "core/donnees/depot_categorie.h"
#include "core/donnees/gestionnaire_base.h"
#include "registre_tests.h"

class TestDepotCategorie : public QObject
{
    Q_OBJECT

private:
    // Nombre de lignes renvoyées par une requête « SELECT COUNT(*) ... ».
    static qint64 compter(const QSqlDatabase &base, const QString &sql)
    {
        QSqlQuery requete(base);
        if (!requete.exec(sql) || !requete.next())
            return -1;
        return requete.value(0).toLongLong();
    }

    // Crée un compte minimal : une transaction a toujours besoin d'un compte.
    static int creer_compte(const QSqlDatabase &base, const QString &nom)
    {
        QSqlQuery requete(base);
        requete.prepare(QStringLiteral("INSERT INTO comptes (nom, ordre) VALUES (?, 1)"));
        requete.addBindValue(nom);
        return requete.exec() ? requete.lastInsertId().toInt() : -1;
    }

    // Renseigne une transaction sur la catégorie donnée (RESTRICT la rendra indestructible).
    static bool creer_transaction(const QSqlDatabase &base, int compte_id, int categorie_id)
    {
        QSqlQuery requete(base);
        requete.prepare(QStringLiteral(
            "INSERT INTO transactions (compte_id, categorie_id, type, montant, date_operation)"
            " VALUES (?, ?, 'depense', 1000, '2026-11-30')"));
        requete.addBindValue(compte_id);
        requete.addBindValue(categorie_id);
        return requete.exec();
    }

    // Identifiant d'une catégorie par son nom, ou -1 : sert à préparer les tests, jamais à
    // vérifier un comportement (le dépôt ne doit pas être interrogé en SQL dans un test).
    static int identifiant_categorie(const QSqlDatabase &base, const QString &nom)
    {
        QSqlQuery requete(base);
        requete.prepare(QStringLiteral("SELECT id FROM categories WHERE nom = ?"));
        requete.addBindValue(nom);
        return (requete.exec() && requete.next()) ? requete.value(0).toInt() : -1;
    }

private slots:
    // --- D1 : lister, trouver, trouver_divers, inserer ---

    void lister_renvoie_les_neuf_categories_par_defaut()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&gestionnaire);

        const QList<Categorie> categories = depot.lister();

        QCOMPARE(categories.size(), 9);
        QCOMPARE(categories.first().nom, QStringLiteral("Alimentation"));
        QCOMPARE(categories.last().nom, QStringLiteral("Divers"));
    }

    // Schema v3 (lot L5) : la liste suit le RANG, puis l'identifiant. Une categorie creee en
    // dernier se place avant « Divers », qui garde son rang reserve et reste la derniere.
    void lister_suit_le_rang_puis_l_identifiant()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&gestionnaire);

        Categorie nouvelle;
        nouvelle.nom = QStringLiteral("Abonnements");
        const int creee = depot.inserer(nouvelle);
        QVERIFY(creee > 0);

        const QList<Categorie> categories = depot.lister();
        QCOMPARE(categories.size(), 10);
        QCOMPARE(categories.at(8).nom, QStringLiteral("Abonnements"));
        QCOMPARE(categories.last().nom, QStringLiteral("Divers"));
        QVERIFY(categories.last().est_systeme);

        for (int i = 1; i < categories.size(); ++i)
            QVERIFY(categories.at(i - 1).ordre <= categories.at(i).ordre);

        // Le rang de la nouvelle categorie est le dernier rang des categories de l'utilisateur
        // plus un : 9, juste avant le rang reserve de « Divers ».
        QCOMPARE(categories.at(8).ordre, 9);
    }

    void inserer_donne_toujours_le_rang_suivant()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&gestionnaire);

        for (int rang = 9; rang <= 12; ++rang) {
            Categorie nouvelle;
            nouvelle.nom = QStringLiteral("Categorie %1").arg(rang);
            QVERIFY(depot.inserer(nouvelle) > 0);
            const QList<Categorie> liste = depot.lister();
            QCOMPARE(liste.last().est_systeme, true);            // « Divers » reste derniere
            QCOMPARE(liste.at(liste.size() - 2).ordre, rang);
        }
    }

    void enregistrer_ordre_reecrit_les_rangs_dans_l_ordre_donne()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&gestionnaire);

        const QList<Categorie> avant = depot.lister();
        QList<int> ordre_inverse;
        for (int i = avant.size() - 1; i >= 0; --i) {
            if (!avant.at(i).est_systeme)
                ordre_inverse.append(avant.at(i).id);
        }

        QVERIFY(depot.enregistrer_ordre(ordre_inverse));

        const QList<Categorie> apres = depot.lister();
        QCOMPARE(apres.size(), 9);
        int rang = 0;
        for (const Categorie &categorie : apres) {
            if (categorie.est_systeme) {
                QCOMPARE(categorie.nom, QStringLiteral("Divers"));
                continue;
            }
            ++rang;
            QCOMPARE(categorie.id, ordre_inverse.at(rang - 1));
            QCOMPARE(categorie.ordre, rang);
        }
    }

    void enregistrer_ordre_ignore_un_identifiant_inconnu()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&gestionnaire);

        // 9999 n'existe pas : aucune ligne touchee, et ce n'est pas une erreur — une
        // categorie a pu disparaitre entre la lecture et l'ecriture.
        QVERIFY(depot.enregistrer_ordre(QList<int>() << 9999 << 2 << 1));
        QCOMPARE(depot.trouver(2).ordre, 2);
        QCOMPARE(depot.trouver(1).ordre, 3);
        // Une liste vide n'est pas un echec non plus.
        QVERIFY(depot.enregistrer_ordre(QList<int>()));
    }

    void trouver_renvoie_la_categorie_demandee()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&gestionnaire);

        const QList<Categorie> categories = depot.lister();
        const Categorie transport = depot.trouver(categories.at(1).id);

        QCOMPARE(transport.nom, QStringLiteral("Transport"));
        QVERIFY(!transport.est_systeme);
        QVERIFY(!transport.couleur.isNull());
    }

    void trouver_un_identifiant_inconnu_renvoie_une_categorie_vide()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&gestionnaire);

        const Categorie absente = depot.trouver(9999);

        QCOMPARE(absente.id, 0);
        QVERIFY(absente.nom.isEmpty());
    }

    void trouver_divers_renvoie_la_categorie_systeme()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&gestionnaire);

        const Categorie divers = depot.trouver_divers();

        QVERIFY(divers.id > 0);
        QVERIFY(divers.est_systeme);
        QCOMPARE(divers.nom, QStringLiteral("Divers"));
        // Une seule catégorie système doit exister dans la table.
        QCOMPARE(compter(gestionnaire.base(),
                         QStringLiteral("SELECT COUNT(*) FROM categories WHERE est_systeme = 1")),
                 qint64(1));
    }

    void trouver_divers_ne_depend_pas_du_nom()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&gestionnaire);

        {
            // On renomme la catégorie système en SQL : le dépôt doit continuer à la trouver,
            // car il lit est_systeme et non le texte « Divers » (fiche M3, piège 3).
            QSqlQuery requete(gestionnaire.base());
            QVERIFY(requete.exec(QStringLiteral(
                "UPDATE categories SET nom = 'Autres' WHERE est_systeme = 1")));
        }

        const Categorie divers = depot.trouver_divers();

        QVERIFY(divers.id > 0);
        QVERIFY(divers.est_systeme);
        QCOMPARE(divers.nom, QStringLiteral("Autres"));
    }

    void inserer_renvoie_un_identifiant_et_cree_une_categorie_non_systeme()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&gestionnaire);

        Categorie nouvelle;
        nouvelle.nom = QStringLiteral("Abonnements");
        const int identifiant = depot.inserer(nouvelle);

        QVERIFY(identifiant > 0);
        const Categorie creee = depot.trouver(identifiant);
        QCOMPARE(creee.id, identifiant);
        QCOMPARE(creee.nom, QStringLiteral("Abonnements"));
        QVERIFY(!creee.est_systeme);
    }

    void inserer_force_est_systeme_a_faux()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&gestionnaire);

        // Même si l'appelant se trompe, une catégorie créée n'est jamais la catégorie
        // système : sans cela, RM-K1 deviendrait contournable.
        Categorie nouvelle;
        nouvelle.nom = QStringLiteral("Fausse categorie systeme");
        nouvelle.est_systeme = true;
        const int identifiant = depot.inserer(nouvelle);

        QVERIFY(identifiant > 0);
        QVERIFY(!depot.trouver(identifiant).est_systeme);
        QCOMPARE(compter(gestionnaire.base(),
                         QStringLiteral("SELECT COUNT(*) FROM categories WHERE est_systeme = 1")),
                 qint64(1));
    }

    void inserer_renvoie_zero_si_le_nom_existe_deja()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&gestionnaire);

        Categorie doublon;
        doublon.nom = QStringLiteral("Transport"); // existe déjà parmi les neuf
        QCOMPARE(depot.inserer(doublon), 0);
        QCOMPARE(depot.lister().size(), 9);
    }

    // --- D2 : mettre_a_jour, supprimer ---

    void mettre_a_jour_change_le_nom_et_la_couleur()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&gestionnaire);

        Categorie transport = depot.trouver(identifiant_categorie(gestionnaire.base(),
                                                                  QStringLiteral("Transport")));
        QVERIFY(transport.id > 0);
        transport.nom = QStringLiteral("Déplacements");
        transport.couleur = QStringLiteral("#3366CC");

        QVERIFY(depot.mettre_a_jour(transport));

        const Categorie relue = depot.trouver(transport.id);
        QCOMPARE(relue.nom, QStringLiteral("Déplacements"));
        QCOMPARE(relue.couleur, QStringLiteral("#3366CC"));
        QVERIFY(!relue.est_systeme);
    }

    void mettre_a_jour_ne_modifie_pas_est_systeme()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&gestionnaire);

        Categorie divers = depot.trouver_divers();
        QVERIFY(divers.id > 0);
        divers.est_systeme = false; // tentative de contournement de RM-K1
        divers.nom = QStringLiteral("Autres");
        QVERIFY(depot.mettre_a_jour(divers));

        const Categorie relue = depot.trouver(divers.id);
        QVERIFY(relue.est_systeme);
        QCOMPARE(relue.nom, QStringLiteral("Autres"));
    }

    void mettre_a_jour_renvoie_faux_pour_un_identifiant_inconnu()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&gestionnaire);

        Categorie inconnue;
        inconnue.id = 9999;
        inconnue.nom = QStringLiteral("Fantome");
        QVERIFY(!depot.mettre_a_jour(inconnue));
    }

    void mettre_a_jour_refuse_un_nom_deja_utilise()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&gestionnaire);

        Categorie loisirs = depot.trouver(identifiant_categorie(gestionnaire.base(),
                                                                QStringLiteral("Loisirs")));
        loisirs.nom = QStringLiteral("Transport"); // appartient déjà à une autre catégorie

        QVERIFY(!depot.mettre_a_jour(loisirs));
        QCOMPARE(depot.trouver(loisirs.id).nom, QStringLiteral("Loisirs"));
    }

    void supprimer_une_categorie_sans_transaction_reussit()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&gestionnaire);

        const int loisirs = identifiant_categorie(gestionnaire.base(), QStringLiteral("Loisirs"));
        QVERIFY(loisirs > 0);

        QVERIFY(depot.supprimer(loisirs));

        QCOMPARE(depot.trouver(loisirs).id, 0);
        QCOMPARE(depot.lister().size(), 8);
    }

    void supprimer_une_categorie_utilisee_echoue()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&gestionnaire);

        const int loisirs = identifiant_categorie(gestionnaire.base(), QStringLiteral("Loisirs"));
        const int compte = creer_compte(gestionnaire.base(), QStringLiteral("Courant"));
        QVERIFY(loisirs > 0);
        QVERIFY(compte > 0);
        QVERIFY(creer_transaction(gestionnaire.base(), compte, loisirs));

        // ON DELETE RESTRICT : c'est le refus attendu (fiche M3, piège 1). Le dépôt n'a pas
        // à réaffecter : c'est le rôle du service, dans une seule transaction SQL (RM-K2).
        QVERIFY(!depot.supprimer(loisirs));
        QVERIFY(depot.trouver(loisirs).id > 0);
    }

    void supprimer_une_categorie_utilisee_ne_touche_pas_ses_transactions()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&gestionnaire);

        const int loisirs = identifiant_categorie(gestionnaire.base(), QStringLiteral("Loisirs"));
        const int compte = creer_compte(gestionnaire.base(), QStringLiteral("Courant"));
        QVERIFY(creer_transaction(gestionnaire.base(), compte, loisirs));
        QVERIFY(creer_transaction(gestionnaire.base(), compte, loisirs));

        QVERIFY(!depot.supprimer(loisirs));

        // Le refus ne doit rien laisser à moitié fait : les deux transactions sont toujours
        // là, toujours dans « Loisirs » (aucune réaffectation sauvage par le dépôt).
        QCOMPARE(compter(gestionnaire.base(),
                         QStringLiteral("SELECT COUNT(*) FROM transactions")),
                 qint64(2));
        QCOMPARE(compter(gestionnaire.base(),
                         QStringLiteral("SELECT COUNT(*) FROM transactions WHERE categorie_id = %1")
                             .arg(loisirs)),
                 qint64(2));
    }

    void supprimer_renvoie_faux_pour_un_identifiant_inconnu()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&gestionnaire);

        QVERIFY(!depot.supprimer(9999));
        QCOMPARE(depot.lister().size(), 9);
    }

    // --- D3 : nom_existe ---

    void nom_existe_ignore_la_casse()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&gestionnaire);

        QVERIFY(depot.nom_existe(QStringLiteral("transport")));
        QVERIFY(depot.nom_existe(QStringLiteral("TRANSPORT")));
        QVERIFY(depot.nom_existe(QStringLiteral("Transport")));
    }

    void nom_existe_ignore_les_accents()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&gestionnaire);

        // « Éducation » existe parmi les neuf ; SQLite (COLLATE NOCASE) ne saurait pas le
        // reconnaître : la comparaison se fait donc en C++ (QString::compare).
        QVERIFY(depot.nom_existe(QStringLiteral("éducation")));
        QVERIFY(depot.nom_existe(QStringLiteral("ÉDUCATION")));
        // Ni casse ni accent : le cas que seul un repliage Unicode attrape.
        QVERIFY(depot.nom_existe(QStringLiteral("EDUCATION")));
        QVERIFY(depot.nom_existe(QStringLiteral("education")));
        QVERIFY(!depot.nom_existe(QStringLiteral("EDUCATIF")));
    }

    void nom_existe_ignore_l_identifiant_indique()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&gestionnaire);

        const int transport = identifiant_categorie(gestionnaire.base(), QStringLiteral("Transport"));
        QVERIFY(transport > 0);

        // Une catégorie ne doit pas se voir elle-même : sinon impossible de changer la casse
        // de son propre nom (fiche M3, piège 4).
        QVERIFY(!depot.nom_existe(QStringLiteral("Transport"), transport));
        QVERIFY(!depot.nom_existe(QStringLiteral("transport"), transport));
        // En revanche, le nom d'une AUTRE catégorie reste détecté.
        QVERIFY(depot.nom_existe(QStringLiteral("Transport"), 1));
    }

    void nom_existe_ne_confond_pas_deux_noms_differents()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&gestionnaire);

        QVERIFY(!depot.nom_existe(QStringLiteral("Transports")));
        QVERIFY(!depot.nom_existe(QStringLiteral("Transpor")));
        QVERIFY(!depot.nom_existe(QString()));
    }

    void nom_existe_accepte_l_apostrophe()
    {
        GestionnaireBase gestionnaire;
        QVERIFY(gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&gestionnaire);

        // L'apostrophe est le piège des requêtes concaténées (RT-05) : elle doit passer par
        // addBindValue, à l'écriture comme à la lecture.
        Categorie epargne;
        epargne.nom = QStringLiteral("L'Épargne");
        QVERIFY(depot.inserer(epargne) > 0);

        QVERIFY(depot.nom_existe(QStringLiteral("L'Épargne")));
        QVERIFY(depot.nom_existe(QStringLiteral("l'épargne")));
        QVERIFY(!depot.nom_existe(QStringLiteral("L Epargne")));
    }
};

DECLARER_TEST(TestDepotCategorie)
#include "test_depot_categorie.moc"
