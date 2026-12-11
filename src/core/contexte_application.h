// ---------------------------------------------------------------------------
// contexte_application.h
// Rôle : porter les objets que l'application assemble UNE SEULE FOIS au
//        démarrage — la base, ses dépôts, ses services — avec le chemin de cette
//        base. Personne d'autre ne les construit : ni une fenêtre, ni une page.
//
// Remarque : c'est une structure de transport, pas une classe métier. Elle ne possède
// ni constructeur, ni destructeur, ni allocation, ni fichier d'implémentation. main()
// crée les objets référencés; la structure ne fait que transporter leurs adresses.
//            Conséquence vérifiée (tests/test_contexte_application.cpp) :
//            copier la structure ne détruit rien. C'est ce qui permet de la
//            faire circuler vers l'interface sans lui donner la moindre
//            propriété sur les données.
// ---------------------------------------------------------------------------
#ifndef CONTEXTE_APPLICATION_H
#define CONTEXTE_APPLICATION_H

#include <QString>

// Tous reçus par pointeur : les en-têtes des services et des dépôts n'ont pas
// besoin d'être inclus ici, et ce fichier reste peu coûteux à compiler.
class GestionnaireBase;
class DepotCompte;
class DepotCategorie;
class DepotTransaction;
class DepotBudget;
class DepotParametre;
class DepotEtiquette;
class DepotObjectifEpargne;
class DepotRecurrence;
class ServiceCompte;
class ServiceCategorie;
class ServiceTransaction;
class ServiceBudget;
class ServiceDonnees;
class ServiceRestauration;
class ServiceParametres;
class ServiceEtiquette;
class ServiceDemo;
class ServiceEpargne;
class ServiceRecurrence;
class ServiceRapport;

// Ce que l'application assemble une seule fois. Elle ne fait rien d'autre : pas de
// méthode, pas de règle metier, pas de vérification. Le jour où elle en aurait, ce
// serait une classe — et ce n'est pas ce que demande la règle de l’interface.
struct ContexteApplication
{
    // Le chemin réellement ouvert (":memory:" dans les tests). Gardé ici pour que
    // l'interface puisse dire à l'utilisateur où sont ses données sans
    // interroger la base une seconde fois.
    QString chemin_base;

    // La connexion unique. C'est elle qui décide si l'application peut
    // travailler : base == nullptr ou base non ouverte => rien n'est construit.
    GestionnaireBase *base = nullptr;

    // État de la base recopié au démarrage. L'interface peut ainsi expliquer si la
    // connexion est ouverte et afficher la version du schéma, sans inclure
    // gestionnaire_base.h ni dépendre directement de son implémentation.
    bool est_base_ouverte = false;
    QString message_ouverture; // vide quand la base s'est ouverte
    int version_schema = 0;

    // Les dépôts : ils portent la durée de vie des services et ne s'adressent
    // jamais à l'interface. L'interface lit les services, pas ce bloc.
    DepotCompte *depot_comptes = nullptr;
    DepotTransaction *depot_transactions = nullptr;
    DepotCategorie *depot_categories = nullptr;
    DepotBudget *depot_budgets = nullptr;
    DepotParametre *depot_parametres = nullptr;
    // Les étiquettes libres sont stockées dans la version 4 du schéma.
    DepotEtiquette *depot_etiquettes = nullptr;
    DepotObjectifEpargne *depot_objectifs_epargne = nullptr;
    DepotRecurrence *depot_recurrences = nullptr;

    // Les six services : la seule chose que l'interface a le droit d'utiliser.
    ServiceCompte *comptes = nullptr;
    ServiceCategorie *categories = nullptr;
    ServiceTransaction *transactions = nullptr;
    ServiceBudget *budgets = nullptr;
    ServiceDonnees *donnees = nullptr;
    ServiceRestauration *restauration = nullptr;
    ServiceParametres *parametres = nullptr;
    // Service dédié à la gestion des étiquettes.
    ServiceEtiquette *etiquettes = nullptr;
    ServiceDemo *demo = nullptr;
    ServiceEpargne *epargne = nullptr;
    ServiceRecurrence *recurrences = nullptr;
    ServiceRapport *rapport = nullptr;
};

#endif // CONTEXTE_APPLICATION_H
