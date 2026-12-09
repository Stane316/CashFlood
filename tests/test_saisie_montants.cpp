// ---------------------------------------------------------------------------
// test_saisie_montants.cpp
// Rôle    : vérifier le correctif C14 (13/12/2026) :
//           1. un champ de montant ne contient QUE des chiffres, et le refus est dit ;
//           2. un compte neuf n'a plus de zéro pré-rempli (c'est un texte fantôme) et un
//              champ vide vaut 0 ;
//           3. un montant nul est refusé dans le dialogue d'une opération ;
//           4. Dépense / Revenu se voit comme un choix ;
//           5. la bordure d'une section (liste, tableau) ne s'allume plus au focus —
//              seule la ligne sélectionnée s'illumine.
// Module  : correctif C14
// Auteur  : Stane            Date : 13/12/2026
// Remarque : ces cas ne mesurent pas l'esthétique. Ils vérifient ce qui est vérifiable :
//            ce qui entre dans le champ, ce qui en est refusé, ce que le dialogue accepte,
//            et ce que la feuille de style ne contient plus.
// ---------------------------------------------------------------------------
#include <QtTest>

#include <QApplication>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>

#include "core/donnees/depot_categorie.h"
#include "core/formatage_montant.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/services/service_categorie.h"
#include "core/services/service_compte.h"
#include "core/services/service_transaction.h"
#include "ui/champs/champ_montant.h"
#include "ui/dialogues/dialogue_compte.h"
#include "ui/dialogues/dialogue_transaction.h"
#include "ui/theme.h"

class TestSaisieMontants : public QObject
{
    Q_OBJECT

private:
    GestionnaireBase m_base;
    DepotCompte *m_depotComptes = nullptr;
    DepotCategorie *m_depotCategories = nullptr;
    DepotTransaction *m_depotTransactions = nullptr;
    ServiceCompte *m_comptes = nullptr;
    ServiceCategorie *m_categories = nullptr;
    ServiceTransaction *m_transactions = nullptr;

    // Le compte des cas : il porte les opérations du dialogue de saisie.
    int m_compte_id = 0;

    QLineEdit *champ(QWidget *racine, const QString &nom) const
    {
        QLineEdit *zone = racine->findChild<QLineEdit *>(nom);
        Q_ASSERT(zone != nullptr);
        return zone;
    }

    QLabel *etiquette(QWidget *racine, const QString &nom) const
    {
        return racine->findChild<QLabel *>(nom);
    }

private slots:
    void initTestCase()
    {
        Theme::appliquer(Theme::Mode::Clair);
    }

    void init()
    {
        QVERIFY(m_base.ouvrir(QStringLiteral(":memory:")).est_succes());
        m_depotComptes = new DepotCompte(&m_base);
        m_depotCategories = new DepotCategorie(&m_base);
        m_depotTransactions = new DepotTransaction(&m_base);
        m_comptes = new ServiceCompte(m_depotComptes, m_depotTransactions, &m_base);
        m_categories = new ServiceCategorie(m_depotCategories, m_depotTransactions, &m_base);
        m_transactions = new ServiceTransaction(m_depotTransactions, m_depotComptes,
                                                m_depotCategories);
        m_compte_id = 0;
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
        // Chaque cas repart d'une base neuve : sans fermeture, le deuxieme ouvrir() de
        // « :memory: » echoue (la connexion precedente est encore ouverte).
        m_base.fermer();
    }

    // -----------------------------------------------------------------------
    // 1. La règle, sans fenêtre
    // -----------------------------------------------------------------------

