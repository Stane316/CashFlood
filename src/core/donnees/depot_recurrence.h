#ifndef DEPOT_RECURRENCE_H
#define DEPOT_RECURRENCE_H

#include <QList>
#include "core/modele/recurrence.h"

class GestionnaireBase;

class DepotRecurrence
{
public:
    explicit DepotRecurrence(GestionnaireBase *base);
    QList<Recurrence> lister() const;
    Recurrence trouver(int id) const;
    int inserer(const Recurrence &recurrence);
    bool mettre_a_jour(const Recurrence &recurrence);
    bool supprimer(int id);
    bool definir_actif(int id, bool actif);
    bool definir_derniere_generation(int id, const QDate &date);
    bool reaffecter_categorie(int ancienne_id, int nouvelle_id);
    int compter() const;
private:
    GestionnaireBase *m_base;
};

#endif // DEPOT_RECURRENCE_H
