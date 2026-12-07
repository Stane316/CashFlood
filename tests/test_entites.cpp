// ----------------------------------------------------------------------------
// test_entites.cpp
// Rôle    : les valeurs par defaut des entites du modele doivent etre saines, sinon un champ oublie
//           est aleatoire.
// Module  : M1 (modele)
// Auteur  : Stane            Date : 30/11/2026
// ----------------------------------------------------------------------------
#include <QtTest>
#include "core/modele/budget.h"
#include "core/modele/categorie.h"
#include "core/modele/compte.h"
#include "core/modele/transaction.h"
#include "registre_tests.h"

// Une entite neuve doit avoir des valeurs par defaut SAINES : sans cela, un champ oublie
// contiendrait une valeur aleatoire et le bug serait different a chaque lancement.
class TestEntites : public QObject
{
    Q_OBJECT

private slots:
    void compte_neuf_a_ses_valeurs_par_defaut()
    {
        const Compte compte;
        QCOMPARE(compte.id, 0);
        QVERIFY(compte.nom.isEmpty());
        QCOMPARE(compte.solde_initial, qint64(0));
        QCOMPARE(compte.ordre, 0);
    }

    void categorie_neuve_a_ses_valeurs_par_defaut()
    {
        const Categorie categorie;
        QCOMPARE(categorie.id, 0);
        QVERIFY(categorie.nom.isEmpty());
        QVERIFY(!categorie.est_systeme);
        QVERIFY(categorie.couleur.isEmpty());
    }

    void transaction_neuve_a_ses_valeurs_par_defaut()
    {
        const Transaction transaction;
        QCOMPARE(transaction.id, 0);
        QCOMPARE(transaction.compte_id, 0);
        QCOMPARE(transaction.categorie_id, 0);
        QVERIFY(transaction.type == TypeTransaction::depense);
        QCOMPARE(transaction.montant, qint64(0));
        QVERIFY(!transaction.date_operation.isValid());
        QVERIFY(transaction.description.isEmpty());
    }

    void budget_neuf_a_ses_valeurs_par_defaut()
    {
        const Budget budget;
        QCOMPARE(budget.id, 0);
        QVERIFY(budget.nom.isEmpty());
        QCOMPARE(budget.plafond, qint64(0));
        QVERIFY(budget.categories_ids.isEmpty());
    }
};

DECLARER_TEST(TestEntites)
#include "test_entites.moc"
