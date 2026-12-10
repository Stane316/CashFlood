#include "service_epargne.h"

#include <limits>

#include "core/donnees/depot_objectif_epargne.h"
#include "core/donnees/gestionnaire_base.h"

ServiceEpargne::ServiceEpargne(DepotObjectifEpargne *depot, GestionnaireBase *gestionnaire,
                               QObject *parent)
    : QObject(parent), m_depot(depot), m_gestionnaire(gestionnaire)
{
}

bool ServiceEpargne::est_pret() const
{
    return m_depot != nullptr && m_gestionnaire != nullptr && m_gestionnaire->base().isOpen();
}

QList<ObjectifEpargne> ServiceEpargne::lister() const
{
    return est_pret() ? m_depot->lister() : QList<ObjectifEpargne>();
}

ObjectifEpargne ServiceEpargne::trouver(int id) const
{
    return est_pret() ? m_depot->trouver(id) : ObjectifEpargne();
}

QList<VersementEpargne> ServiceEpargne::versements(int objectif_id) const
{
    return est_pret() ? m_depot->lister_versements(objectif_id) : QList<VersementEpargne>();
}

Resultat ServiceEpargne::valider_objectif(ObjectifEpargne *o) const
{
    if (o == nullptr) return Resultat::erreur(tr("L'objectif est invalide."));
    o->nom = o->nom.trimmed();
    o->note = o->note.trimmed();
    if (o->nom.isEmpty()) return Resultat::erreur(tr("Saisissez un nom pour cet objectif."));
    if (o->nom.size() > NOM_LONGUEUR_MAX)
        return Resultat::erreur(tr("Le nom ne peut pas dépasser %1 caractères.").arg(NOM_LONGUEUR_MAX));
    if (o->montant_cible_cents <= 0 || o->montant_cible_cents > montant_max())
        return Resultat::erreur(tr("La cible doit être comprise entre 1 et %1 FCFA.").arg(montant_max()));
    if (o->note.size() > NOTE_LONGUEUR_MAX)
        return Resultat::erreur(tr("La note ne peut pas dépasser %1 caractères.").arg(NOTE_LONGUEUR_MAX));
    if (o->date_echeance.isValid() && o->date_echeance < QDate(1900, 1, 1))
        return Resultat::erreur(tr("La date d’échéance est invalide."));
    if (!o->date_creation.isValid()) o->date_creation = QDate::currentDate();
    return Resultat::ok();
}

bool ServiceEpargne::recalculer_total(int objectif_id, qint64 *total) const
{
    if (total == nullptr) return false;
    qint64 somme = 0;
    const QList<VersementEpargne> liste = m_depot->lister_versements(objectif_id);
    for (const VersementEpargne &v : liste) {
        if (v.montant_cents <= 0 || v.montant_cents > std::numeric_limits<qint64>::max() - somme)
            return false;
        somme += v.montant_cents;
    }
    *total = somme;
    return true;
}

Resultat ServiceEpargne::creer(const ObjectifEpargne &objectif, qint64 premier_versement_cents,
                               const QDate &date_premier_versement,
                               const QString &note_premier_versement,
                               int transaction_id_declaratif)
{
    if (!est_pret()) return Resultat::erreur(tr("Le service d’épargne n’est pas initialisé."));
    ObjectifEpargne propre = objectif;
    const Resultat validation = valider_objectif(&propre);
    if (!validation.est_succes()) return validation;
    if (propre.id != 0) return Resultat::erreur(tr("Un nouvel objectif ne peut pas déjà avoir un identifiant."));
    if (premier_versement_cents < 0 || premier_versement_cents > montant_max())
        return Resultat::erreur(tr("Le premier versement doit être nul ou un montant positif valide."));
    if (premier_versement_cents > 0
        && (!date_premier_versement.isValid() || date_premier_versement > QDate::currentDate()))
        return Resultat::erreur(tr("La date du premier versement doit être valide et ne pas être future."));
    if (premier_versement_cents == 0 && transaction_id_declaratif > 0)
        return Resultat::erreur(tr("Une référence de transaction nécessite un versement."));
    const QString note_initiale = note_premier_versement.trimmed();
    if (note_initiale.size() > NOTE_LONGUEUR_MAX)
        return Resultat::erreur(tr("La note du versement est trop longue."));

    if (!m_gestionnaire->commencer()) return Resultat::erreur(tr("Impossible de démarrer l’enregistrement."));
    const int id = m_depot->inserer(propre);
    bool ok = id > 0;
    if (ok && premier_versement_cents > 0) {
        VersementEpargne v;
        v.objectif_id = id;
        v.montant_cents = premier_versement_cents;
        v.date = date_premier_versement;
        v.note = note_initiale;
        v.transaction_id = transaction_id_declaratif;
        ok = m_depot->inserer_versement(v) > 0;
    }
    qint64 total = 0;
    if (ok) ok = recalculer_total(id, &total) && m_depot->mettre_a_jour_total(id, total);
    if (!ok || !m_gestionnaire->valider()) {
        m_gestionnaire->annuler();
        return Resultat::erreur(tr("Impossible d’enregistrer l’objectif et son premier versement."));
    }
    emit objectifs_modifies();
    return Resultat::ok(id);
}

