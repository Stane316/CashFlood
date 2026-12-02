// ----------------------------------------------------------------------------
// depot_compte.h
// Rôle : accès à la table « comptes » (lecture, écriture, ordre d'affichage).
// Module : M2 (comptes), étage D    Exigences : EX-C1 à EX-C5
// Auteur : Fulbert                  Date : 30/11/2026
// Remarque : aucune règle métier ici (elles sont dans ServiceCompte) et jamais de
//            transaction SQL (règle R-TX : c'est le service qui les ouvre).
// ----------------------------------------------------------------------------
#ifndef DEPOT_COMPTE_H
#define DEPOT_COMPTE_H

#include <QList>
#include <QString>
#include "core/modele/compte.h"

class GestionnaireBase;

// Traduit un Compte en requêtes SQL et inversement. Ne décide de rien : « le nom est-il
// valide ? » est une question pour le service. En cas d'erreur de base, chaque fonction
// écrit un qWarning() puis renvoie sa valeur d'échec : jamais d'arrêt du programme (RT-08).
class DepotCompte
{
public:
    // Le gestionnaire doit rester vivant tant que le dépôt existe (injection, RT-13).
    explicit DepotCompte(GestionnaireBase *gestionnaire);

    // Tous les comptes, triés par ordre croissant. Liste vide s'il n'y en a aucun.
    QList<Compte> lister() const;

    // Un compte par son identifiant. S'il n'existe pas : un Compte dont id vaut 0.
    Compte trouver(int id) const;

    // Ajoute le compte et renvoie l'identifiant créé, ou 0 en cas d'échec.
    // L'id du paramètre est ignoré : c'est la base qui le donne.
    int inserer(const Compte &compte);

    // Modifie le nom et le solde initial UNIQUEMENT. Ne touche jamais à « ordre » : l'ordre
    // se change seulement par enregistrer_ordre (sinon renommer un compte le déplacerait).
    // Renvoie false si la requête échoue ou si le compte n'existe pas.
    bool mettre_a_jour(const Compte &compte);

    // Supprime le compte. Ses transactions disparaissent avec lui (cascade de la base, D-07).
    // Renvoie false si la requête échoue ou si le compte n'existe pas.
    bool supprimer(int id);

    // Donne ordre = 1, 2, 3... aux comptes, dans l'ordre de la liste d'identifiants.
    // N'ouvre pas de transaction (R-TX) : le service groupe l'opération avec commencer/valider.
    bool enregistrer_ordre(const QList<int> &ids);

    // Vrai si un AUTRE compte porte ce nom. La casse est ignorée, accents compris : la
    // comparaison se fait en C++ car le COLLATE NOCASE de SQLite ne gère pas « É » / « é ».
    // ignorer_id sert à la modification : on n'exclut que le compte lui-même (0 = aucun exclu).
    bool nom_existe(const QString &nom, int ignorer_id = 0) const;

private:
    GestionnaireBase *m_gestionnaire;
};

#endif // DEPOT_COMPTE_H
