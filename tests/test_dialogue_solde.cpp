// ----------------------------------------------------------------------------
// test_dialogue_solde.cpp
// Rôle   : vérifier que le solde du compte est visible là où l'on décide de dépenser, et
//          que l'avertissement de découvert ne bloque rien.
// Module : UI (dialogue de transaction) — correctif C13
// Auteur : Stane            Date : 11/12/2026
// Remarque : ces cas ne jugent pas l'esthetique. Ils verifient ce qu'un programme PEUT
//            prouver : le texte affiche, sa mise a jour, sa disparition, et le fait que
//            l'enregistrement d'une depense en decouvert reste possible (decision PQ-3).
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>

#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/formatage_montant.h"
#include "core/modele/filtre_transactions.h"
#include "core/modele/transaction.h"
#include "core/services/service_categorie.h"
#include "core/services/service_compte.h"
#include "core/services/service_transaction.h"
#include "ui/dialogues/dialogue_transaction.h"

class TestDialogueSolde : public QObject
{
    Q_OBJECT

private:
    GestionnaireBase m_gestionnaire;
    DepotCompte *m_depotComptes = nullptr;
    DepotCategorie *m_depotCategories = nullptr;
    DepotTransaction *m_depotTransactions = nullptr;
    ServiceCompte *m_comptes = nullptr;
    ServiceCategorie *m_categories = nullptr;
    ServiceTransaction *m_transactions = nullptr;

    QLabel *etiquette_solde(const DialogueTransaction &dialogue) const
    {
        return dialogue.findChild<QLabel *>(QStringLiteral("etiquette_solde_compte"));
    }
    QLabel *alerte_solde(const DialogueTransaction &dialogue) const
    {
        return dialogue.findChild<QLabel *>(QStringLiteral("alerte_solde_compte"));
    }
    // Les montants sont formates par la MEME fonction que le produit : comparer a une
    // chaine ecrite a la main echouerait sur les espaces insecables du format FCFA.
    QString attendu(qint64 montant) const { return formater_montant(montant); }

    // Un compte de 51 500 F, tel que celui de la recette du 11/12/2026.
    // Pas de QVERIFY ici : la macro fait un `return;` et ne peut pas vivre dans une
    // fonction qui rend un identifiant. L'echec eventuel se voit dans le cas appelant,
    // qui recoit 0 et ne trouve alors aucun compte.
    int creer_compte_courant()
    {
        if (!m_comptes->creer(QStringLiteral("Courant"), 51500).est_succes()) {
            return 0;
        }
        return m_comptes->lister().first().id;
    }

private slots:
    void init()
    {
        QVERIFY(m_gestionnaire.ouvrir(QStringLiteral(":memory:")).est_succes());
        m_depotComptes = new DepotCompte(&m_gestionnaire);
        m_depotCategories = new DepotCategorie(&m_gestionnaire);
        m_depotTransactions = new DepotTransaction(&m_gestionnaire);
        m_comptes = new ServiceCompte(m_depotComptes, m_depotTransactions, &m_gestionnaire);
        m_categories = new ServiceCategorie(m_depotCategories, m_depotTransactions,
                                            &m_gestionnaire);
        m_transactions = new ServiceTransaction(m_depotTransactions, m_depotComptes,
                                                m_depotCategories);
    }

    void cleanup()
    {
        delete m_transactions;
        delete m_categories;
        delete m_comptes;
        delete m_depotTransactions;
        delete m_depotCategories;
        delete m_depotComptes;
        m_transactions = nullptr;
        m_categories = nullptr;
        m_comptes = nullptr;
        m_depotTransactions = nullptr;
        m_depotCategories = nullptr;
        m_depotComptes = nullptr;
        m_gestionnaire.fermer();
    }

    // --- 1. le solde s'affiche, et il est celui du compte ---

    void le_solde_du_compte_est_affiche_a_l_ouverture()
    {
        creer_compte_courant();
        DialogueTransaction dialogue(m_transactions, m_comptes, m_categories, Transaction());

        QVERIFY(etiquette_solde(dialogue) != nullptr);
        QVERIFY(etiquette_solde(dialogue)->isVisibleTo(&dialogue));
        QVERIFY2(etiquette_solde(dialogue)->text().contains(attendu(51500)),
                 qPrintable(etiquette_solde(dialogue)->text()));
    }

    void changer_de_compte_change_le_solde_affiche()
    {
        creer_compte_courant();
        QVERIFY(m_comptes->creer(QStringLiteral("Epargne"), 200000).est_succes());
        DialogueTransaction dialogue(m_transactions, m_comptes, m_categories, Transaction());

        auto *liste = dialogue.findChild<QComboBox *>(QStringLiteral("liste_deroulante_compte"));
        QVERIFY(liste != nullptr);
        QCOMPARE(liste->count(), 2);
        liste->setCurrentIndex(1);
        QVERIFY2(etiquette_solde(dialogue)->text().contains(attendu(200000)),
                 qPrintable(etiquette_solde(dialogue)->text()));
    }

    // --- 2. l'avertissement : quand il doit apparaitre, et quand il ne doit pas ---

    void une_depense_couverte_n_affiche_aucune_alerte()
    {
        creer_compte_courant();
        DialogueTransaction dialogue(m_transactions, m_comptes, m_categories, Transaction());

        dialogue.findChild<QRadioButton *>(QStringLiteral("case_depense"))->setChecked(true);
        dialogue.findChild<QLineEdit *>(QStringLiteral("champ_montant"))
            ->setText(QStringLiteral("50000"));

        QVERIFY(!alerte_solde(dialogue)->isVisibleTo(&dialogue));
    }