    void les_lettres_sont_refusees_par_la_regle()
    {
        QVERIFY(ValidateurMontant::texte_admis(QStringLiteral("1500")));
        QVERIFY(ValidateurMontant::texte_admis(QStringLiteral("1 500")));
        QVERIFY(ValidateurMontant::texte_admis(QString()));

        QVERIFY(!ValidateurMontant::texte_admis(QStringLiteral("12a")));
        QVERIFY(!ValidateurMontant::texte_admis(QStringLiteral("abc")));
        QVERIFY(!ValidateurMontant::texte_admis(QStringLiteral("1,5")));   // pas de décimale
        // Le suffixe « FCFA » est toléré : c'est formater_montant() qui l'écrit dans les
        // champs qu'on rouvre. Une lettre AILLEURS, en revanche, reste refusée.
        QVERIFY(ValidateurMontant::texte_admis(QStringLiteral("1 500 FCFA")));
        QVERIFY(!ValidateurMontant::texte_admis(QStringLiteral("1 500 FCFA x")));
        QVERIFY(!ValidateurMontant::texte_admis(QStringLiteral("FCFA 1 500")));
    }

    void les_separateurs_de_milliers_sont_admis()
    {
        // Les trois séparateurs que formater_montant() peut produire : ordinaire,
        // insécable (U+00A0) et fine insécable (U+202F).
        QVERIFY(ValidateurMontant::texte_admis(QStringLiteral("1 500")));
        QVERIFY(ValidateurMontant::texte_admis(QStringLiteral("1\u00A0500")));
        QVERIFY(ValidateurMontant::texte_admis(QStringLiteral("1\u202F500")));
    }

    void le_signe_moins_n_est_admis_que_si_on_l_autorise()
    {
        // Un solde initial peut être négatif (RM-C2) ; un montant d'opération, jamais.
        QVERIFY(!ValidateurMontant::texte_admis(QStringLiteral("-2500"), false));
        QVERIFY(ValidateurMontant::texte_admis(QStringLiteral("-2500"), true));
        // Un signe au milieu n'est pas un signe, c'est une faute de frappe.
        QVERIFY(!ValidateurMontant::texte_admis(QStringLiteral("25-00"), true));
    }

    void un_montant_nul_se_reconnait()
    {
        QVERIFY(ValidateurMontant::montant_nul(QStringLiteral("0")));
        QVERIFY(ValidateurMontant::montant_nul(QStringLiteral("0 000")));
        QVERIFY(ValidateurMontant::montant_nul(QStringLiteral("000")));
        QVERIFY(ValidateurMontant::montant_nul(QString()));
        QVERIFY(!ValidateurMontant::montant_nul(QStringLiteral("10")));
        QVERIFY(!ValidateurMontant::montant_nul(QStringLiteral("0 001")));
    }

    // -----------------------------------------------------------------------
    // 2. Le champ branché sur une fenêtre
    // -----------------------------------------------------------------------

    void une_lettre_n_entre_pas_et_le_refus_est_dit()
    {
        QWidget fenetre;
        auto *zone = new QLineEdit(&fenetre);
        auto *message = new QLabel(&fenetre);
        message->setVisible(false);
        fenetre.show();
        QTest::qWaitForWindowExposed(&fenetre);

        ChampMontant *surveillance = ChampMontant::installer(zone, message);
        QVERIFY(surveillance != nullptr);

        QTest::keyClicks(zone, QStringLiteral("1a"));
        // Le « 1 » est entré, le « a » n'a jamais atteint le champ.
        QCOMPARE(zone->text(), QStringLiteral("1"));
        QCOMPARE(surveillance->refus(), 1);
        QVERIFY(message->isVisible());
        QVERIFY(message->text().contains(QStringLiteral("chiffres")));

        // Un chiffre de plus : la saisie est redevenue propre, le message s'efface.
        QTest::keyClicks(zone, QStringLiteral("5"));
        QCOMPARE(zone->text(), QStringLiteral("15"));
        QVERIFY(!message->isVisible());
    }

    void les_chiffres_entrent_normalement()
    {
        QWidget fenetre;
        auto *zone = new QLineEdit(&fenetre);
        ChampMontant *surveillance = ChampMontant::installer(zone);
        fenetre.show();
        QTest::qWaitForWindowExposed(&fenetre);

        QTest::keyClicks(zone, QStringLiteral("150000"));
        QCOMPARE(zone->text(), QStringLiteral("150000"));
        QCOMPARE(surveillance->refus(), 0);
    }

