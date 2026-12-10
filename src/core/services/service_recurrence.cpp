#include "service_recurrence.h"

#include <QSet>
#include "core/donnees/depot_recurrence.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/services/service_transaction.h"

namespace { const qint64 MONTANT_MAX = Q_INT64_C(1000000000000); }

ServiceRecurrence::ServiceRecurrence(DepotRecurrence *d, DepotTransaction *dt,
                                     ServiceTransaction *st, GestionnaireBase *b, QObject *parent)
    : QObject(parent), m_depot(d), m_depot_transactions(dt), m_service_transactions(st), m_base(b) {}

QList<Recurrence> ServiceRecurrence::lister() const { return m_depot ? m_depot->lister() : QList<Recurrence>(); }
Recurrence ServiceRecurrence::trouver(int id) const { return m_depot ? m_depot->trouver(id) : Recurrence(); }
int ServiceRecurrence::compter() const { return m_depot ? m_depot->compter() : 0; }

Resultat ServiceRecurrence::valider_modele(const Recurrence &r) const
{
    if (!m_depot || !m_depot_transactions || !m_service_transactions || !m_base)
        return Resultat::erreur(tr("Le service des récurrences n’est pas initialisé."));
    const QString nom = r.nom.trimmed();
    if (nom.isEmpty() || nom.size() > 80) return Resultat::erreur(tr("Le nom doit contenir de 1 à 80 caractères."));
    if (r.montant_cents <= 0 || r.montant_cents > MONTANT_MAX) return Resultat::erreur(tr("Le montant doit être supérieur à zéro et ne pas dépasser 1 000 000 000 000."));
    if (!r.date_debut.isValid() || (r.date_fin.isValid() && r.date_fin < r.date_debut)) return Resultat::erreur(tr("La période de dates est invalide."));
    if (r.periode == PeriodeRecurrence::Mensuelle && (r.jour_du_mois < 1 || r.jour_du_mois > 31)) return Resultat::erreur(tr("Le jour du mois doit être compris entre 1 et 31."));
    if (r.periode == PeriodeRecurrence::Hebdomadaire && (r.jour_de_semaine < 1 || r.jour_de_semaine > 7)) return Resultat::erreur(tr("Choisissez un jour de semaine valide."));
    if (!CalculRecurrence::premiere_echeance(r).isValid()) return Resultat::erreur(tr("Impossible de calculer la première échéance."));
    return Resultat::ok();
}

Resultat ServiceRecurrence::creer(const Recurrence &r)
{
    const Resultat v = valider_modele(r); if (!v.est_succes()) return v;
    Recurrence propre = r; propre.id = 0; propre.nom = r.nom.trimmed(); propre.derniere_generation = QDate();
    const int id = m_depot->inserer(propre);
    if (id <= 0) return Resultat::erreur(tr("Impossible d’enregistrer la récurrence."));
    emit recurrences_modifiees(); return Resultat::ok(id);
}

Resultat ServiceRecurrence::modifier(const Recurrence &r, const QDate &aujourd_hui)
{
    if (!m_depot || r.id <= 0 || m_depot->trouver(r.id).id == 0) return Resultat::erreur(tr("Cette récurrence n’existe plus."));
    const Resultat v = valider_modele(r); if (!v.est_succes()) return v;
    const Recurrence ancienne = m_depot->trouver(r.id);
    // Les échéances arrivées à terme ne doivent pas être recalculées sous les nouvelles valeurs.
    const int en_attente = CalculRecurrence::echeances_jusqua(ancienne, aujourd_hui, ancienne.derniere_generation).size();
    if (en_attente > 0) return Resultat::erreur(tr("Générez d’abord les échéances déjà dues avec les anciennes valeurs, puis modifiez la récurrence."));
    Recurrence copie = r; copie.nom = r.nom.trimmed(); copie.derniere_generation = ancienne.derniere_generation;
    if (!m_depot->mettre_a_jour(copie)) return Resultat::erreur(tr("Impossible de modifier la récurrence."));
    emit recurrences_modifiees(); return Resultat::ok();
}

Resultat ServiceRecurrence::definir_active(int id, bool active)
{
    if (!m_depot || !m_depot->definir_actif(id, active)) return Resultat::erreur(tr("Impossible de modifier l’état de la récurrence."));
    emit recurrences_modifiees(); return Resultat::ok();
}

Resultat ServiceRecurrence::supprimer(int id)
{
    if (!m_depot || !m_depot->supprimer(id)) return Resultat::erreur(tr("Impossible de supprimer la récurrence."));
    emit recurrences_modifiees(); return Resultat::ok();
}

