// ----------------------------------------------------------------------------
// mesure_tableau_de_bord.cpp
// Rôle    : le temps de rafraîchissement du tableau de bord sur 5 000 transactions, façon M6-6.
// Module  : BO-8 (S9b)   Exigence : la fiche BO-8 impose « < 200 ms sur 5 000 transactions ».
// Auteur  : Stane        Date : 07/12/2026
//
// Ce que ce harnais mesure, et comment : il ouvre une base NEUVE dans un fichier temporaire,
// y écrit 5 000 dépenses réparties sur 6 mois et 4 catégories, monte les services réels —
// jamais des doublures — puis chronomètre :
//   1. le premier rafraîchissement de la page (ouverture de l'écran) ;
//   2. dix rafraîchissements de suite (une opération ajoutée, un budget modifié) ;
//   3. séparément, les trois agrégats, pour savoir lequel coûte le plus si le seuil est franchi.
//
// Il se compile à part (mesure_tableau_de_bord.pro) et n'entre pas dans le projet de
// l'application : le produit reste à 0 erreur / 0 avertissement.
// ----------------------------------------------------------------------------
#include <QApplication>
#include <QDate>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QTextStream>
#include <QSqlQuery>

#include "core/donnees/depot_budget.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_parametre.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/modele/transaction.h"
#include "core/services/service_budget.h"
#include "core/services/service_parametres.h"
#include "ui/pages/page_tableau_de_bord.h"

namespace
{
// 5 000 transactions : le nombre de la fiche. Toutes des dépenses, réparties sur les 4
// premières catégories pour qu'aucune ne soit vide (une catégorie vide n'exerce rien).
const int NOMBRE_TRANSACTIONS = 5000;

QTextStream &out()
{
    static QTextStream flux(stdout);
    return flux;
}

double millisecondes(const QElapsedTimer &chrono)
{
    return static_cast<double>(chrono.nsecsElapsed()) / 1000000.0;
}
} // namespace

int main(int argc, char **argv)
{
    QApplication application(argc, argv);

    const QString chemin = QDir::tempPath() + QStringLiteral("/mesure_tableau_de_bord.db");
    QFile::remove(chemin);

    GestionnaireBase base;
    if (!base.ouvrir(chemin).est_succes())
    {
        out() << "ECHEC : la base de mesure n'a pas pu etre ouverte (" << chemin << ")\n";
        return 1;
    }

    DepotCompte depot_comptes(&base);
    DepotCategorie depot_categories(&base);
    DepotTransaction depot_transactions(&base);
    DepotBudget depot_budgets(&base);
    DepotParametre depot_parametres(&base);
    ServiceParametres parametres(&depot_parametres);
    ServiceBudget budgets(&depot_budgets, &depot_transactions, &parametres, &base,
                          &depot_categories);

    // --- le jeu : 1 compte, 5 000 depenses, 4 budgets ----------------------------
    QSqlQuery requete(base.base());
    requete.exec(QStringLiteral("INSERT INTO comptes (nom, ordre) VALUES ('Mesure', 1)"));
    const int compte = requete.lastInsertId().toInt();
    requete.finish();

    const QList<Categorie> categories = depot_categories.lister();
    const int nombre_categories = qMin(4, categories.size());

    QElapsedTimer chrono;
    chrono.start();
    base.base().transaction();
    for (int i = 0; i < NOMBRE_TRANSACTIONS; ++i)
    {
        Transaction t;
        t.compte_id = compte;
        t.categorie_id = categories.at(i % nombre_categories).id;
        t.type = TypeTransaction::depense;
        t.montant = 100 + (i % 900);                     // 1,00 a 9,99
        t.date_operation = QDate(2026, 7, 1).addDays(i % 150); // 5 mois de dates
        t.description = QStringLiteral("Operation %1").arg(i);
        depot_transactions.inserer(t);
    }
    base.base().commit();
    const double ecriture = millisecondes(chrono);

    for (int i = 0; i < nombre_categories; ++i)
    {
        budgets.creer(QStringLiteral("Budget %1").arg(i + 1), 20000,
                      QList<int>() << categories.at(i).id);
    }

    // --- 1. l'ouverture de l'ecran ---------------------------------------------
    chrono.restart();
    PageTableauDeBord page(&budgets);
    page.resize(1100, 460);
    page.show();
    QApplication::processEvents();
    const double ouverture = millisecondes(chrono);

    // --- 2. dix rafraichissements ----------------------------------------------
    double total_rafraichissements = 0.0;
    double pire = 0.0;
    for (int i = 0; i < 10; ++i)
    {
        chrono.restart();
        page.rafraichir();
        QApplication::processEvents();
        const double duree = millisecondes(chrono);
        total_rafraichissements += duree;
        pire = qMax(pire, duree);
    }
    const double moyenne = total_rafraichissements / 10.0;

    // --- 3. les trois agregats, pris a part ------------------------------------
    const QDate reference = QDate(2026, 9, 15);
    chrono.restart();
    const qint64 total = budgets.total_depenses(reference);
    const double temps_total = millisecondes(chrono);
    chrono.restart();
    const qint64 reste = budgets.reste_a_depenser(reference);
    const double temps_reste = millisecondes(chrono);
    chrono.restart();
    const ServiceBudget::CategorieConsommee categorie =
        budgets.categorie_la_plus_consommee(reference);
    const double temps_categorie = millisecondes(chrono);

    out() << "MESURE DU TABLEAU DE BORD (BO-8, S9b)  -  5 000 transactions\n";
    out() << "Base    : " << chemin << "\n";
    out() << "Jeu     : " << NOMBRE_TRANSACTIONS << " depenses, " << nombre_categories
          << " categories, 4 budgets (ecriture : " << QString::number(ecriture, 'f', 0) << " ms)\n\n";
    out() << "Ouverture de l'ecran (page + premier rafraichissement) : "
          << QString::number(ouverture, 'f', 1) << " ms\n";
    out() << "Rafraichissement moyen sur 10 passages : " << QString::number(moyenne, 'f', 1)
          << " ms  (pire : " << QString::number(pire, 'f', 1) << " ms)\n\n";
    out() << "Detail des trois agregats sur la periode du 15/09/2026 :\n";
    out() << "  total depenses            : " << total << " centimes  ->  "
          << QString::number(temps_total, 'f', 2) << " ms\n";
    out() << "  reste a depenser          : " << reste << " centimes  ->  "
          << QString::number(temps_reste, 'f', 2) << " ms\n";
    out() << "  categorie la plus consommee : " << categorie.nom << " (" << categorie.montant
          << " centimes)  ->  " << QString::number(temps_categorie, 'f', 2) << " ms\n\n";

    const bool conforme = (ouverture < 200.0) && (moyenne < 200.0);
    out() << "Seuil de la fiche : 200 ms. Ouverture " << QString::number(ouverture, 'f', 1)
          << " ms, rafraichissement moyen " << QString::number(moyenne, 'f', 1) << " ms -> "
          << (conforme ? "CONFORME" : "HORS SEUIL") << "\n";
    out().flush();

    base.fermer();
    QFile::remove(chemin);
    return conforme ? 0 : 2;
}
