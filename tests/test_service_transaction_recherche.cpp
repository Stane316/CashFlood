// ----------------------------------------------------------------------------
// test_service_transaction_recherche.cpp
// Rôle    : vérifie la partie « recherche » de ServiceTransaction (M6, étapes S1 et S2).
// Module  : M6 (recherche)   Auteur : Stane   Date : 03/12/2026
// Remarque : base « :memory: » à chaque cas. Deux comptes, dont un nom ACCENTUÉ
//           (« Café Bar ») : sans lui, on ne prouverait pas que la recherche regarde
//           aussi le nom du compte. Catégories par défaut : 1 Alimentation, 2 Transport,
//           9 Divers.
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QSqlQuery>

#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/services/service_transaction.h"
#include "registre_tests.h"

class TestServiceTransactionRecherche : public QObject
{
    Q_OBJECT

private:
    GestionnaireBase m_gestionnaire;
    DepotTransaction *m_depot_transaction = nullptr;
    DepotCompte *m_depot_compte = nullptr;
    DepotCategorie *m_depot_categorie = nullptr;
    ServiceTransaction *m_service = nullptr;
    int m_compte_mobile = 0;   // « Mobile money »
    int m_compte_cafe = 0;     // « Café Bar » : un compte dont le NOM porte un accent

    int ajouter_compte(const QString &nom, int ordre)
    {
        QSqlQuery requete(m_gestionnaire.base());
        requete.prepare(QStringLiteral("INSERT INTO comptes (nom, ordre) VALUES (?, ?)"));
        requete.addBindValue(nom);
        requete.addBindValue(ordre);
        if (!requete.exec()) {
            return 0;
        }
        return requete.lastInsertId().toInt();
    }

    // Insère par le DÉPÔT (pas par le service) : on teste la recherche, pas la validation
    // d'une saisie. Une description vide est permise, comme dans l'application.
    int ajouter(int compte, int categorie, TypeTransaction type, qint64 montant,
                const QDate &date, const QString &description)
    {
        Transaction operation;
        operation.compte_id = compte;
        operation.categorie_id = categorie;
        operation.type = type;
        operation.montant = montant;
        operation.date_operation = date;
        operation.description = description;
        return m_depot_transaction->inserer(operation);
    }

