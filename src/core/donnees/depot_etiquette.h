// ----------------------------------------------------------------------------
// depot_etiquette.h
// Rôle    : accès SQL aux tables « etiquettes » et « transaction_etiquettes » (schéma v4).
// Module  : BO-3 (sprint 08)   Auteur : Stane   Date : 13/12/2026
// Remarque: aucune règle métier ici (elles sont dans ServiceEtiquette) et aucune
//           transaction SQL ouverte ici (règle R-TX) : c'est le service qui groupe.
// ----------------------------------------------------------------------------
#ifndef DEPOT_ETIQUETTE_H
#define DEPOT_ETIQUETTE_H

#include <QHash>
#include <QList>
#include <QString>

#include "core/modele/etiquette.h"

class GestionnaireBase;

// Traduit les objets Etiquette en requêtes préparées, et inversement.
class DepotEtiquette
{
public:
    explicit DepotEtiquette(GestionnaireBase *base);

    // Toutes les étiquettes, triées par rang puis par identifiant. Les nombres
    // d'utilisations ne sont PAS remplis (une requête de plus par étiquette serait un
    // gaspillage) : compter_transactions() ou lister_avec_nombres() les donnent.
    QList<Etiquette> lister() const;

    // Comme lister(), avec le nombre d'opérations qui portent chaque étiquette.
    // Une seule requête de comptage, groupée : le gestionnaire affiche « 3 opérations »
    // sans treize allers-retours.
    QList<Etiquette> lister_avec_nombres() const;

    // La valeur rendue a id == 0 si l'étiquette n'existe pas.
    Etiquette trouver(int id) const;

    // Vrai si une AUTRE étiquette porte déjà ce nom. La comparaison est faite en C++
    // (Texte::egales_sans_casse_ni_accents) : COLLATE NOCASE ne compare sans casse que
    // l'ASCII, donc « Maison » et « maison » seraient différents pour « Épargne ».
    bool nom_existe(const QString &nom, int ignorer_id = 0) const;

    // Ajoute une étiquette et renvoie son identifiant, ou 0. Le rang est calculé ici
    // (dernier rang + 1) : deux créations de suite ne peuvent pas partager un rang.
    int inserer(const Etiquette &etiquette);

    // Modifie nom, couleur et rang. est_systeme n'est jamais touché.
    bool mettre_a_jour(const Etiquette &etiquette);

    // Supprime l'étiquette. Les liaisons partent avec elle (ON DELETE CASCADE) ; les
    // transactions, elles, ne sont pas touchées : c'est exactement le comportement que
    // la fiche décrit (« les liaisons disparaissent, les transactions restent »).
    bool supprimer(int id);

    // Nombre d'opérations qui portent cette étiquette.
    int compter_transactions(int etiquette_id) const;

    // Les étiquettes d'UNE opération, dans l'ordre d'affichage des étiquettes.
    QList<int> etiquettes_de(int transaction_id) const;

    // Toutes les liaisons en une requête : identifiant d'opération -> étiquettes.
    // C'est ce que la page Transactions lit pour peindre la colonne, sans une requête
    // par ligne (une liste de 500 opérations ferait 500 requêtes, sinon).
    QHash<int, QList<int> > toutes_les_liaisons() const;

    // Remplace les étiquettes d'une opération : les liaisons absentes sont retirées,
    // les nouvelles sont ajoutées. Un identifiant inconnu est ignoré (la base refuse la
    // clé étrangère : on ne veut pas qu'un cas limite perde l'enregistrement entier).
    bool definir_etiquettes(int transaction_id, const QList<int> &etiquettes);

    bool lier(int transaction_id, int etiquette_id);
    bool delier(int transaction_id, int etiquette_id);

    // Vrai si le schéma porte les deux tables (v4). Sert au diagnostic de démarrage.
    bool tables_presentes() const;

private:
    GestionnaireBase *m_base;   // prêté, jamais possédé, jamais nullptr

    Q_DISABLE_COPY(DepotEtiquette)
};

#endif // DEPOT_ETIQUETTE_H
