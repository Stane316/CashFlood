// Dépôt SQLite des objectifs et versements d'épargne (S13, N-8).
#ifndef DEPOT_OBJECTIF_EPARGNE_H
#define DEPOT_OBJECTIF_EPARGNE_H

#include <QList>
class QSqlQuery;
#include "core/modele/objectif_epargne.h"
#include "core/modele/versement_epargne.h"

class GestionnaireBase;

class DepotObjectifEpargne
{
public:
    explicit DepotObjectifEpargne(GestionnaireBase *gestionnaire);

    QList<ObjectifEpargne> lister() const;
    ObjectifEpargne trouver(int id) const;
    int compter() const;
    int inserer(const ObjectifEpargne &objectif);
    bool mettre_a_jour(const ObjectifEpargne &objectif);
    bool mettre_a_jour_total(int objectif_id, qint64 total_cents);
    bool supprimer(int id);

    QList<VersementEpargne> lister_versements(int objectif_id) const;
    int inserer_versement(const VersementEpargne &versement);
    int objectif_du_versement(int versement_id) const;
    bool supprimer_versement(int versement_id);

private:
    ObjectifEpargne lire_objectif(const QSqlQuery &requete) const;
    VersementEpargne lire_versement(const QSqlQuery &requete) const;
    GestionnaireBase *m_gestionnaire;
};

#endif // DEPOT_OBJECTIF_EPARGNE_H
