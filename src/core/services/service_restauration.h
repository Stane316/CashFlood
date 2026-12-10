// ----------------------------------------------------------------------------
// service_restauration.h
// Rôle : inspecter et restaurer des copies SQLite avec sauvegarde et retour arrière.
// S14 — le service n'affiche aucune boîte de dialogue.
// ----------------------------------------------------------------------------
#ifndef SERVICE_RESTAURATION_H
#define SERVICE_RESTAURATION_H

#include <QDateTime>
#include <QList>
#include <QObject>
#include <QString>

#include "core/modele/resultat.h"

class GestionnaireBase;
class ServiceBudget;
class ServiceDonnees;
class ServiceTransaction;

struct CopieSauvegarde
{
    QString chemin;
    QString nom;
    qint64 taille = 0;
    QDateTime modification;
    int version_schema = -1;
    bool integrite_ok = false;
    bool compatible = false;
    QString motif_refus;
};

class ServiceRestauration : public QObject
{
    Q_OBJECT
public:
    ServiceRestauration(GestionnaireBase *gestionnaire, ServiceDonnees *donnees,
                        ServiceTransaction *transactions, ServiceBudget *budgets,
                        QObject *parent = nullptr);

    QList<CopieSauvegarde> lister(const QString &dossier) const;
    CopieSauvegarde inspecter(const QString &chemin) const;
    QString derniere_copie_securite() const { return m_derniere_copie_securite; }

    // autoriser_date_incertaine ne contourne QUE la garde de date (plus récente/inconnue),
    // jamais l'intégrité ni la compatibilité du schéma. La confirmation en deux étapes relève
    // du dialogue ; cette méthode reste une opération métier sans UI.
    Resultat restaurer(const QString &chemin, bool autoriser_date_incertaine = false);

signals:
    void donnees_restaurees();

protected:
    // Point de substitution étroit permettant de simuler un échec de réouverture dans les tests
    // sans altérer SQLite ni les fichiers actifs. La production utilise l'implémentation réelle.
    virtual bool reouvrir_et_verifier(const QString &chemin, QString *motif);

private:
    QString chemin_copie_automatique() const;
    bool verifier_tables_v4(const QString &chemin, QString *motif) const;
    bool copier_atomiquement(const QString &source, const QString &destination,
                             QString *motif) const;

    GestionnaireBase *m_gestionnaire;
    ServiceDonnees *m_donnees;
    ServiceTransaction *m_transactions;
    ServiceBudget *m_budgets;
    QString m_derniere_copie_securite;
};

#endif // SERVICE_RESTAURATION_H