int ServiceRecurrence::compter_dues(const QDate &today) const
{
    if (!m_depot || !today.isValid()) return 0;
    int total = 0;
    for (const Recurrence &r : m_depot->lister()) if (r.actif) total += CalculRecurrence::compter_echeances(r, today, r.derniere_generation);
    return total;
}

int ServiceRecurrence::compter_dans_les_jours(const QDate &today, int jours) const
{
    if (!m_depot || !today.isValid() || jours < 0) return 0;
    const QDate borne = today.addDays(jours); int total = 0;
    for (const Recurrence &r : m_depot->lister()) {
        if (!r.actif) continue;
        const QDate prochaine = CalculRecurrence::prochaine_echeance(r, today);
        if (prochaine.isValid() && prochaine <= borne) {
            // Pour une récurrence mensuelle/hebdomadaire, compter chaque occurrence du créneau.
            total += CalculRecurrence::echeances_jusqua(r, borne, today.addDays(-1)).size();
        }
    }
    return total;
}

QDate ServiceRecurrence::prochaine_echeance(int id, const QDate &date) const
{
    if (!m_depot || !date.isValid()) return QDate();
    const Recurrence r = m_depot->trouver(id); if (r.id == 0 || !r.actif) return QDate();
    QDate prochaine = CalculRecurrence::prochaine_echeance(r, date);
    if (r.derniere_generation.isValid() && prochaine <= r.derniere_generation)
        prochaine = CalculRecurrence::echeance_suivante(r, r.derniere_generation);
    if (r.date_fin.isValid() && prochaine > r.date_fin) return QDate();
    return prochaine;
}

Resultat ServiceRecurrence::generer_echeances(const QDate &today, bool confirmation)
{
    if (!m_depot || !m_depot_transactions || !m_service_transactions || !m_base || !today.isValid())
        return Resultat::erreur(tr("La génération des échéances n’est pas disponible."));
    QList<Recurrence> modeles;
    int nb = 0;
    for (const Recurrence &r : m_depot->lister()) {
        if (!r.actif) continue;
        const QList<QDate> dates = CalculRecurrence::echeances_jusqua(r, today, r.derniere_generation);
        if (!dates.isEmpty()) { modeles.append(r); nb += dates.size(); }
    }
    if (nb == 0) return Resultat::ok();
    if (nb > 3 && !confirmation)
        return Resultat::erreur(tr("%1 échéances sont en attente. Une confirmation est requise pour en générer plus de trois.").arg(nb));

    struct AGenerer { Recurrence r; QDate date; };
    QList<AGenerer> a_generer;
    for (const Recurrence &r : modeles) {
        const QList<QDate> dates = CalculRecurrence::echeances_jusqua(r, today, r.derniere_generation);
        for (const QDate &d : dates) a_generer.append(AGenerer{r, d});
    }
    // Tout valider avant la première écriture; le lot SQL ci-dessous sera indivisible.
    for (const AGenerer &item : a_generer) {
        Transaction t; t.compte_id = item.r.compte_id; t.categorie_id = item.r.categorie_id;
        t.type = item.r.type; t.montant = item.r.montant_cents; t.date_operation = item.date;
        t.description = item.r.nom; t.recurrence_id = item.r.id; t.echeance = item.date;
        const Resultat v = m_service_transactions->valider_pour_generation(t);
        if (!v.est_succes()) return Resultat::erreur(tr("Récurrence « %1 » : %2").arg(item.r.nom, v.message()));
    }
    if (!m_base->commencer()) return Resultat::erreur(tr("Impossible de démarrer la génération atomique."));
    for (const AGenerer &item : a_generer) {
        Transaction t; t.compte_id = item.r.compte_id; t.categorie_id = item.r.categorie_id;
        t.type = item.r.type; t.montant = item.r.montant_cents; t.date_operation = item.date;
        t.description = item.r.nom; t.recurrence_id = item.r.id; t.echeance = item.date;
        if (m_depot_transactions->inserer(t) <= 0) {
            m_base->annuler(); return Resultat::erreur(tr("Impossible d’enregistrer une échéance; aucune transaction du lot n’a été conservée."));
        }
    }
    for (const Recurrence &r : modeles) {
        const QList<QDate> dates = CalculRecurrence::echeances_jusqua(r, today, r.derniere_generation);
        if (!dates.isEmpty() && !m_depot->definir_derniere_generation(r.id, dates.last())) {
            m_base->annuler(); return Resultat::erreur(tr("Impossible d’avancer le curseur de génération; le lot a été annulé."));
        }
    }
    if (!m_base->valider()) { m_base->annuler(); return Resultat::erreur(tr("Impossible de valider la génération des échéances.")); }
    m_service_transactions->notifier_transactions_generees();
    emit recurrences_modifiees();
    return Resultat::ok(a_generer.size());
}
