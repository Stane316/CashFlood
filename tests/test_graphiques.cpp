// ----------------------------------------------------------------------------
// test_graphiques.cpp
// Rôle    : l'interface unique des graphiques (BO-1, S11a) se comporte-t-elle comme
//           la configuration l'exige ? C'est le test qui protege le risque R-2 :
//           sans Qt Charts, le produit doit demarrer et le dire.
// Module  : BO-1 (graphiques sous garde)   Auteur : Stane   Date : 08/12/2026
//
// Ce fichier vit dans tests_ui.pro : il cree des widgets, donc il n'a rien a faire
// dans tests.pro (QT -= gui).
// ----------------------------------------------------------------------------
#include <QtTest>

#include <QLabel>
#include <QWidget>

#include "ui/graphiques/graphiques.h"
#include "registre_tests.h"

class TestGraphiques : public QObject
{
    Q_OBJECT

private slots:
    // Les deux configurations sont compilees avec le MEME fichier de test : ce qui
    // change est le drapeau, pas le test. C'est voulu — un test qui ne compilerait
    // que dans une configuration ne prouverait rien de l'autre.
    void les_deux_reponses_sont_coherentes()
    {
        QWidget *vue = Graphiques::creer_vue(nullptr, nullptr);
        const bool annonce = Graphiques::disponibles();
        if (annonce) {
            QVERIFY(vue != nullptr);
        } else {
            QVERIFY(vue == nullptr);
        }
        delete vue;
    }

    void le_message_de_repli_existe_quand_il_sert()
    {
        if (Graphiques::disponibles()) {
            // Avec le module, la ligne de repli n'est jamais affichee : elle n'a pas de
            // texte, et c'est normal (aucune page ne l'appelle).
            QVERIFY(Graphiques::message_indisponible().isEmpty());
        } else {
            // Sans le module, la page affiche cette phrase : vide, elle laisserait
            // l'utilisateur devant une zone blanche sans explication.
            const QString message = Graphiques::message_indisponible();
            QVERIFY(!message.isEmpty());
            QVERIFY(message.contains(QStringLiteral("Charts")));
        }
    }

    void la_vue_porte_le_nom_attendu_quand_elle_existe()
    {
        QWidget *vue = Graphiques::creer_vue(nullptr, nullptr);
        if (!Graphiques::disponibles()) {
            QVERIFY(vue == nullptr);
            return;
        }
        QVERIFY(vue != nullptr);
        // Le nom d'objet est ce que la recette cherche : il ne doit pas changer sans
        // que le scenario de recette change aussi.
        QCOMPARE(vue->objectName(), QStringLiteral("vue_graphiques"));
        delete vue;
    }

    void la_vue_supporte_un_service_absent()
    {
        // Une fenetre construite sans base confie un service nul : la vue doit afficher
        // un etat, jamais planter (meme regle que les pages de S9b).
        QWidget *vue = Graphiques::creer_vue(nullptr, nullptr);
        if (vue == nullptr) {
            QSKIP("Qt Charts absent : la vue n'existe pas dans cette configuration.");
        }
        QLabel *etat = vue->findChild<QLabel *>(QStringLiteral("etat_graphiques"));
        QVERIFY(etat != nullptr);
        QVERIFY(!etat->text().isEmpty());
        delete vue;
    }
    // --- S11b : les deux series sont bien la, et le rafraichissement est sans danger ---

    void les_deux_graphiques_sont_dans_la_vue()
    {
        QWidget *vue = Graphiques::creer_vue(nullptr, nullptr);
        if (vue == nullptr) {
            QSKIP("Qt Charts absent : la vue n'existe pas dans cette configuration.");
        }
        // Les deux noms d'objet sont ceux que la recette cherche : le camembert des
        // depenses par categorie, et les barres des revenus et depenses par mois.
        QVERIFY(vue->findChild<QWidget *>(QStringLiteral("graphique_categories")) != nullptr);
        QVERIFY(vue->findChild<QWidget *>(QStringLiteral("graphique_mois")) != nullptr);
        delete vue;
    }

    void rafraichir_une_vue_absente_ne_fait_rien()
    {
        // La page appelle Graphiques::rafraichir() a chaque rafraichissement, sans savoir
        // si le module est la : une vue nulle doit etre sans effet, pas un plantage.
        Graphiques::rafraichir(nullptr);
        QVERIFY(true);
    }
};

DECLARER_TEST(TestGraphiques)
#include "test_graphiques.moc"
