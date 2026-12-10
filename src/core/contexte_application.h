// ---------------------------------------------------------------------------
// contexte_application.h
// Rôle : porter les objets que l'application assemble UNE SEULE FOIS au
//        démarrage — la base, ses dépôts, ses services — avec le chemin de cette
//        base. Personne d'autre ne les construit : ni une fenêtre, ni une page.
// Module : M8 (assemblage)   Exigences : RT-13 (une seule connexion, injection)
// Auteur : Stane             Date : 06/12/2026
// Remarque : c'est une STRUCTURE, pas une classe (fiche M8 §2.1, erratum du
//            Dossier 02). Elle ne possède RIEN : aucun constructeur, aucun
//            destructeur, aucun delete, aucune allocation, aucun fichier .cpp.
//            Les objets qu'elle désigne sont créés par main() et lui survivent ;
//            la structure ne fait que transporter leurs adresses.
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
// serait une classe — et ce n'est pas ce que demande la fiche M8.
struct ContexteApplication
{
    // Le chemin réellement ouvert (":memory:" dans les tests). Gardé ici pour que
    // l'interface puisse dire à l'utilisateur où sont ses données sans
    // interroger la base une seconde fois.
    QString chemin_base;

    // La connexion unique (RT-13). C'est elle qui décide si l'application peut
    // travailler : base == nullptr ou base non ouverte => rien n'est construit.
    GestionnaireBase *base = nullptr;

    // Ce que la base a répondu à l'ouverture, recopié ici au démarrage (sous-sprint
    // S2b). Ces trois valeurs existent pour une seule raison : que l'interface puisse
    // dire l'état de sa base — « ouverte, schéma v3 », ou « pas ouverte, voilà
    // pourquoi » — SANS inclure gestionnaire_base.h, donc sans jamais l'atteindre.
    bool est_base_ouverte = false;
    QString message_ouverture; // vide quand la base s'est ouverte
    int version_schema = 0;

    // Les dépôts : ils portent la durée de vie des services et ne s'adressent
    // jamais à l'interface (RT-13). L'interface lit les services, pas ce bloc.
    DepotCompte *depot_comptes = nullptr;
    DepotTransaction *depot_transactions = nullptr;
    DepotCategorie *depot_categories = nullptr;
    DepotBudget *depot_budgets = nullptr;
    DepotParametre *depot_parametres = nullptr;
    // Sprint 08 (BO-3, schema v4) : les etiquettes libres.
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
    // Sprint 08 : le septieme service.
    ServiceEtiquette *etiquettes = nullptr;
    ServiceDemo *demo = nullptr;
    ServiceEpargne *epargne = nullptr;
    ServiceRecurrence *recurrences = nullptr;
    ServiceRapport *rapport = nullptr;
};

#endif // CONTEXTE_APPLICATION_H
