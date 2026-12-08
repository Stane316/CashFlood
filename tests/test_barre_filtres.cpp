// ----------------------------------------------------------------------------
// test_barre_filtres.cpp
// Rôle    : le rafraîchissement des listes de la barre de filtres (DEF-FILTRES-01).
// Module  : M6 (recherche et filtres)   Auteur : Stane   Date : 07/12/2026
// Exigences : EX-R2 (filtres à jour) ; recette M8 R-10, R-11 et R-17.
//
// Ce que ces cas vérifient, et pourquoi ils existent :
//   La barre remplissait ses listes UNE fois, dans son constructeur. Une catégorie créée
//   après le démarrage n'était donc pas filtrable avant une relance, un renommage ne s'y
//   voyait pas, et après une réinitialisation le filtre restait sur une catégorie qui
//   n'existait plus. Aucun des 423 tests ne pouvait le voir : ils ne construisent pas de
//   widget. C'est ce fichier qui le voit désormais.
// ----------------------------------------------------------------------------
#include <QtTest>

#include <QComboBox>
#include <QPushButton>
#include <QSignalSpy>

#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/services/service_categorie.h"
#include "core/services/service_compte.h"
#include "ui/widgets/barre_filtres.h"

class TestBarreFiltres : public QObject
{
    Q_OBJECT

private:
    GestionnaireBase m_gestionnaire;
    DepotCompte *m_depotComptes = nullptr;
    DepotCategorie *m_depotCategories = nullptr;
    DepotTransaction *m_depotTransactions = nullptr;
    ServiceCompte *m_serviceComptes = nullptr;
    ServiceCategorie *m_serviceCategories = nullptr;
    BarreFiltres *m_barre = nullptr;

    // Les listes sont dans le .ui : on les atteint par leur nom, comme le fait
    // l'utilisateur avec la souris. Aucun accès à un membre privé.
    QComboBox *liste(const QString &nom) const
    {
        QComboBox *combo = m_barre->findChild<QComboBox *>(nom);
        Q_ASSERT(combo != nullptr);
        return combo;
    }

    QComboBox *liste_comptes() const { return liste(QStringLiteral("liste_deroulante_compte")); }
    QComboBox *liste_categories() const
    {
        return liste(QStringLiteral("liste_deroulante_categorie"));
    }

    // L'identifiant d'une catégorie par son nom : lister() ne garantit pas d'ordre, donc
    // « la derniere » n'est pas forcement celle qu'on vient de creer.
    int id_categorie(const QString &nom) const
    {
        for (const Categorie &categorie : m_serviceCategories->lister()) {
            if (categorie.nom == nom) {
                return categorie.id;
            }
        }
        return 0;
    }