Resultat ServiceEpargne::modifier(const ObjectifEpargne &objectif)
{
    if (!est_pret()) return Resultat::erreur(tr("Le service d’épargne n’est pas initialisé."));
    ObjectifEpargne propre = objectif;
    const Resultat validation = valider_objectif(&propre);
    if (!validation.est_succes()) return validation;
    const ObjectifEpargne existant = m_depot->trouver(propre.id);
    if (existant.id == 0) return Resultat::erreur(tr("Cet objectif n’existe plus."));
    // L'état de clôture ne peut être changé qu'avec rouvrir()/cloturer().
    propre.cloture = existant.cloture;
    propre.montant_epargne_cents = existant.montant_epargne_cents;
    if (!m_gestionnaire->commencer()) return Resultat::erreur(tr("Impossible de démarrer la modification."));
    const bool ok = m_depot->mettre_a_jour(propre);
    if (!ok || !m_gestionnaire->valider()) {
        m_gestionnaire->annuler();
        return Resultat::erreur(tr("Impossible de modifier cet objectif."));
    }
    emit objectifs_modifies();
    return Resultat::ok();
}

Resultat ServiceEpargne::ecrire_versement_transactionnel(const VersementEpargne &v)
{
    if (!m_gestionnaire->commencer()) return Resultat::erreur(tr("Impossible de démarrer le versement."));
    const int id = m_depot->inserer_versement(v);
    qint64 total = 0;
    const bool ok = id > 0 && recalculer_total(v.objectif_id, &total)
                    && m_depot->mettre_a_jour_total(v.objectif_id, total);
    if (!ok || !m_gestionnaire->valider()) {
        m_gestionnaire->annuler();
        return Resultat::erreur(tr("Impossible d’enregistrer le versement."));
    }
    emit objectifs_modifies();
    return Resultat::ok(id);
}

Resultat ServiceEpargne::ajouter_versement(int objectif_id, qint64 montant_cents,
                                           const QDate &date, const QString &note,
                                           int transaction_id_declaratif)
{
    if (!est_pret()) return Resultat::erreur(tr("Le service d’épargne n’est pas initialisé."));
    const ObjectifEpargne o = m_depot->trouver(objectif_id);
    if (o.id == 0) return Resultat::erreur(tr("Cet objectif n’existe plus."));
    if (o.cloture) return Resultat::erreur(tr("Réouvrez explicitement l’objectif avant d’ajouter un versement."));
    if (montant_cents <= 0 || montant_cents > montant_max())
        return Resultat::erreur(tr("Le versement doit être un montant positif valide."));
    if (!date.isValid() || date > QDate::currentDate())
        return Resultat::erreur(tr("La date du versement doit être valide et ne pas être future."));
    if (note.trimmed().size() > NOTE_LONGUEUR_MAX)
        return Resultat::erreur(tr("La note du versement est trop longue."));

    VersementEpargne v;
    v.objectif_id = objectif_id;
    v.montant_cents = montant_cents;
    v.date = date;
    v.note = note.trimmed();
    v.transaction_id = transaction_id_declaratif;
    return ecrire_versement_transactionnel(v);
}

Resultat ServiceEpargne::supprimer_versement(int versement_id)
{
    if (!est_pret()) return Resultat::erreur(tr("Le service d’épargne n’est pas initialisé."));
    const int objectif_id = m_depot->objectif_du_versement(versement_id);
    if (objectif_id <= 0) return Resultat::erreur(tr("Ce versement n’existe plus."));
    const ObjectifEpargne o = m_depot->trouver(objectif_id);
    if (o.cloture) return Resultat::erreur(tr("Réouvrez explicitement l’objectif avant de corriger un versement."));
    if (!m_gestionnaire->commencer()) return Resultat::erreur(tr("Impossible de démarrer la correction."));
    bool ok = m_depot->supprimer_versement(versement_id);
    qint64 total = 0;
    if (ok) ok = recalculer_total(objectif_id, &total) && m_depot->mettre_a_jour_total(objectif_id, total);
    if (!ok || !m_gestionnaire->valider()) {
        m_gestionnaire->annuler();
        return Resultat::erreur(tr("Impossible de corriger ce versement."));
    }
    emit objectifs_modifies();
    return Resultat::ok();
}