    void le_signe_moins_passe_quand_le_champ_l_accepte()
    {
        QWidget fenetre;
        auto *zone = new QLineEdit(&fenetre);
        ChampMontant *surveillance = ChampMontant::installer(zone, nullptr, true);
        fenetre.show();
        QTest::qWaitForWindowExposed(&fenetre);

        QTest::keyClicks(zone, QStringLiteral("-2500"));
        QCOMPARE(zone->text(), QStringLiteral("-2500"));
        QCOMPARE(surveillance->refus(), 0);
    }

    // -----------------------------------------------------------------------
    // 3. Le compte neuf : plus de zéro à supprimer
    // -----------------------------------------------------------------------

    void un_compte_neuf_n_a_plus_de_zero_pre_rempli()
    {
        DialogueCompte dialogue(m_comptes, Compte());

        auto *solde = champ(&dialogue, QStringLiteral("champ_solde_initial"));
        QVERIFY(solde->text().isEmpty());          // rien à effacer
        QCOMPARE(solde->placeholderText(), QStringLiteral("0"));   // le fantôme dit 0

        // Le validateur du champ accepte le signe moins (RM-C2), et rien d'autre.
        const auto *validateur = dynamic_cast<const ValidateurMontant *>(solde->validator());
        QVERIFY(validateur != nullptr);
        QVERIFY(validateur->texte_admis(QStringLiteral("-1500"), true));
    }

    void un_compte_cree_sans_solde_vaut_zero()
    {
        DialogueCompte dialogue(m_comptes, Compte());
        champ(&dialogue, QStringLiteral("champ_nom"))->setText(QStringLiteral("Caisse"));
        // Le solde est LAISSÉ VIDE : c'est le geste de l'utilisateur qui ne veut pas
        // toucher au champ. Il doit créer un compte à 0, pas provoquer une erreur.
        auto *valider = dialogue.findChild<QPushButton *>(QStringLiteral("bouton_valider"));
        QVERIFY(valider != nullptr);
        valider->click();

        const QList<Compte> comptes = m_comptes->lister();
        QCOMPARE(comptes.size(), 1);
        QCOMPARE(comptes.first().solde_initial, qint64(0));
    }

    void un_solde_negatif_reste_modifiable()
    {
        // Un compte à découvert existe (RM-C2). Le rouvrir ne doit pas être bloqué par le
        // validateur : le signe moins est admis dans CE champ.
        Compte compte;
        compte.nom = QStringLiteral("Découvert");
        compte.solde_initial = -7500;
        QVERIFY(m_comptes->creer(compte.nom, compte.solde_initial).est_succes());
        const Compte existant = m_comptes->lister().first();

        DialogueCompte dialogue(m_comptes, existant);
        auto *solde = champ(&dialogue, QStringLiteral("champ_solde_initial"));
        QCOMPARE(solde->text(), formater_montant(-7500));
        // Le champ affiche « -7 500 FCFA » (formater_montant) : le validateur tolère le
        // suffixe, sinon un compte à découvert deviendrait immodifiable.
        const auto *validateur = dynamic_cast<const ValidateurMontant *>(solde->validator());
        QVERIFY(validateur != nullptr);
        QString texte = solde->text();
        int position = texte.size();
        QVERIFY(validateur->validate(texte, position) != QValidator::Invalid);
    }

    // -----------------------------------------------------------------------
    // 4. Le montant d'une opération : jamais nul, jamais une lettre
    // -----------------------------------------------------------------------

    void un_montant_nul_est_refuse_dans_le_dialogue()
    {
        QVERIFY(m_comptes->creer(QStringLiteral("Courant"), 10000).est_succes());
        const int compte_id = m_comptes->lister().first().id;

        DialogueTransaction dialogue(m_transactions, m_comptes, m_categories, Transaction());
        QVERIFY(!dialogue.isVisible() || true);   // le dialogue n'est pas montré : on teste accept()
        champ(&dialogue, QStringLiteral("champ_montant"))->setText(QStringLiteral("0"));
        dialogue.accept();

        // La fenêtre reste ouverte et le message est sous le champ du montant.
        QLabel *message = nullptr;
        for (QLabel *candidate : dialogue.findChildren<QLabel *>(QStringLiteral("erreurChamp"))) {
            if (candidate->text().contains(QStringLiteral("strictement positif"))) {
                message = candidate;
            }
        }
        QVERIFY(message != nullptr);
        // Aucune opération n'a été écrite.
        QCOMPARE(m_transactions->rechercher(FiltreTransactions()).size(), 0);
        Q_UNUSED(compte_id)
    }

