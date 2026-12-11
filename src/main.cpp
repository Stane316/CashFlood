// ----------------------------------------------------------------------------
// main.cpp
// Role : la racine de composition de l'application (sous-sprint S2b) : elle ouvre la
//        base, construit les cinq depots et les six services, remplit le contexte, puis
//        passe ce contexte a la fenetre. Personne d'autre ne construit rien.
// Module : assemblage (M8)   Auteur : Stane   Date : 06/12/2026
// Remarque : c'est le SEUL fichier qui ouvre la base de donnees. FenetrePrincipale ne
//            connait plus ni depot ni GestionnaireBase : elle recoit des adresses deja
//            pretes et n'en sait pas plus (RT-13, COUCHE-02).
// ----------------------------------------------------------------------------
#include <QApplication>
#include <QIcon>
#include <QStyleFactory>
#include <QCoreApplication>
#include <QDir>
#include <QStandardPaths>
#include <QTimer>

#include "core/contexte_application.h"
#include "core/donnees/depot_budget.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_etiquette.h"
#include "core/donnees/depot_objectif_epargne.h"
#include "core/donnees/depot_recurrence.h"
#include "core/donnees/depot_parametre.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/modele/resultat.h"
#include "core/services/service_budget.h"
#include "core/services/service_categorie.h"
#include "core/services/service_compte.h"
#include "core/services/service_donnees.h"
#include "core/services/service_restauration.h"
#include "core/services/service_rapport.h"
#include "core/services/service_demo.h"
#include "core/services/service_etiquette.h"
#include "core/services/service_epargne.h"
#include "core/services/service_recurrence.h"
#include "core/services/service_parametres.h"
#include "core/services/service_transaction.h"
#include "ui/fenetre_principale.h"
#include "ui/widgets/detecteur_theme_systeme.h"
#include "ui/theme.h"