    void une_depense_au_dela_du_solde_affiche_une_alerte()
    {
        // Le cas exact de la recette : 52 dates de 52 000 sur un compte de 51 500.
        creer_compte_courant();
        DialogueTransaction dialogue(m_transactions, m_comptes, m_categories, Transaction());

        dialogue.findChild<QRadioButton *>(QStringLiteral("case_depense"))->setChecked(true);
        dialogue.findChild<QLineEdit *>(QStringLiteral("champ_montant"))
            ->setText(QStringLiteral("52000"));

        QVERIFY(alerte_solde(dialogue)->isVisibleTo(&dialogue));
        // Le chiffre negatif est ecrit, pas seulement colore (regle d'accessibilite).
        QVERIFY2(alerte_solde(dialogue)->text().contains(attendu(-500)),
                 qPrintable(alerte_solde(dialogue)->text()));
        // Et rien n'est bloque.
        QVERIFY(alerte_solde(dialogue)->text().contains(
            QStringLiteral("l'enregistrement reste possible")));
    }

    void l_avertissement_disparait_quand_le_montant_redevient_couvert()
    {
        // L'avertissement doit suivre la frappe, dans les deux sens : c'est la difference
        // entre un message qui informe et un message qui reste colle a l'ecran.
        creer_compte_courant();
        DialogueTransaction dialogue(m_transactions, m_comptes, m_categories, Transaction());
        auto *champ = dialogue.findChild<QLineEdit *>(QStringLiteral("champ_montant"));
        dialogue.findChild<QRadioButton *>(QStringLiteral("case_depense"))->setChecked(true);

        champ->setText(QStringLiteral("52000"));          // 500 F de decouvert
        QVERIFY(alerte_solde(dialogue)->isVisibleTo(&dialogue));

        champ->setText(QStringLiteral("10000"));          // largement couvert
        QVERIFY(!alerte_solde(dialogue)->isVisibleTo(&dialogue));

        // La limite exacte : une depense egale au solde laisse 0 F, ce n'est pas un
        // decouvert. L'avertissement ne doit pas apparaitre.
        champ->setText(QStringLiteral("51500"));
        QVERIFY(!alerte_solde(dialogue)->isVisibleTo(&dialogue));
    }

    void un_revenu_n_affiche_jamais_d_alerte()
    {
        creer_compte_courant();
        DialogueTransaction dialogue(m_transactions, m_comptes, m_categories, Transaction());

        dialogue.findChild<QRadioButton *>(QStringLiteral("case_revenu"))->setChecked(true);
        dialogue.findChild<QLineEdit *>(QStringLiteral("champ_montant"))
            ->setText(QStringLiteral("900000"));

        QVERIFY(!alerte_solde(dialogue)->isVisibleTo(&dialogue));
    }

    void un_montant_illisible_n_affiche_aucune_alerte()
    {
        creer_compte_courant();
        DialogueTransaction dialogue(m_transactions, m_comptes, m_categories, Transaction());

        dialogue.findChild<QRadioButton *>(QStringLiteral("case_depense"))->setChecked(true);
        dialogue.findChild<QLineEdit *>(QStringLiteral("champ_montant"))
            ->setText(QStringLiteral("abc"));

        QVERIFY(!alerte_solde(dialogue)->isVisibleTo(&dialogue));
        // Le solde, lui, reste lisible : on ne cache pas une information utile.
        QVERIFY(etiquette_solde(dialogue)->isVisibleTo(&dialogue));
    }

    // --- 3. en modification, l'operation ouverte ne compte pas deux fois ---

    void en_modification_le_solde_ne_compte_pas_deux_fois_l_operation()
    {
        const int compte = creer_compte_courant();
        Transaction depense;
        depense.compte_id = compte;
        depense.categorie_id = m_categories->divers().id;
        depense.type = TypeTransaction::depense;
        depense.montant = 50000;
        depense.date_operation = QDate::currentDate();
        QVERIFY(m_transactions->ajouter(depense).est_succes());

        // Le service voit 1 500 F (51 500 - 50 000). Le dialogue doit afficher 51 500 :
        // le solde AVANT l'operation qu'on est en train de modifier.
        Transaction existante = m_depotTransactions->lister(FiltreTransactions()).first();
        DialogueTransaction dialogue(m_transactions, m_comptes, m_categories, existante);

        QVERIFY2(etiquette_solde(dialogue)->text().contains(attendu(51500)),
                 qPrintable(etiquette_solde(dialogue)->text()));
    }

    // --- 4. la regle metier n'a pas change : le decouvert reste enregistrable ---

    void l_enregistrement_en_decouvert_reste_possible()
    {
        const int compte = creer_compte_courant();
        Transaction depense;
        depense.compte_id = compte;
        depense.categorie_id = m_categories->divers().id;
        depense.type = TypeTransaction::depense;
        depense.montant = 52000;             // 500 F de plus que le solde
        depense.date_operation = QDate::currentDate();

        // PQ-3 : aucune regle de solde dans valider(). L'ajout doit reussir.
        QVERIFY(m_transactions->ajouter(depense).est_succes());
        QCOMPARE(m_comptes->solde(m_comptes->lister().first()), qint64(-500));
    }
};

QTEST_MAIN(TestDialogueSolde)
#include "test_dialogue_solde.moc"
