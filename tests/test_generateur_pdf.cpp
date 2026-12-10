#include <QtTest>
#include <QFile>
#include <QTemporaryDir>
#include "ui/dialogues/generateur_pdf.h"
#include "registre_tests.h"

class TestGenerateurPdf : public QObject
{
    Q_OBJECT
private:
    static DonneesRapport rapport_exemple()
    {
        DonneesRapport r;
        r.periode = PeriodeBudgetaire::contenant(QDate(2026, 11, 1), 1);
        r.courant.debut = r.periode.debut();
        r.courant.fin = r.periode.fin();
        r.courant.revenus = 450000;
        r.courant.depenses = 320000;
        r.courant.nombre_operations = 28;
        r.budget_restant = 80000;
        CategorieRapport alimentation;
        alimentation.id = 1;
        alimentation.nom = QStringLiteral("Alimentation");
        alimentation.couleur = QStringLiteral("#4385f5");
        alimentation.montant = 120000;
        r.categories.append(alimentation);
        CategorieRapport logement;
        logement.id = 2;
        logement.nom = QStringLiteral("Logement");
        logement.couleur = QStringLiteral("#20a57a");
        logement.montant = 200000;
        r.categories.append(logement);
        BudgetRapport budget;
        budget.id = 1;
        budget.nom = QStringLiteral("Dépenses fixes");
        budget.plafond = 300000;
        budget.consomme = 200000;
        budget.pourcentage = 67;
        r.budgets.append(budget);
        return r;
    }

private slots:
    void genere_un_document_reel_non_vide()
    {
        QTemporaryDir dossier;
        QVERIFY(dossier.isValid());
        const QString chemin = dossier.filePath(QStringLiteral("rapport_CashFlood_2026-11.%1")
                                                 .arg(GenerateurPdf::extension()));
        QImage graphique(QSize(1200, 600), QImage::Format_ARGB32_Premultiplied);
        graphique.fill(QColor(QStringLiteral("#e7edf5")));
        DonneesRapport rapport = rapport_exemple();
        for (int i = 0; i < 4; ++i) {
            CategorieRapport categorie;
            categorie.id = i + 3;
            categorie.nom = QString(50, QLatin1Char('C'));
            categorie.couleur = QStringLiteral("#718096");
            categorie.montant = 10000;
            rapport.categories.append(categorie);
            BudgetRapport budget;
            budget.id = i + 2;
            budget.nom = QString(50, QLatin1Char('B'));
            budget.plafond = 100000;
            budget.consomme = 25000;
            budget.pourcentage = 25;
            rapport.budgets.append(budget);
        }
        QString erreur;
        QVERIFY2(GenerateurPdf::generer(rapport, graphique, chemin, &erreur),
                 qPrintable(erreur));
        QFile f(chemin);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QVERIFY(f.size() > 1000);
        const QByteArray contenu = f.readAll();
        if (GenerateurPdf::disponible())
            QVERIFY(contenu.startsWith("%PDF-"));
        else
            QVERIFY(contenu.startsWith("<!doctype html>"));
    }

    void refuse_un_chemin_vide_et_ne_cree_pas_de_fichier()
    {
        QString erreur;
        QVERIFY(!GenerateurPdf::generer(rapport_exemple(), QImage(), QString(), &erreur));
        QVERIFY(!erreur.isEmpty());
    }

    void genere_un_document_valide_sans_image()
    {
        QTemporaryDir dossier;
        QVERIFY(dossier.isValid());
        DonneesRapport r = rapport_exemple();
        r.courant = ServiceBudget::TotauxPeriode();
        r.courant.debut = r.periode.debut();
        r.courant.fin = r.periode.fin();
        const QString chemin = dossier.filePath(QStringLiteral("vide.%1").arg(GenerateurPdf::extension()));
        QString erreur;
        QVERIFY2(GenerateurPdf::generer(r, QImage(), chemin, &erreur), qPrintable(erreur));
        QFile f(chemin);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QVERIFY(f.size() > 1000);
        if (GenerateurPdf::disponible()) QVERIFY(f.readAll().startsWith("%PDF-"));
    }
};

DECLARER_TEST(TestGenerateurPdf)
#include "test_generateur_pdf.moc"
