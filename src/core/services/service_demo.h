// ----------------------------------------------------------------------------
// service_demo.h — chargement atomique des profils de démonstration.
// ----------------------------------------------------------------------------
#ifndef SERVICE_DEMO_H
#define SERVICE_DEMO_H

#include <QObject>
#include <QDate>
#include "core/modele/resultat.h"
#include "plan_demo.h"

class GestionnaireBase;
class ServiceCompte;
class ServiceCategorie;
class ServiceTransaction;
class ServiceBudget;
class ServiceEtiquette;
class ServiceParametres;
class ServiceEpargne;
class ServiceRecurrence;

class ServiceDemo : public QObject
{
    Q_OBJECT
public:
    struct Bilan {
        int comptes = 0;
        int categories_creees = 0;
        int categories_utilisees = 0;
        int transactions = 0;
        int budgets = 0;
        int etiquettes = 0;
        int objectifs = 0;
        int versements = 0;
        int recurrences = 0;
        qint64 revenus = 0;
        qint64 depenses = 0;
    };

    ServiceDemo(GestionnaireBase *base, ServiceCompte *comptes, ServiceCategorie *categories,
                ServiceTransaction *transactions, ServiceBudget *budgets,
                ServiceEtiquette *etiquettes, ServiceParametres *parametres,
                ServiceEpargne *epargne, ServiceRecurrence *recurrences,
                QObject *parent = nullptr);

    // Confirmation uniquement pour AJOUTER à une base peuplée; aucun remplacement n'est fait.
    // Un profil de démonstration déjà marqué empêche tout second chargement.
    // Le bilan n'est renseigné qu'après une validation complète du lot.
    Resultat charger(PlanDemo::Profil profil, const QDate &date, quint32 graine,
                     bool ajout_confirme, Bilan *bilan = nullptr, int jour_debut = 0);
    bool contient_donnees_financieres() const;

signals:
    void exemple_charge();

private:
    GestionnaireBase *m_base;
    ServiceCompte *m_comptes;
    ServiceCategorie *m_categories;
    ServiceTransaction *m_transactions;
    ServiceBudget *m_budgets;
    ServiceEtiquette *m_etiquettes;
    ServiceParametres *m_parametres;
    ServiceEpargne *m_epargne;
    ServiceRecurrence *m_recurrences;
};
#endif
