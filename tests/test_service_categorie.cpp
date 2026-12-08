// ----------------------------------------------------------------------------
// test_service_categorie.cpp
// Rôle    : cas de test de ServiceCategorie (M3, étapes S1 à S6).
// Auteur  : Stane   Date : 01/12/2026 (S4/S5 ajoutés le 03/12/2026)
// Remarque: S4 (réaffectation) et S5 (atomicité) sont couvertes ici depuis l'arrivée de
//           DepotTransaction (M4-D). S7 (budgets) reste à faire : DepotBudget existe depuis
//           M5-D, mais le service ne le reçoit pas encore.
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QSet>
#include <QSignalSpy>
#include <QSqlQuery>

#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/modele/palette_categories.h"
#include "core/services/service_categorie.h"
#include "registre_tests.h"

class TestServiceCategorie : public QObject
{
    Q_OBJECT

private:
    GestionnaireBase m_gestionnaire;
    DepotCategorie *m_depot = nullptr;
    DepotCompte *m_depot_comptes = nullptr;
    DepotTransaction *m_depot_transactions = nullptr;
    ServiceCategorie *m_service = nullptr;
    int m_compte = 0;

    // Range une operation de 1 000 FCFA dans une categorie, a la date du jour.
    void ajouter_une_depense(int categorie_id)
    {
        Transaction operation;
        operation.compte_id = m_compte;
        operation.categorie_id = categorie_id;
        operation.type = TypeTransaction::depense;
        operation.montant = 1000;
        operation.date_operation = QDate(2026, 11, 15);
        QVERIFY(m_depot_transactions->inserer(operation) > 0);
    }

    // Combien d'operations portent cette categorie, lu directement en base.
    int compter_en_base(int categorie_id)
    {
        QSqlQuery requete(m_gestionnaire.base());
        requete.prepare(QStringLiteral("SELECT COUNT(*) FROM transactions WHERE categorie_id = ?"));
        requete.addBindValue(categorie_id);
        if (!requete.exec() || !requete.next()) {
            return -1;
        }
        return requete.value(0).toInt();
    }

    // Retrouve une categorie par son nom, ou une valeur d'identifiant 0.
    Categorie par_nom(const QString &nom)
    {
        const QList<Categorie> toutes = m_service->lister();
        for (const Categorie &categorie : toutes) {
            if (categorie.nom == nom) {
                return categorie;
            }
        }
        return Categorie();
    }

private slots:
    void init()
    {
        QVERIFY(m_gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());

        // Les operations ont besoin d'un compte : sans cela, la contrainte de cle etrangere
        // refuserait la premiere insertion.
        QSqlQuery requete(m_gestionnaire.base());
        QVERIFY(
            requete.exec(QStringLiteral("INSERT INTO comptes (nom, ordre) VALUES ('Caisse', 1)")));
        m_compte = requete.lastInsertId().toInt();
        requete.finish();

        m_depot = new DepotCategorie(&m_gestionnaire);
        m_depot_comptes = new DepotCompte(&m_gestionnaire);
        m_depot_transactions = new DepotTransaction(&m_gestionnaire);
        m_service = new ServiceCategorie(m_depot, m_depot_transactions, &m_gestionnaire);
    }

    void cleanup()
    {
        delete m_service;      // detruit avant les depots, qui sont pretes, jamais possedes
        m_service = nullptr;
        delete m_depot_transactions;
        m_depot_transactions = nullptr;
        delete m_depot_comptes;
        m_depot_comptes = nullptr;
        delete m_depot;
        m_depot = nullptr;
        m_gestionnaire.fermer();
    }

    // ------------------------------------------------------------------ etat de depart

    void les_neuf_categories_par_defaut_sont_la()
    {
        const QList<Categorie> toutes = m_service->lister();
        QCOMPARE(toutes.size(), 9);
        QVERIFY(m_service->divers().id != 0);
        QVERIFY(m_service->divers().est_systeme);
    }

    // ------------------------------------------------------------------ S1 : creer

