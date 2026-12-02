// ----------------------------------------------------------------------------
// depot_categorie.h
// Rôle    : accès à la table « categories » (lecture, écriture, accès à « Divers »).
// Module  : M3 (catégories)          Exigences : EX-B1 · PQ-2 · PQ-5
// Auteur  : Stane                    Date : 30/11/2026
// Remarque: aucune règle métier ici (RM-K1, RM-K2) : elles sont dans ServiceCategorie.
//           Un dépôt n'ouvre JAMAIS de transaction SQL (règle R-TX) : c'est le service
//           qui groupe les opérations avec commencer() / valider() / annuler().
// ----------------------------------------------------------------------------
#ifndef DEPOT_CATEGORIE_H
#define DEPOT_CATEGORIE_H

#include <QList>
#include <QString>

#include "core/modele/categorie.h"

class GestionnaireBase;

// Traduit les objets Categorie en requêtes SQL préparées, et inversement.
// Ne contient aucun texte destiné à l'utilisateur : les messages sont écrits par
// ServiceCategorie, qui seul connaît les règles et peut les expliquer.
class DepotCategorie
{
public:
    // Le gestionnaire doit déjà être ouvert et vivre plus longtemps que le dépôt.
    // Injection par le constructeur (Dossier 02, § 1.3) : pas de singleton.
    explicit DepotCategorie(GestionnaireBase *base);

    // Toutes les catégories, triées par identifiant : c'est l'ordre de création, donc
    // les neuf catégories par défaut puis les catégories ajoutées par l'utilisateur.
    QList<Categorie> lister() const;

    // La catégorie demandée ; si elle n'existe pas, la valeur renvoyée a id == 0.
    Categorie trouver(int id) const;

    // La catégorie système (« Divers »), reconnue par est_systeme et jamais par son nom
    // (fiche M3, piège 3). Si elle est absente, la valeur renvoyée a id == 0 : c'est au
    // service de refuser l'opération, pas au dépôt.
    Categorie trouver_divers() const;

    // Ajoute une catégorie et renvoie son identifiant, ou 0 en cas d'échec.
    // est_systeme est TOUJOURS écrit à 0 : une catégorie créée par l'utilisateur ne peut
    // pas devenir système. Le nom n'est pas vérifié ici : l'unicité sans casse est une
    // contrainte de la table (COLLATE NOCASE), le contrôle lisible est nom_existe().
    int inserer(const Categorie &categorie);

    // Modifie le nom et la couleur ; est_systeme n'est jamais touché.
    // Renvoie false si l'identifiant est inconnu ou si le nom appartient déjà à une autre
    // catégorie (contrainte UNIQUE de la table).
    bool mettre_a_jour(const Categorie &categorie);

    // Supprime la catégorie. Renvoie false si des transactions l'utilisent : la table
    // « transactions » porte ON DELETE RESTRICT, et c'est voulu (fiche M3, piège 1).
    // Réaffecter les transactions à « Divers » est le travail du service (RM-K2), dans une
    // seule transaction SQL.
    bool supprimer(int id);

    // Vrai si une AUTRE catégorie porte déjà ce nom, casse et accents ignorés.
    // ignorer_id sert au renommage : une catégorie ne doit pas se voir elle-même
    // (fiche M3, piège 4 — sinon on ne pourrait pas changer la casse de son propre nom).
    // La comparaison se fait en C++ : SQLite ne compare sans casse que l'ASCII
    // (COLLATE NOCASE), donc « Éducation » et « éducation » y seraient différents.
    // Les espaces de début et de fin relèvent de RM-K1, donc du service : ici, on compare
    // ce qu'on reçoit.
    bool nom_existe(const QString &nom, int ignorer_id = 0) const;

private:
    GestionnaireBase *m_base; // prêté, jamais possédé, jamais nullptr (voir .cpp)

    Q_DISABLE_COPY(DepotCategorie)
};

#endif // DEPOT_CATEGORIE_H