    static QList<int> ids(const QList<Transaction> &liste)
    {
        QList<int> resultat;
        for (const Transaction &operation : liste) {
            resultat.append(operation.id);
        }
        return resultat;
    }

private slots:
    void init()
    {
        QVERIFY(m_gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        m_depot_transaction = new DepotTransaction(&m_gestionnaire);
        m_depot_compte = new DepotCompte(&m_gestionnaire);
        m_depot_categorie = new DepotCategorie(&m_gestionnaire);
        m_service = new ServiceTransaction(m_depot_transaction, m_depot_compte,
                                           m_depot_categorie);
        m_compte_mobile = ajouter_compte(QStringLiteral("Mobile money"), 1);
        m_compte_cafe = ajouter_compte(QStringLiteral("Café Bar"), 2);
        QVERIFY(m_compte_mobile > 0);
        QVERIFY(m_compte_cafe > 0);
    }

    void cleanup()
    {
        delete m_service;
        m_service = nullptr;
        delete m_depot_categorie;
        m_depot_categorie = nullptr;
        delete m_depot_compte;
        m_depot_compte = nullptr;
        delete m_depot_transaction;
        m_depot_transaction = nullptr;
        m_gestionnaire.fermer();
    }

    // ------------------------------------------------------------- accents et casse

    void un_texte_sans_accent_trouve_une_description_accentuee()
    {
        const int cafe = ajouter(m_compte_mobile, 1, TypeTransaction::depense, 500,
                                 QDate(2026, 11, 3), QStringLiteral("Café du matin"));
        ajouter(m_compte_mobile, 1, TypeTransaction::depense, 700, QDate(2026, 11, 4),
                QStringLiteral("Déjeuner"));

        FiltreTransactions filtre;
        filtre.texte = QStringLiteral("cafe");
        QCOMPARE(ids(m_service->rechercher(filtre)), QList<int>() << cafe);
    }

    void un_texte_accentue_trouve_une_description_sans_accent()
    {
        const int identifiant = ajouter(m_compte_mobile, 1, TypeTransaction::depense, 500,
                                        QDate(2026, 11, 3), QStringLiteral("cafe noir"));

        FiltreTransactions filtre;
        filtre.texte = QStringLiteral("CAFÉ");
        QCOMPARE(ids(m_service->rechercher(filtre)), QList<int>() << identifiant);
    }

    void un_morceau_de_mot_suffit()
    {
        const int identifiant = ajouter(m_compte_mobile, 1, TypeTransaction::depense, 500,
                                        QDate(2026, 11, 3), QStringLiteral("Électricité"));

        FiltreTransactions filtre;
        filtre.texte = QStringLiteral("lectri");
        QCOMPARE(ids(m_service->rechercher(filtre)), QList<int>() << identifiant);
    }

    // ------------------------------------------------------------ plusieurs mots (ET)

    void tous_les_mots_doivent_etre_presents_dans_n_importe_quel_ordre()
    {
        const int voulu = ajouter(m_compte_mobile, 2, TypeTransaction::depense, 1500,
                                  QDate(2026, 11, 3), QStringLiteral("Taxi moto aéroport"));
        ajouter(m_compte_mobile, 2, TypeTransaction::depense, 1500, QDate(2026, 11, 4),
                QStringLiteral("Taxi ville"));

        FiltreTransactions filtre;
        filtre.texte = QStringLiteral("aeroport TAXI");
        QCOMPARE(ids(m_service->rechercher(filtre)), QList<int>() << voulu);
    }

    void un_mot_peut_venir_de_la_description_et_un_autre_de_la_categorie()
    {
        const int voulu = ajouter(m_compte_mobile, 2, TypeTransaction::depense, 500,
                                  QDate(2026, 11, 3), QStringLiteral("Course nocturne"));
        ajouter(m_compte_mobile, 1, TypeTransaction::depense, 500, QDate(2026, 11, 4),
                QStringLiteral("Course marché"));

        FiltreTransactions filtre;
        filtre.texte = QStringLiteral("nocturne transport");
        QCOMPARE(ids(m_service->rechercher(filtre)), QList<int>() << voulu);
    }

    // -------------------------------------------------------- les autres champs cherchés

    void le_nom_de_la_categorie_est_cherche_meme_sans_description()
    {
        const int voulu = ajouter(m_compte_mobile, 1, TypeTransaction::depense, 500,
                                  QDate(2026, 11, 3), QString());
        ajouter(m_compte_mobile, 2, TypeTransaction::depense, 500, QDate(2026, 11, 4), QString());

        FiltreTransactions filtre;
        filtre.texte = QStringLiteral("alimentation");
        QCOMPARE(ids(m_service->rechercher(filtre)), QList<int>() << voulu);
    }

    void le_nom_du_compte_est_cherche_sans_tenir_compte_de_l_accent()
    {
        ajouter(m_compte_mobile, 1, TypeTransaction::depense, 500, QDate(2026, 11, 3),
                QStringLiteral("Riz"));
        const int au_bar = ajouter(m_compte_cafe, 1, TypeTransaction::depense, 500,
                                   QDate(2026, 11, 4), QStringLiteral("Riz"));

        FiltreTransactions filtre;
        filtre.texte = QStringLiteral("cafe bar");
        QCOMPARE(ids(m_service->rechercher(filtre)), QList<int>() << au_bar);
    }

    void une_description_vide_n_est_pas_un_probleme()
    {
        ajouter(m_compte_mobile, 9, TypeTransaction::revenu, 500, QDate(2026, 11, 3), QString());

        FiltreTransactions filtre;
        filtre.texte = QStringLiteral("divers");
        QCOMPARE(m_service->rechercher(filtre).size(), 1);
    }

    // ----------------------------------------------------------------------- limites

    void aucun_resultat_donne_une_liste_vide()
    {
        ajouter(m_compte_mobile, 1, TypeTransaction::depense, 500, QDate(2026, 11, 3),
                QStringLiteral("Riz"));

        FiltreTransactions filtre;
        filtre.texte = QStringLiteral("xyz");
        QVERIFY(m_service->rechercher(filtre).isEmpty());
    }

    void sans_texte_ou_avec_des_espaces_on_obtient_tout_dans_l_ordre_du_depot()
    {
        const int premiere = ajouter(m_compte_mobile, 1, TypeTransaction::depense, 500,
                                     QDate(2026, 11, 3), QStringLiteral("A"));
        const int seconde = ajouter(m_compte_mobile, 1, TypeTransaction::depense, 500,
                                    QDate(2026, 11, 9), QStringLiteral("B"));

        FiltreTransactions filtre;
        // Date décroissante : c'est l'ordre du dépôt, et il n'est pas retouché.
        QCOMPARE(ids(m_service->rechercher(filtre)), QList<int>() << seconde << premiere);

        filtre.texte = QStringLiteral("    ");
        QCOMPARE(ids(m_service->rechercher(filtre)), QList<int>() << seconde << premiere);
    }

    void le_texte_se_combine_avec_les_criteres_structures()
    {
        ajouter(m_compte_mobile, 1, TypeTransaction::depense, 500, QDate(2026, 11, 3),
                QStringLiteral("Café"));
        const int voulu = ajouter(m_compte_mobile, 1, TypeTransaction::depense, 5000,
                                  QDate(2026, 11, 20), QStringLiteral("Café"));
        ajouter(m_compte_mobile, 2, TypeTransaction::depense, 5000, QDate(2026, 11, 21),
                QStringLiteral("Café"));

        FiltreTransactions filtre;
        filtre.texte = QStringLiteral("cafe");
        filtre.categorie_id = 1;
        filtre.montant_min = 1000;
        QCOMPARE(ids(m_service->rechercher(filtre)), QList<int>() << voulu);
    }

    // ---------------------------------------------------------- valider_filtre (RM-R1)

    void un_filtre_vide_est_valide()
    {
        QVERIFY(m_service->valider_filtre(FiltreTransactions()).est_succes());
    }

    void des_bornes_egales_sont_valides()
    {
        FiltreTransactions filtre;
        filtre.date_min = QDate(2026, 11, 5);
        filtre.date_max = QDate(2026, 11, 5);
        filtre.montant_min = 1000;
        filtre.montant_max = 1000;
        QVERIFY(m_service->valider_filtre(filtre).est_succes());
    }

    void des_dates_inversees_sont_refusees_avec_un_message()
    {
        FiltreTransactions filtre;
        filtre.date_min = QDate(2026, 11, 6);
        filtre.date_max = QDate(2026, 11, 5);

        const Resultat resultat = m_service->valider_filtre(filtre);
        QVERIFY(!resultat.est_succes());
        QCOMPARE(resultat.message(),
                 QStringLiteral("La date de début doit précéder la date de fin."));
    }

    void une_seule_date_n_est_jamais_une_incoherence()
    {
        FiltreTransactions filtre;
        filtre.date_min = QDate(2026, 11, 6);
        QVERIFY(m_service->valider_filtre(filtre).est_succes());

        filtre = FiltreTransactions();
        filtre.date_max = QDate(2020, 1, 1);
        QVERIFY(m_service->valider_filtre(filtre).est_succes());
    }

    void des_montants_inverses_sont_refuses_avec_un_message()
    {
        FiltreTransactions filtre;
        filtre.montant_min = 5000;
        filtre.montant_max = 1000;

        const Resultat resultat = m_service->valider_filtre(filtre);
        QVERIFY(!resultat.est_succes());
        QCOMPARE(resultat.message(),
                 QStringLiteral("Le montant minimum ne peut pas dépasser le montant maximum."));
    }

    void un_montant_maximum_seul_n_est_pas_compare_a_zero()
    {
        // 0 veut dire « pas de borne » : 0 n'est PAS plus grand que 1 000.
        FiltreTransactions filtre;
        filtre.montant_max = 1000;
        QVERIFY(m_service->valider_filtre(filtre).est_succes());

        filtre = FiltreTransactions();
        filtre.montant_min = 1000;
        QVERIFY(m_service->valider_filtre(filtre).est_succes());
    }

    void un_montant_negatif_est_refuse()
    {
        FiltreTransactions filtre;
        filtre.montant_min = -5;

        const Resultat resultat = m_service->valider_filtre(filtre);
        QVERIFY(!resultat.est_succes());
        QCOMPARE(resultat.message(), QStringLiteral("Les montants doivent être positifs."));

        filtre = FiltreTransactions();
        filtre.montant_max = -1;
        QVERIFY(!m_service->valider_filtre(filtre).est_succes());
    }
};

DECLARER_TEST(TestServiceTransactionRecherche)
#include "test_service_transaction_recherche.moc"