    void creer_retire_les_espaces_de_debut_et_de_fin()
    {
        const Resultat resultat = m_service->creer(QStringLiteral(" Abonnements "));
        QVERIFY(resultat.est_succes());
        QVERIFY(resultat.id_cree() > 0);
        QVERIFY(par_nom(QStringLiteral("Abonnements")).id == resultat.id_cree());
    }

    void creer_une_categorie_la_fait_apparaitre_dans_la_liste_et_elle_n_est_pas_systeme()
    {
        QCOMPARE(m_service->lister().size(), 9);
        QVERIFY(m_service->creer(QStringLiteral("Abonnements")).est_succes());
        QCOMPARE(m_service->lister().size(), 10);
        QVERIFY(!par_nom(QStringLiteral("Abonnements")).est_systeme);
    }

    void creer_refuse_un_nom_vide_ou_fait_d_espaces()
    {
        QVERIFY(!m_service->creer(QString()).est_succes());
        QVERIFY(!m_service->creer(QStringLiteral("   ")).est_succes());
        QVERIFY(!m_service->creer(QStringLiteral("\t\n")).est_succes());
        QCOMPARE(m_service->lister().size(), 9);   // rien n'a ete cree
    }

    void creer_accepte_quarante_caracteres_et_refuse_le_quarante_et_unieme()
    {
        const QString quarante = QString(40, QLatin1Char('a'));
        const QString quarante_et_un = QString(41, QLatin1Char('a'));

        QVERIFY(m_service->creer(quarante).est_succes());
        const Resultat trop_long = m_service->creer(quarante_et_un);
        QVERIFY(!trop_long.est_succes());
        QVERIFY(trop_long.message().contains(QStringLiteral("40")));
        QCOMPARE(m_service->lister().size(), 10);  // seule la bonne a ete creee
    }

    void creer_refuse_un_nom_deja_pris_sans_tenir_compte_de_la_casse()
    {
        // RM-K1 : « TRANSPORT » est le meme nom que « Transport ».
        const Resultat resultat = m_service->creer(QStringLiteral("TRANSPORT"));
        QVERIFY(!resultat.est_succes());
        QVERIFY(resultat.message().contains(QStringLiteral("existe déjà")));
        QCOMPARE(m_service->lister().size(), 9);
    }

    void creer_refuse_un_nom_deja_pris_sans_tenir_compte_des_accents()
    {
        // « éducation » et « Éducation » : SQLite (COLLATE NOCASE) ne saurait pas le voir.
        QVERIFY(!m_service->creer(QStringLiteral("éducation")).est_succes());
        QVERIFY(!m_service->creer(QStringLiteral("EDUCATION")).est_succes());
        QVERIFY(!m_service->creer(QStringLiteral("Education")).est_succes());
        QCOMPARE(m_service->lister().size(), 9);
    }

    void creer_deux_fois_le_meme_nom_echoue_la_seconde_fois()
    {
        QVERIFY(m_service->creer(QStringLiteral("Abonnements")).est_succes());
        QVERIFY(!m_service->creer(QStringLiteral("Abonnements")).est_succes());
        QCOMPARE(m_service->lister().size(), 10);
    }

    // ------------------------------------------------------------------ S2 : renommer

    void renommer_change_le_nom()
    {
        const int id = par_nom(QStringLiteral("Transport")).id;
        QVERIFY(m_service->renommer(id, QStringLiteral("Déplacements")).est_succes());
        QVERIFY(par_nom(QStringLiteral("Déplacements")).id == id);
        QVERIFY(par_nom(QStringLiteral("Transport")).id == 0);
    }

    void renommer_refuse_la_categorie_systeme()
    {
        const Resultat resultat = m_service->renommer(m_service->divers().id,
                                                      QStringLiteral("Autre"));
        QVERIFY(!resultat.est_succes());
        QVERIFY(resultat.message().contains(QStringLiteral("Divers")));
        QCOMPARE(par_nom(QStringLiteral("Divers")).nom, QStringLiteral("Divers"));
    }

    void renommer_accepte_de_changer_la_casse_de_son_propre_nom()
    {
        // Piege 4 : sans ignorer_id, la categorie se verrait elle-meme et refuserait.
        const int id = par_nom(QStringLiteral("Transport")).id;
        QVERIFY(m_service->renommer(id, QStringLiteral("transport")).est_succes());
        QCOMPARE(par_nom(QStringLiteral("transport")).id, id);
    }

