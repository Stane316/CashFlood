#ifndef SERVICE_RECURRENCE_H
#define SERVICE_RECURRENCE_H

#include <QList>
#include <QObject>
#include "core/modele/recurrence.h"
#include "core/modele/resultat.h"

class DepotRecurrence;
class DepotTransaction;
class GestionnaireBase;
class ServiceTransaction;

class ServiceRecurrence : public QObject
{
    Q_OBJECT
public:
    ServiceRecurrence(DepotRecurrence *depot, DepotTransaction *transactions,
                      ServiceTransaction *service_transactions, GestionnaireBase *base,
                      QObject *parent = nullptr);
    QList<Recurrence> lister() const;
    Recurrence trouver(int id) const;
    Resultat creer(const Recurrence &recurrence);
    Resultat modifier(const Recurrence &recurrence, const QDate &aujourd_hui = QDate::currentDate());
    Resultat definir_active(int id, bool active);
    Resultat supprimer(int id);
    int compter() const;
    int compter_dues(const QDate &aujourd_hui = QDate::currentDate()) const;
    int compter_dans_les_jours(const QDate &aujourd_hui = QDate::currentDate(), int jours = 7) const;
    QDate prochaine_echeance(int id, const QDate &a_partir_du = QDate::currentDate()) const;
    // confirmation_acceptee ne vaut que pour le rattrapage de plus de trois occurrences.
    Resultat generer_echeances(const QDate &aujourd_hui = QDate::currentDate(),
                               bool confirmation_acceptee = false);

signals:
    void recurrences_modifiees();

private:
    Resultat valider_modele(const Recurrence &r) const;
    DepotRecurrence *m_depot;
    DepotTransaction *m_depot_transactions;
    ServiceTransaction *m_service_transactions;
    GestionnaireBase *m_base;
};

#endif // SERVICE_RECURRENCE_H
