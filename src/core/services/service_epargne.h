// Règles métier des objectifs et versements explicites d'épargne (S13, N-8).
#ifndef SERVICE_EPARGNE_H
#define SERVICE_EPARGNE_H

#include <QDate>
#include <QList>
#include <QObject>
#include "core/modele/objectif_epargne.h"
#include "core/modele/resultat.h"
#include "core/modele/versement_epargne.h"

class DepotObjectifEpargne;
class GestionnaireBase;

class ServiceEpargne : public QObject
{
    Q_OBJECT
public:
    enum { NOM_LONGUEUR_MAX = 80, NOTE_LONGUEUR_MAX = 500 };
    static qint64 montant_max() { return 1000000000000LL; }

    struct Projection {
        bool disponible = false;
        qint64 moyenne_mensuelle_cents = 0;
        int nombre_versements = 0;
        int mois_restants = 0;
        QDate date_estimee;
        bool apres_echeance = false;
    };

    ServiceEpargne(DepotObjectifEpargne *depot, GestionnaireBase *gestionnaire,
                   QObject *parent = nullptr);

    QList<ObjectifEpargne> lister() const;
    ObjectifEpargne trouver(int id) const;
    QList<VersementEpargne> versements(int objectif_id) const;
    Projection projection(int objectif_id, const QDate &date_reference) const;

    // Le montant initial optionnel est enregistré comme un versement ordinaire dans la même
    // transaction. 0 signifie qu'aucun premier versement n'est encore effectué.
    Resultat creer(const ObjectifEpargne &objectif, qint64 premier_versement_cents = 0,
                   const QDate &date_premier_versement = QDate(),
                   const QString &note_premier_versement = QString(),
                   int transaction_id_declaratif = 0);
    Resultat modifier(const ObjectifEpargne &objectif);
    Resultat ajouter_versement(int objectif_id, qint64 montant_cents, const QDate &date,
                               const QString &note = QString(),
                               int transaction_id_declaratif = 0);
    Resultat supprimer_versement(int versement_id);
    Resultat cloturer(int objectif_id);
    Resultat rouvrir(int objectif_id);
    Resultat supprimer(int objectif_id);

signals:
    void objectifs_modifies();

private:
    bool est_pret() const;
    Resultat valider_objectif(ObjectifEpargne *objectif) const;
    bool recalculer_total(int objectif_id, qint64 *total) const;
    Resultat ecrire_versement_transactionnel(const VersementEpargne &versement);

    DepotObjectifEpargne *m_depot;
    GestionnaireBase *m_gestionnaire;
};

#endif // SERVICE_EPARGNE_H