    void renommer_refuse_le_nom_d_une_autre_categorie()
    {
        const int id = par_nom(QStringLiteral("Loisirs")).id;
        QVERIFY(!m_service->renommer(id, QStringLiteral("Transport")).est_succes());
        QCOMPARE(par_nom(QStringLiteral("Loisirs")).id, id);   // inchangee
    }

    void renommer_refuse_un_identifiant_inconnu()
    {
        const Resultat resultat = m_service->renommer(9999, QStringLiteral("Fantome"));
        QVERIFY(!resultat.est_succes());
        QVERIFY(resultat.message().contains(QStringLiteral("n'existe plus")));
    }

    void renommer_applique_rm_k1_au_nom_nouveau()
    {
        const int id = par_nom(QStringLiteral("Loisirs")).id;
        QVERIFY(!m_service->renommer(id, QStringLiteral("  ")).est_succes());
        QVERIFY(!m_service->renommer(id, QString(41, QLatin1Char('b'))).est_succes());
        QCOMPARE(par_nom(QStringLiteral("Loisirs")).id, id);
    }

    // ------------------------------------------------------------------ S3 : supprimer

    void supprimer_une_categorie_sans_transaction_reussit()
    {
        const int id = par_nom(QStringLiteral("Loisirs")).id;
        QVERIFY(m_service->supprimer(id).est_succes());
        QCOMPARE(m_service->lister().size(), 8);
        QVERIFY(par_nom(QStringLiteral("Loisirs")).id == 0);
    }

    void supprimer_refuse_la_categorie_systeme()
    {
        const Resultat resultat = m_service->supprimer(m_service->divers().id);
        QVERIFY(!resultat.est_succes());
        QVERIFY(resultat.message().contains(QStringLiteral("Divers")));
        QCOMPARE(m_service->lister().size(), 9);
    }

    void supprimer_refuse_un_identifiant_inconnu()
    {
        const Resultat resultat = m_service->supprimer(4242);
        QVERIFY(!resultat.est_succes());
        QVERIFY(resultat.message().contains(QStringLiteral("n'existe plus")));
        QCOMPARE(m_service->lister().size(), 9);
    }

    void une_categorie_creee_puis_supprimee_ramene_la_liste_a_neuf()
    {
        const Resultat creation = m_service->creer(QStringLiteral("Abonnements"));
        QVERIFY(creation.est_succes());
        QCOMPARE(m_service->lister().size(), 10);
        QVERIFY(m_service->supprimer(creation.id_cree()).est_succes());
        QCOMPARE(m_service->lister().size(), 9);
    }

    // ------------------------------------------------------------------ S6 : signal

    // ------------------------------------------------------------------ S4 : réaffectation

    void nombre_transactions_compte_les_operations_de_la_categorie()
    {
        const int abonnements = int(m_service->creer(QStringLiteral("Abonnements")).id_cree());
        QCOMPARE(m_service->nombre_transactions(abonnements), 0);

        ajouter_une_depense(abonnements);
        ajouter_une_depense(abonnements);
        QCOMPARE(m_service->nombre_transactions(abonnements), 2);

        // Une catégorie inconnue ou un identifiant absurde ne doivent pas interroger la base.
        QCOMPARE(m_service->nombre_transactions(9999), 0);
        QCOMPARE(m_service->nombre_transactions(0), 0);
        QCOMPARE(m_service->nombre_transactions(-3), 0);
    }

