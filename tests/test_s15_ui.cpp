#include <QtTest>
#include <QComboBox>
#include <QLineEdit>
#include <QSpinBox>
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/services/service_compte.h"
#include "core/services/service_categorie.h"
#include "ui/dialogues/dialogue_recurrence.h"
#include "registre_tests.h"

class TestS15Ui : public QObject
{
    Q_OBJECT
private slots:
    void dialogue_code_only_expose_les_champs_et_bascule_la_periode()
    {
        GestionnaireBase base; QVERIFY(base.ouvrir(QStringLiteral(":memory:")).est_succes());
        DepotCompte dc(&base); DepotCategorie dcat(&base); DepotTransaction dt(&base);
        ServiceCompte comptes(&dc,&dt,&base); ServiceCategorie categories(&dcat,&dt,&base);
        Compte compte; compte.nom=QStringLiteral("Courant"); QVERIFY(dc.inserer(compte)>0);
        DialogueRecurrence dialogue(&comptes,&categories);
        QVERIFY(dialogue.findChild<QLineEdit *>(QStringLiteral("nom_recurrence"))!=nullptr);
        QVERIFY(dialogue.findChild<QLineEdit *>(QStringLiteral("montant_recurrence"))!=nullptr);
        QComboBox *periode=dialogue.findChild<QComboBox *>(QStringLiteral("periode_recurrence")); QVERIFY(periode!=nullptr);
        QSpinBox *jour_mois=dialogue.findChild<QSpinBox *>(QStringLiteral("jour_mois_recurrence")); QVERIFY(jour_mois!=nullptr);
        QComboBox *jour_semaine=dialogue.findChild<QComboBox *>(QStringLiteral("jour_semaine_recurrence")); QVERIFY(jour_semaine!=nullptr);
        QCOMPARE(jour_mois->isHidden(),false); QCOMPARE(jour_semaine->isHidden(),true);
        periode->setCurrentIndex(1); QCOMPARE(jour_mois->isHidden(),true); QCOMPARE(jour_semaine->isHidden(),false);
    }
};
DECLARER_TEST(TestS15Ui)
#include "test_s15_ui.moc"