namespace
{
// Dossier de donnees de l'utilisateur, cree au besoin. C'est le seul chemin que
// l'application invente : il vient de QStandardPaths, donc il est correct sur Windows,
// Linux et macOS sans une seule ligne specifique a un systeme. Deplace ici depuis
// fenetre_principale.cpp au sous-sprint S2b : la fenetre n'ouvre plus la base.
QString chemin_par_defaut()
{
    QString dossier = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dossier.isEmpty())
    {
        dossier = QDir::homePath() + QStringLiteral("/.cashflood");
    }
    QDir().mkpath(dossier);
    return dossier + QStringLiteral("/cashflood.db");
}
}

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    application.setWindowIcon(QIcon(QStringLiteral(":/identite/cashflood.png")));

    // Ces deux noms doivent etre fixes AVANT toute ouverture de base : Qt s'en sert pour
    // choisir le dossier de donnees (QStandardPaths). Sans eux, ce dossier porte le nom
    // de l'executable, qui change d'une machine a l'autre.
    QCoreApplication::setOrganizationName(QStringLiteral("IFRI-G16"));
    QCoreApplication::setApplicationName(QStringLiteral("Cashflood"));

    // Le style de base est FUSION, pas le style natif de la plateforme. Sans cela, Qt
    // prend « windowsvista » sous Windows 11 et « Fusion » sous Linux : les fleches des
    // listes, les cases a cocher et les barres de defilement ne se ressemblent plus d'une
    // machine a l'autre, et le style natif ignore une partie de la QPalette (genant en
    // sombre). Fusion est compile dans Qt : il n'y a rien a installer.
    application.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    // Une seule feuille de style et une seule palette pour toute l'application
    // (src/ui/theme.cpp et palette.cpp) : aucune fenetre ne definit de couleur elle-meme.
    // `appliquer` pose aussi la police du produit — c'est le correctif de « la police
    // change selon l'endroit » : sans elle, les QFont() crees par le code (graphiques,
    // modeles, QPainter) gardaient la police systeme.
    Theme::appliquer(Theme::Mode::Clair);

    // ------------------------------------------------------------------------
    // La composition (S2b). Trois etages, toujours dans cet ordre : la connexion,
    // les depots, les services. Chaque objet recoit ceux de l'etage precedent par
    // pointeur (injection, RT-13) et ne les possede pas : leur duree de vie est
    // celle de main(), donc plus longue que celle de la fenetre.
    // ------------------------------------------------------------------------

    // 1. La connexion unique.
    const QString chemin_base = chemin_par_defaut();
    GestionnaireBase base;
    const Resultat ouverture = base.ouvrir(chemin_base);

    // 2. Les cinq depots : ils portent la duree de vie des services et ne sortent pas d'ici.
    DepotCompte depot_comptes(&base);
    DepotTransaction depot_transactions(&base);
    DepotCategorie depot_categories(&base);
    DepotBudget depot_budgets(&base);
    DepotParametre depot_parametres(&base);
    // Sprint 08 (BO-3) : le depot des etiquettes (schema v4).
    DepotEtiquette depot_etiquettes(&base);
    DepotObjectifEpargne depot_objectifs_epargne(&base);
    DepotRecurrence depot_recurrences(&base);

    // 3. Les six services : tout ce que l'interface a le droit d'appeler.
    ServiceCompte service_comptes(&depot_comptes, &depot_transactions, &base);
    ServiceCategorie service_categories(&depot_categories, &depot_transactions, &base);
    ServiceTransaction service_transactions(&depot_transactions, &depot_comptes, &depot_categories,
                                            nullptr, &base);
    ServiceRecurrence service_recurrences(&depot_recurrences, &depot_transactions,
                                         &service_transactions, &base);
    service_categories.definir_depot_recurrence(&depot_recurrences);
    ServiceParametres service_parametres(&depot_parametres);
    ServiceEtiquette service_etiquettes(&depot_etiquettes, &base);

    // BO-4 (10/12) : le mode d'affichage enregistre (0 clair, 1 sombre). Il se lit APRES la
    // construction du service des reglages — il faut la base — et AVANT la fenetre : aucun
    // widget n'existe encore, donc il n'y a rien a redessiner. `appliquer` a deja ete appele
    // plus haut avec `Clair` : il posait la police et la feuille, ce second appel ne fait que
    // changer de jeu de couleurs.
    // Sprint 05 (10/12) : le mode applique au demarrage ne vient plus seulement de
    // mode_affichage() (0 ou 1), mais de la PREFERENCE d'apparence, qui peut valoir
    // « suivre le systeme ». Dans ce cas, la fenetre relira le systeme toutes les deux
    // secondes et suivra ses changements (DetecteurThemeSysteme) ; ici, on ne fait que
    // poser le bon mode pour la premiere image.
    {
        bool sombre = false;
        switch (service_parametres.preference_theme()) {
        case ServiceParametres::PreferenceTheme::Sombre:
            sombre = true;
            break;
        case ServiceParametres::PreferenceTheme::Systeme: {
            // Aucune fenetre n'existe encore : le detecteur est un simple objet Qt, il peut
            // vivre le temps de cette lecture.
            DetecteurThemeSysteme detecteur;
            sombre = detecteur.sombre();
            break;
        }
        case ServiceParametres::PreferenceTheme::Clair:
        default:
            sombre = false;
            break;
        }
        Theme::appliquer(sombre ? Theme::Mode::Sombre : Theme::Mode::Clair);
    }
    // S9a : le depot des categories est fourni pour que le tableau de bord puisse NOMMER la
    // categorie la plus consommee.
    ServiceBudget service_budgets(&depot_budgets, &depot_transactions, &service_parametres, &base,
                                  &depot_categories);
    ServiceEpargne service_epargne(&depot_objectifs_epargne, &base);
    ServiceRapport service_rapport(&service_budgets);
    ServiceDonnees service_donnees(&base, &depot_comptes, &depot_transactions, &depot_budgets,
                                   &depot_categories);
    service_donnees.definir_depot_objectifs(&depot_objectifs_epargne);
    service_donnees.definir_depot_recurrences(&depot_recurrences);
    ServiceRestauration service_restauration(&base, &service_donnees, &service_transactions,
                                              &service_budgets);

    ServiceDemo service_demo(&base, &service_comptes, &service_categories,
                             &service_transactions, &service_budgets, &service_etiquettes,
                             &service_parametres, &service_epargne, &service_recurrences);

    // 4. Le contexte : des adresses et l'etat de la base, rien de plus. Il ne possede
    //    rien : le detruire ne detruit aucun des objets ci-dessus.
    ContexteApplication contexte;
    contexte.chemin_base = chemin_base;
    contexte.base = &base;
    contexte.est_base_ouverte = ouverture.est_succes();
    contexte.message_ouverture = ouverture.est_succes() ? QString() : ouverture.message();
    contexte.version_schema = contexte.est_base_ouverte ? base.version_schema() : 0;
    contexte.depot_comptes = &depot_comptes;
    contexte.depot_transactions = &depot_transactions;
    contexte.depot_categories = &depot_categories;
    contexte.depot_budgets = &depot_budgets;
    contexte.depot_parametres = &depot_parametres;
    contexte.depot_etiquettes = &depot_etiquettes;
    contexte.depot_objectifs_epargne = &depot_objectifs_epargne;
    contexte.depot_recurrences = &depot_recurrences;
    contexte.comptes = &service_comptes;
    contexte.categories = &service_categories;
    contexte.transactions = &service_transactions;
    contexte.budgets = &service_budgets;
    contexte.donnees = &service_donnees;
    contexte.restauration = &service_restauration;
    contexte.parametres = &service_parametres;
    contexte.etiquettes = &service_etiquettes;
    contexte.demo = &service_demo;
    contexte.epargne = &service_epargne;
    contexte.recurrences = &service_recurrences;
    contexte.rapport = &service_rapport;

    FenetrePrincipale fenetre(contexte);
    // L’état initial est choisi avant le premier affichage de la fenêtre.
    fenetre.demarrer_accueil();
    fenetre.show();

    return application.exec();
}