    void supprimer_reaffecte_les_operations_vers_divers()
    {
        // Le cœur de RM-K2 : rien ne doit être perdu. Deux opérations changent de catégorie
        // dans la même transaction SQL que la suppression.
        const int abonnements = int(m_service->creer(QStringLiteral("Abonnements")).id_cree());
        ajouter_une_depense(abonnements);
        ajouter_une_depense(abonnements);
        const int divers = m_service->divers().id;
        const int divers_avant = compter_en_base(divers);

        QVERIFY(m_service->supprimer(abonnements).est_succes());

        QCOMPARE(compter_en_base(abonnements), 0);       // plus rien dans l'ancienne
        QCOMPARE(compter_en_base(divers), divers_avant + 2);  // deux de plus dans Divers
        QCOMPARE(m_service->nombre_transactions(abonnements), 0);
        QCOMPARE(par_nom(QStringLiteral("Abonnements")).id, 0);  // la catégorie a disparu
        QCOMPARE(m_service->lister().size(), 9);
    }

    void supprimer_une_categorie_sans_operation_n_ecrit_aucune_operation()
    {
        // Le chemin d'une catégorie vide passe par la même transaction : il ne doit rien
        // déplacer et rester un succès.
        const int vide = int(m_service->creer(QStringLiteral("Vide")).id_cree());
        const int divers = m_service->divers().id;
        const int avant = compter_en_base(divers);

        QVERIFY(m_service->supprimer(vide).est_succes());
        QCOMPARE(compter_en_base(divers), avant);
        QCOMPARE(compter_en_base(vide), 0);
    }

    void supprimer_reaffecte_aussi_les_revenus()
    {
        // La réaffectation ne regarde pas le TYPE de l'opération : une catégorie peut
        // contenir des revenus, et ils doivent suivre comme le reste.
        const int salaires = int(m_service->creer(QStringLiteral("Salaires")).id_cree());
        Transaction revenu;
        revenu.compte_id = m_compte;
        revenu.categorie_id = salaires;
        revenu.type = TypeTransaction::revenu;
        revenu.montant = 50000;
        revenu.date_operation = QDate(2026, 11, 1);
        QVERIFY(m_depot_transactions->inserer(revenu) > 0);

        QVERIFY(m_service->supprimer(salaires).est_succes());
        QCOMPARE(compter_en_base(salaires), 0);
        QCOMPARE(m_depot_transactions->compter_par_categorie(m_service->divers().id) >= 1, true);
    }

    // ------------------------------------------------------------------ S5 : atomicité

    void sans_divers_la_suppression_echoue_et_ne_change_rien()
    {
        // S5 de la fiche : on retire « Divers » à la main, puis on tente de supprimer une
        // catégorie qui porte deux opérations. Le service doit refuser, et surtout ne rien
        // avoir déplacé : les deux opérations sont toujours dans leur catégorie.
        const int abonnements = int(m_service->creer(QStringLiteral("Abonnements")).id_cree());
        ajouter_une_depense(abonnements);
        ajouter_une_depense(abonnements);

        const int divers = m_service->divers().id;
        QSqlQuery requete(m_gestionnaire.base());
        QVERIFY(requete.exec(QStringLiteral("DELETE FROM categories WHERE est_systeme = 1")));
        requete.finish();
        QCOMPARE(m_service->divers().id, 0);  // elle a bien disparu

        QSignalSpy espion(m_service, &ServiceCategorie::categories_modifiees);
        const Resultat resultat = m_service->supprimer(abonnements);

        QVERIFY(!resultat.est_succes());
        QVERIFY(!resultat.message().isEmpty());
        QCOMPARE(compter_en_base(abonnements), 2);      // rien n'a bougé
        QVERIFY(par_nom(QStringLiteral("Abonnements")).id == abonnements);  // toujours là
        QCOMPARE(compter_en_base(divers), 0);           // et rien n'a été vers « Divers »
        QCOMPARE(espion.count(), 0);                    // aucun signal après un échec
    }

    // ------------------------------------------------------------------ U6 : réordonner

    void deplacer_monte_et_descend_dans_la_liste()
    {
        // L'ordre de depart est celui de la fiche ; on deplace « Transport » (2e) en haut.
        const QList<Categorie> depart = m_service->lister();
        const int transport = depart.at(1).id;
        const int alimentation = depart.at(0).id;

        QVERIFY(m_service->deplacer(transport, ServiceCategorie::Sens::monter).est_succes());

        QList<Categorie> apres = m_service->lister();
        QCOMPARE(apres.at(0).id, transport);
        QCOMPARE(apres.at(1).id, alimentation);

        // Et redescendre le remet a sa place.
        QVERIFY(m_service->deplacer(transport, ServiceCategorie::Sens::descendre).est_succes());
        apres = m_service->lister();
        QCOMPARE(apres.at(0).id, alimentation);
        QCOMPARE(apres.at(1).id, transport);
    }