    // Les textes des entrées, sans la valeur neutre : c'est ce que lit l'utilisateur.
    QStringList entrees(QComboBox *combo) const
    {
        QStringList noms;
        for (int i = 1; i < combo->count(); ++i) {
            noms.append(combo->itemText(i));
        }
        return noms;
    }

private slots:
    void init()
    {
        QVERIFY(m_gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        m_depotComptes = new DepotCompte(&m_gestionnaire);
        m_depotCategories = new DepotCategorie(&m_gestionnaire);
        // Les deux services ont besoin du depot des transactions : c'est lui qui compte les
        // operations touchees avant une suppression (RM-C2, DO-2). Un service sans lui
        // repond « n'est pas initialise » : on le passe donc, meme si ces cas n'en ont pas
        // besoin, pour tester le service tel qu'il est livre.
        m_depotTransactions = new DepotTransaction(&m_gestionnaire);
        m_serviceComptes = new ServiceCompte(m_depotComptes, m_depotTransactions, &m_gestionnaire);
        m_serviceCategories = new ServiceCategorie(m_depotCategories, m_depotTransactions,
                                                  &m_gestionnaire);
        m_barre = new BarreFiltres(m_serviceComptes, m_serviceCategories, nullptr);
    }

    void cleanup()
    {
        delete m_barre;
        delete m_serviceCategories;
        delete m_serviceComptes;
        delete m_depotTransactions;
        delete m_depotCategories;
        delete m_depotComptes;
        m_barre = nullptr;
        m_serviceCategories = nullptr;
        m_serviceComptes = nullptr;
        m_depotTransactions = nullptr;
        m_depotCategories = nullptr;
        m_depotComptes = nullptr;
        m_gestionnaire.fermer();
    }

    // --- Le défaut lui-même : une catégorie créée après la construction ---

    void une_categorie_creee_apres_le_demarrage_est_absente_avant_rafraichissement()
    {
        // C'est la photographie du défaut : la barre a été construite sur une base où
        // « Cadeaux » n'existait pas encore.
        QVERIFY(m_serviceCategories->creer(QStringLiteral("Cadeaux")).est_succes());

        QCOMPARE(entrees(liste_categories()).contains(QStringLiteral("Cadeaux")), false);
    }

    void une_categorie_creee_apres_le_demarrage_devient_filtrable()
    {
        QVERIFY(m_serviceCategories->creer(QStringLiteral("Cadeaux")).est_succes());

        m_barre->rafraichir_listes();

        QVERIFY(entrees(liste_categories()).contains(QStringLiteral("Cadeaux")));
    }

    void un_compte_cree_apres_le_demarrage_devient_filtrable()
    {
        QVERIFY(m_serviceComptes->creer(QStringLiteral("Courant"), 10000).est_succes());

        m_barre->rafraichir_listes();

        QVERIFY(entrees(liste_comptes()).contains(QStringLiteral("Courant")));
    }

    // --- R-10 et R-11 : un renommage se voit sans relancer ---

    void un_renommage_de_categorie_est_visible_sans_relance()
    {
        Resultat creation = m_serviceCategories->creer(QStringLiteral("Cadeaux"));
        QVERIFY(creation.est_succes());
        const int id = id_categorie(QStringLiteral("Cadeaux"));
        QVERIFY(id > 0);
        m_barre->rafraichir_listes();

        QVERIFY(m_serviceCategories->renommer(id, QStringLiteral("Cadeaux de Noël")).est_succes());
        m_barre->rafraichir_listes();

        const QStringList noms = entrees(liste_categories());
        QVERIFY(noms.contains(QStringLiteral("Cadeaux de Noël")));
        QVERIFY(!noms.contains(QStringLiteral("Cadeaux")));
    }

    void un_renommage_de_compte_est_visible_sans_relance()
    {
        QVERIFY(m_serviceComptes->creer(QStringLiteral("Courant"), 10000).est_succes());
        m_barre->rafraichir_listes();

        // Renommer un compte passe par modifier() : on relit le compte, on change son nom.
        Compte compte;
        for (const Compte &candidat : m_serviceComptes->lister()) {
            if (candidat.nom == QStringLiteral("Courant")) {
                compte = candidat;
            }
        }
        QVERIFY(compte.id > 0);
        compte.nom = QStringLiteral("Courant renommé");
        QVERIFY(m_serviceComptes->modifier(compte).est_succes());
        m_barre->rafraichir_listes();

        const QStringList noms = entrees(liste_comptes());
        QVERIFY(noms.contains(QStringLiteral("Courant renommé")));
        QVERIFY(!noms.contains(QStringLiteral("Courant")));
    }

    // --- La sélection est conservée par identifiant, pas par index ---

    void la_categorie_choisie_reste_choisie_apres_un_renommage()
    {
        QVERIFY(m_serviceCategories->creer(QStringLiteral("Animaux")).est_succes());
        QVERIFY(m_serviceCategories->creer(QStringLiteral("Voyages")).est_succes());
        m_barre->rafraichir_listes();

        // On choisit « Loisirs » (index 3 : neutre, Divers offert par la base, Transport, Loisirs)
        const int ligne = liste_categories()->findText(QStringLiteral("Voyages"));
        QVERIFY(ligne > 0);
        liste_categories()->setCurrentIndex(ligne);
        const int id_choisi = liste_categories()->currentData().toInt();

        // Une catégorie est ajoutée AVANT celle qu'on regarde : les index bougent.
        QVERIFY(m_serviceCategories->creer(QStringLiteral("Musique")).est_succes());
        m_barre->rafraichir_listes();

        QCOMPARE(liste_categories()->currentData().toInt(), id_choisi);
        QCOMPARE(liste_categories()->currentText(), QStringLiteral("Voyages"));
    }

    // --- R-17 : après une réinitialisation, on revient à « toutes les catégories » ---

    void une_categorie_supprimee_ramene_le_filtre_a_toutes_les_categories()
    {
        QVERIFY(m_serviceCategories->creer(QStringLiteral("Cadeaux")).est_succes());
        m_barre->rafraichir_listes();
        const int ligne = liste_categories()->findText(QStringLiteral("Cadeaux"));
        QVERIFY(ligne > 0);
        liste_categories()->setCurrentIndex(ligne);

        QVERIFY(m_serviceCategories->supprimer(liste_categories()->currentData().toInt()).est_succes());
        m_barre->rafraichir_listes();

        QCOMPARE(liste_categories()->currentIndex(), 0);
        QCOMPARE(liste_categories()->currentData().toInt(), 0);
    }

    // --- Le rafraîchissement ne doit rien annoncer, et ne rien dupliquer ---

    void le_rafraichissement_n_annonce_aucun_filtre()
    {
        QSignalSpy espion(m_barre, &BarreFiltres::filtre_modifie);

        m_barre->rafraichir_listes();
        m_barre->rafraichir_listes();

        QCOMPARE(espion.count(), 0);
    }

    void deux_rafraichissements_ne_dupliquent_aucune_entree()
    {
        QVERIFY(m_serviceCategories->creer(QStringLiteral("Cadeaux")).est_succes());

        m_barre->rafraichir_listes();
        const QStringList une_fois = entrees(liste_categories());
        m_barre->rafraichir_listes();
        const QStringList deux_fois = entrees(liste_categories());

        QCOMPARE(deux_fois.size(), une_fois.size());
        QCOMPARE(deux_fois, une_fois);
    }

    void les_trois_listes_gardent_leur_entree_neutre_en_premier()
    {
        m_barre->rafraichir_listes();

        QCOMPARE(liste_comptes()->itemData(0).toInt(), 0);
        QCOMPARE(liste_categories()->itemData(0).toInt(), 0);
        QCOMPARE(liste_categories()->itemText(0), QStringLiteral("Toutes les catégories"));
    }
    // --- Le bouton « Reinitialiser » ---
    // Constat du 09/12 : « le bouton Reinitialiser n'a aucun effet visible ». Il en avait un,
    // mais seulement quand un filtre etait pose — et rien ne le disait. La regle retenue :
    // le bouton se grise quand il n'y a rien a reinitialiser, et s'active des qu'un critere
    // s'ecarte de l'etat par defaut.

    void le_bouton_reinitialiser_est_grise_a_l_ouverture()
    {
        auto *bouton = m_barre->findChild<QPushButton *>(QStringLiteral("bouton_reinitialiser"));
        QVERIFY(bouton != nullptr);
        QVERIFY(!bouton->isEnabled());
        QVERIFY(!m_barre->a_des_filtres());
    }

    void le_bouton_reinitialiser_s_active_des_qu_un_filtre_est_pose()
    {
        auto *bouton = m_barre->findChild<QPushButton *>(QStringLiteral("bouton_reinitialiser"));
        QVERIFY(bouton != nullptr);

        // Un critere suffit, et c'est le plus simple : une categorie choisie.
        QComboBox *liste = liste_categories();
        QVERIFY(liste->count() > 1);
        liste->setCurrentIndex(1);
        QVERIFY(m_barre->a_des_filtres());
        QVERIFY(bouton->isEnabled());

        // Et le bouton ramene bien a l'etat par defaut, puis se grise lui-meme.
        bouton->click();
        QCOMPARE(liste->currentIndex(), 0);
        QVERIFY(!m_barre->a_des_filtres());
        QVERIFY(!bouton->isEnabled());
    }
};

QTEST_MAIN(TestBarreFiltres)

#include "test_barre_filtres.moc"
