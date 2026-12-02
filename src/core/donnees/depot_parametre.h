// ----------------------------------------------------------------------------
// depot_parametre.h
// Rôle    : lire et écrire un réglage dans la table « parametres » (une clé, une valeur).
// Module  : M5 (budgets et réglages)   Auteur : Stane   Date : 01/12/2026
// ----------------------------------------------------------------------------
#ifndef DEPOT_PARAMETRE_H
#define DEPOT_PARAMETRE_H

#include <QString>

class GestionnaireBase;

// Lit et ecrit les reglages de l'utilisateur (table "parametres" : une cle, une valeur).
// Aucune regle metier ici : savoir si une valeur est permise est le travail du service.
// Comme tout depot, il n'ouvre jamais de transaction SQL (R-TX).
class DepotParametre
{
public:
    explicit DepotParametre(GestionnaireBase *gestionnaire);

    // Valeur enregistree pour "cle", ou "defaut" si la cle n'existe pas encore.
    QString valeur(const QString &cle, const QString &defaut = QString()) const;

    // Cree la cle ou remplace sa valeur. Renvoie faux si la base refuse.
    bool definir(const QString &cle, const QString &valeur);

private:
    GestionnaireBase *m_gestionnaire;
};

#endif // DEPOT_PARAMETRE_H