    void deplacer_reordonne_tout_le_dernier_en_premier()
    {
        const QList<Categorie> depart = m_service->lister();
        const int derniere = depart.at(7).id;   // huitieme et derniere des personnalisees

        for (int geste = 0; geste < 7; ++geste) {
            QVERIFY(m_service->deplacer(derniere, ServiceCategorie::Sens::monter).est_succes());
        }

        const QList<Categorie> apres = m_service->lister();
        QCOMPARE(apres.at(0).id, derniere);
        QCOMPARE(apres.size(), 9);
        // « Divers » n'a pas bouge : elle reste la derniere.
        QCOMPARE(apres.last().nom, QStringLiteral("Divers"));
    }

    void deplacer_refuse_divers()
    {
        const Resultat resultat =
            m_service->deplacer(m_service->divers().id, ServiceCategorie::Sens::monter);
        QVERIFY(!resultat.est_succes());
        QVERIFY(resultat.message().contains(QStringLiteral("Divers")));
    }

    void deplacer_refuse_un_identifiant_inconnu()
    {
        const Resultat resultat = m_service->deplacer(9999, ServiceCategorie::Sens::monter);
        QVERIFY(!resultat.est_succes());
        QCOMPARE(resultat.message(), QStringLiteral("Cette catégorie n'existe plus."));
    }

    void deplacer_une_categorie_deja_en_bout_ne_change_rien()
    {
        // Geste sans consequence : la premiere ne peut pas monter, la derniere des
        // personnalisees ne peut pas descendre. Ce sont des succes sans effet, et surtout
        // sans signal — rien n'a change, la page n'a pas a se redessiner.
        const QList<Categorie> depart = m_service->lister();
        QSignalSpy espion(m_service, &ServiceCategorie::categories_modifiees);

        QVERIFY(m_service->deplacer(depart.at(0).id, ServiceCategorie::Sens::monter).est_succes());
        QVERIFY(
            m_service->deplacer(depart.at(7).id, ServiceCategorie::Sens::descendre).est_succes());
        QCOMPARE(espion.count(), 0);

        const QList<Categorie> apres = m_service->lister();
        for (int i = 0; i < depart.size(); ++i) {
            QCOMPARE(apres.at(i).id, depart.at(i).id);
        }
    }

    void deplacer_persiste_dans_le_rang_de_la_categorie()
    {
        // Le deplacement n'est pas un tri d'affichage : il est ecrit en base, donc une lecture
        // directe le retrouve.
        const int loisirs = m_service->lister().at(4).id;
        QVERIFY(m_service->deplacer(loisirs, ServiceCategorie::Sens::monter).est_succes());

        QSqlQuery requete(m_gestionnaire.base());
        QVERIFY(requete.exec(QStringLiteral("SELECT ordre FROM categories WHERE id = %1")
                                 .arg(loisirs)));
        QVERIFY(requete.next());
        QCOMPARE(requete.value(0).toInt(), 4);   // cinquieme avant, quatrieme apres
    }

    void supprimer_garde_l_ordre_des_autres()
    {
        // Supprimer une categorie ne reordonne rien : les rangs des autres sont inchanges.
        const QList<Categorie> depart = m_service->lister();
        const int cible = depart.at(2).id;
        const int suivante = depart.at(3).id;
        const int rang_suivante = depart.at(3).ordre;

        QVERIFY(m_service->supprimer(cible).est_succes());
        QCOMPARE(m_depot->trouver(suivante).ordre, rang_suivante);
    }