    void une_lettre_ne_peut_pas_devenir_un_montant()
    {
        QVERIFY(m_comptes->creer(QStringLiteral("Courant"), 10000).est_succes());
        DialogueTransaction dialogue(m_transactions, m_comptes, m_categories, Transaction());
        auto *montant = champ(&dialogue, QStringLiteral("champ_montant"));
        dialogue.show();
        QTest::qWaitForWindowExposed(&dialogue);

        QTest::keyClicks(montant, QStringLiteral("50O0"));   // la lettre O, pas le zéro
        QCOMPARE(montant->text(), QStringLiteral("500"));
        QVERIFY(montant->validator() != nullptr);
    }

    // -----------------------------------------------------------------------
    // 5. Dépense / Revenu : un choix qui se voit
    // -----------------------------------------------------------------------

    void le_type_est_habille_comme_un_choix()
    {
        DialogueTransaction dialogue(m_transactions, m_comptes, m_categories, Transaction());
        auto *depense = dialogue.findChild<QRadioButton *>(QStringLiteral("case_depense"));
        auto *revenu = dialogue.findChild<QRadioButton *>(QStringLiteral("case_revenu"));
        QVERIFY(depense != nullptr);
        QVERIFY(revenu != nullptr);

        // La variante qui porte le dessin (fond d'accent quand le choix est fait).
        QCOMPARE(depense->property("variante").toString(), QStringLiteral("typeOperation"));
        QCOMPARE(revenu->property("variante").toString(), QStringLiteral("typeOperation"));
        // Deux pastilles de la taille d'un bouton, pas deux lignes de texte.
        QVERIFY(depense->minimumHeight() >= 30);
        QVERIFY(revenu->minimumHeight() >= 30);
        QVERIFY(!depense->icon().isNull());
        QVERIFY(!revenu->icon().isNull());
        // Le choix par défaut n'a pas bougé : dépense.
        QVERIFY(depense->isChecked());
        QVERIFY(!revenu->isChecked());
    }

    // -----------------------------------------------------------------------
    // 6. Le focus n'allume plus la section
    // -----------------------------------------------------------------------

    void la_feuille_n_allume_plus_la_bordure_d_une_section()
    {
        const QString feuille = Theme::feuille_de_style();

        // Le tableau : la bordure du focus est celle du repos (aucun accent).
        QVERIFY(!feuille.contains(QStringLiteral("QTableView:focus { border: @focus-anneau")));
        // Les listes en général, et la variante « listeCartes » de la page Comptes.
        QVERIFY(!feuille.contains(QStringLiteral("QListWidget:focus { border: @focus-anneau")));
        const int debut = feuille.indexOf(QStringLiteral("QListWidget[variante=\"listeCartes\"]:focus"));
        QVERIFY(debut >= 0);
        const QString regle = feuille.mid(debut, 96);
        QVERIFY2(!regle.contains(QStringLiteral("@focus-anneau")), qPrintable(regle));

        // En revanche, la ligne sélectionnée, elle, garde son fond : c'est elle qui porte
        // l'information de sélection.
        QVERIFY(feuille.contains(
            QStringLiteral("QListWidget[variante=\"listeCartes\"]::item:selected")));
        QVERIFY(feuille.contains(QStringLiteral("QTableView::item:selected")));
    }

    void le_style_du_type_existe_dans_la_feuille()
    {
        const QString feuille = Theme::feuille_de_style();
        QVERIFY(feuille.contains(QStringLiteral("QRadioButton[variante=\"typeOperation\"]")));
        QVERIFY(feuille.contains(
            QStringLiteral("QRadioButton[variante=\"typeOperation\"]:checked")));
    }
};

QTEST_MAIN(TestSaisieMontants)
#include "test_saisie_montants.moc"