Resultat ServiceEpargne::cloturer(int objectif_id)
{
    if (!est_pret()) return Resultat::erreur(tr("Le service d’épargne n’est pas initialisé."));
    ObjectifEpargne o = m_depot->trouver(objectif_id);
    if (o.id == 0) return Resultat::erreur(tr("Cet objectif n’existe plus."));
    if (o.cloture) return Resultat::erreur(tr("Cet objectif est déjà clôturé."));
    o.cloture = true;
    if (!m_gestionnaire->commencer()) return Resultat::erreur(tr("Impossible de démarrer la clôture."));
    const bool ok = m_depot->mettre_a_jour(o);
    if (!ok || !m_gestionnaire->valider()) {
        m_gestionnaire->annuler();
        return Resultat::erreur(tr("Impossible de clôturer cet objectif."));
    }
    emit objectifs_modifies();
    return Resultat::ok();
}

Resultat ServiceEpargne::rouvrir(int objectif_id)
{
    if (!est_pret()) return Resultat::erreur(tr("Le service d’épargne n’est pas initialisé."));
    ObjectifEpargne o = m_depot->trouver(objectif_id);
    if (o.id == 0) return Resultat::erreur(tr("Cet objectif n’existe plus."));
    if (!o.cloture) return Resultat::erreur(tr("Cet objectif est déjà actif."));
    o.cloture = false;
    if (!m_gestionnaire->commencer()) return Resultat::erreur(tr("Impossible de démarrer la réouverture."));
    const bool ok = m_depot->mettre_a_jour(o);
    if (!ok || !m_gestionnaire->valider()) {
        m_gestionnaire->annuler();
        return Resultat::erreur(tr("Impossible de rouvrir cet objectif."));
    }
    emit objectifs_modifies();
    return Resultat::ok();
}

Resultat ServiceEpargne::supprimer(int objectif_id)
{
    if (!est_pret()) return Resultat::erreur(tr("Le service d’épargne n’est pas initialisé."));
    if (m_depot->trouver(objectif_id).id == 0) return Resultat::erreur(tr("Cet objectif n’existe plus."));
    if (!m_gestionnaire->commencer()) return Resultat::erreur(tr("Impossible de démarrer la suppression."));
    const bool ok = m_depot->supprimer(objectif_id);
    if (!ok || !m_gestionnaire->valider()) {
        m_gestionnaire->annuler();
        return Resultat::erreur(tr("Impossible de supprimer cet objectif."));
    }
    emit objectifs_modifies();
    return Resultat::ok();
}

ServiceEpargne::Projection ServiceEpargne::projection(int objectif_id,
                                                      const QDate &date_reference) const
{
    Projection resultat;
    if (!est_pret() || !date_reference.isValid()) return resultat;
    const ObjectifEpargne o = m_depot->trouver(objectif_id);
    if (o.id == 0 || o.cloture || o.montant_cible_cents <= o.montant_epargne_cents)
        return resultat;

    // Fenêtre de trois mois calendaires, mois courant inclus. Le taux est la somme sur cette
    // fenêtre divisée par trois, même si le mois courant n'est pas terminé.
    const QDate debut = QDate(date_reference.year(), date_reference.month(), 1).addMonths(-2);
    qint64 total_fenetre = 0;
    for (const VersementEpargne &v : m_depot->lister_versements(objectif_id)) {
        if (v.date < debut || v.date > date_reference) continue;
        if (v.montant_cents > std::numeric_limits<qint64>::max() - total_fenetre)
            return Projection();
        total_fenetre += v.montant_cents;
        ++resultat.nombre_versements;
    }
    if (resultat.nombre_versements < 2 || total_fenetre <= 0) return Projection();
    resultat.moyenne_mensuelle_cents = total_fenetre / 3;
    if (total_fenetre % 3 != 0) ++resultat.moyenne_mensuelle_cents;
    if (resultat.moyenne_mensuelle_cents <= 0) return Projection();

    const qint64 restant = o.montant_cible_cents - o.montant_epargne_cents;
    qint64 mois = restant / resultat.moyenne_mensuelle_cents;
    if (restant % resultat.moyenne_mensuelle_cents != 0) ++mois;
    if (mois < 1) mois = 1;
    if (mois > std::numeric_limits<int>::max()) return Projection();
    resultat.mois_restants = static_cast<int>(mois);
    resultat.date_estimee = date_reference.addMonths(resultat.mois_restants);
    if (!resultat.date_estimee.isValid()) return Projection();
    resultat.apres_echeance = o.date_echeance.isValid() && resultat.date_estimee > o.date_echeance;
    resultat.disponible = true;
    return resultat;
}