    void un_service_sans_depot_ne_plante_pas()
    {
        // Même garde que ServiceTransaction et ServiceBudget (durcissement du 03/12).
        ServiceCategorie sans_depot(nullptr, nullptr, nullptr);

        QVERIFY(sans_depot.lister().isEmpty());
        QCOMPARE(sans_depot.divers().id, 0);
        QCOMPARE(sans_depot.nombre_transactions(1), 0);

        const QString attendu = QStringLiteral("Le service des catégories n'est pas initialisé.");
        QCOMPARE(sans_depot.creer(QStringLiteral("X")).message(), attendu);
        QCOMPARE(sans_depot.renommer(1, QStringLiteral("X")).message(), attendu);
        QCOMPARE(sans_depot.supprimer(1).message(), attendu);
        QCOMPARE(sans_depot.deplacer(1, ServiceCategorie::Sens::monter).message(), attendu);
    }

    void le_signal_part_apres_chaque_succes_et_jamais_apres_un_echec()
    {
        QSignalSpy espion(m_service, &ServiceCategorie::categories_modifiees);
        QCOMPARE(espion.count(), 0);

        // Trois echecs : aucun signal.
        QVERIFY(!m_service->creer(QString()).est_succes());
        QVERIFY(!m_service->creer(QStringLiteral("TRANSPORT")).est_succes());
        QVERIFY(!m_service->supprimer(m_service->divers().id).est_succes());
        QCOMPARE(espion.count(), 0);

        // Un succes a la creation, un au renommage, un a la suppression : trois signaux.
        const Resultat creation = m_service->creer(QStringLiteral("Abonnements"));
        QVERIFY(creation.est_succes());
        QCOMPARE(espion.count(), 1);

        QVERIFY(m_service->renommer(creation.id_cree(), QStringLiteral("Abonnements divers"))
                    .est_succes());
        QCOMPARE(espion.count(), 2);

        QVERIFY(m_service->supprimer(creation.id_cree()).est_succes());
        QCOMPARE(espion.count(), 3);
    }

    // ------------------------------------------------------------------------
    // BO-3 (CO-3, CO-4, CO-5, CO-6) : les couleurs des categories.
    // ------------------------------------------------------------------------

    // CO-3 / CO-4 : chaque categorie de la base neuve a une couleur valide, toutes differentes,
    // et « Divers » porte la teinte neutre.
    void les_categories_par_defaut_ont_une_couleur_distincte()
    {
        const QList<Categorie> toutes = m_service->lister();
        QVERIFY(toutes.size() >= 2);

        QSet<QString> vues;
        for (const Categorie &categorie : toutes) {
            QVERIFY2(PaletteCategories::est_valide(categorie.couleur),
                     qPrintable(categorie.nom + QStringLiteral(" : ") + categorie.couleur));
            if (categorie.est_systeme) {
                QCOMPARE(categorie.couleur, PaletteCategories::neutre());
                continue; // la neutre ne fait pas partie de la palette : elle ne compte pas
            }
            vues.insert(categorie.couleur);
        }
        // Deux categories ordinaires ne doivent pas partager une teinte des l'ouverture.
        QCOMPARE(vues.size(), toutes.size() - 1);
    }

    // CO-6 : une categorie creee sans couleur recoit la premiere teinte de la palette
    // qu'aucune autre ne porte deja.
    void une_categorie_creee_sans_couleur_recoit_la_premiere_libre()
    {
        QStringList prises;
        const QList<Categorie> avant = m_service->lister();
        for (const Categorie &categorie : avant) {
            prises.append(categorie.couleur);
        }
        const QString attendue = PaletteCategories::premiere_libre(prises);

        const Resultat creation = m_service->creer(QStringLiteral("Animaux"));
        QVERIFY(creation.est_succes());

        const Categorie creee = m_depot->trouver(static_cast<int>(creation.id_cree()));
        QCOMPARE(creee.couleur, attendue);
        QVERIFY(PaletteCategories::est_valide(creee.couleur));
    }

    // CO-5 : une couleur mal ecrite est refusee, et RIEN n'est cree.
    void une_couleur_invalide_est_refusee_a_la_creation()
    {
        const int avant = m_service->lister().size();

        const Resultat refus = m_service->creer(QStringLiteral("Animaux"), QStringLiteral("orange"));
        QVERIFY(!refus.est_succes());
        QVERIFY2(refus.message().contains(QStringLiteral("#RRGGBB")),
                 qPrintable(refus.message()));

        // Le refus ne laisse aucune trace : ni categorie, ni couleur par defaut attribuee.
        QCOMPARE(m_service->lister().size(), avant);
    }

    // CO-5 : une couleur valide est enregistree, et en minuscules (une seule ecriture par
    // couleur, sans quoi la detection des doublons laisserait passer deux fois la meme).
    void une_couleur_valide_est_enregistree_en_minuscules()
    {
        const Resultat creation =
            m_service->creer(QStringLiteral("Animaux"), QStringLiteral("#BF5AF2"));
        QVERIFY(creation.est_succes());

        const Categorie creee = m_depot->trouver(static_cast<int>(creation.id_cree()));
        QCOMPARE(creee.couleur, QStringLiteral("#bf5af2"));
    }

    // CO-5 : renommer sans couleur conserve la couleur ; renommer avec une couleur mal ecrite
    // est refuse ET ne modifie rien (ni le nom, ni la couleur).
    void renommer_conserve_la_couleur_et_refuse_une_couleur_invalide()
    {
        const Resultat creation =
            m_service->creer(QStringLiteral("Animaux"), QStringLiteral("#32d74b"));
        QVERIFY(creation.est_succes());
        const int id = static_cast<int>(creation.id_cree());

        // Sans couleur : la couleur reste.
        QVERIFY(m_service->renommer(id, QStringLiteral("Animaux et plantes")).est_succes());
        QCOMPARE(m_depot->trouver(id).couleur, QStringLiteral("#32d74b"));

        // Avec une couleur valide : elle remplace l'ancienne.
        QVERIFY(m_service->renommer(id, QStringLiteral("Animaux et plantes"),
                                    QStringLiteral("#64D2FF"))
                    .est_succes());
        QCOMPARE(m_depot->trouver(id).couleur, QStringLiteral("#64d2ff"));

        // Avec une couleur mal ecrite : refus, et le nom precedent n'a pas bouge.
        QVERIFY(!m_service->renommer(id, QStringLiteral("Betail"), QStringLiteral("vert"))
                     .est_succes());
        const Categorie inchangee = m_depot->trouver(id);
        QCOMPARE(inchangee.nom, QStringLiteral("Animaux et plantes"));
        QCOMPARE(inchangee.couleur, QStringLiteral("#64d2ff"));
    }

    // CO-4 : la couleur de « Divers » ne se modifie pas, meme par un renommage valide par
    // ailleurs : la categorie systeme est refusee en bloc.
    void la_couleur_de_divers_n_est_pas_modifiable()
    {
        const Categorie divers = m_service->divers();
        QVERIFY(divers.id > 0);

        QVERIFY(!m_service->renommer(divers.id, QStringLiteral("Divers"),
                                     QStringLiteral("#ff453a"))
                     .est_succes());
        QCOMPARE(m_depot->trouver(divers.id).couleur, PaletteCategories::neutre());
    }

    // CO-4 (D4) : deux bases neuves donnent exactement les memes couleurs. C'est ce qui permet
    // a la capture d'une installation de valoir pour une autre, et ce qui rend la palette
    // testable sans passer par l'ecran.
    void deux_bases_neuves_donnent_les_memes_couleurs()
    {
        // La base du cas de test, deja ouverte par init().
        QStringList premiere;
        for (const Categorie &categorie : m_service->lister()) {
            premiere.append(categorie.nom + QLatin1Char('=') + categorie.couleur);
        }

        // Une seconde base neuve, independante : le gestionnaire ouvre une connexion a lui.
        GestionnaireBase autre;
        QVERIFY(autre.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCategorie depot(&autre);
        DepotTransaction transactions(&autre);
        ServiceCategorie service(&depot, &transactions, &autre);

        QStringList seconde;
        for (const Categorie &categorie : service.lister()) {
            seconde.append(categorie.nom + QLatin1Char('=') + categorie.couleur);
        }
        autre.fermer();

        QCOMPARE(seconde, premiere);
    }
};

DECLARER_TEST(TestServiceCategorie)
#include "test_service_categorie.moc"
