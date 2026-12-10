#include "recurrence.h"

namespace {
QDate echeance_mensuelle(const Recurrence &r, int annee, int mois)
{
    const QDate premier(annee, mois, 1);
    if (!premier.isValid()) return QDate();
    return QDate(annee, mois, qMin(r.jour_du_mois, premier.daysInMonth()));
}
}

QDate CalculRecurrence::premiere_echeance(const Recurrence &r)
{
    if (!r.date_debut.isValid()) return QDate();
    if (r.periode == PeriodeRecurrence::Hebdomadaire) {
        if (r.jour_de_semaine < 1 || r.jour_de_semaine > 7) return QDate();
        const int decalage = (r.jour_de_semaine - r.date_debut.dayOfWeek() + 7) % 7;
        return r.date_debut.addDays(decalage);
    }
    if (r.jour_du_mois < 1 || r.jour_du_mois > 31) return QDate();
    QDate candidat = echeance_mensuelle(r, r.date_debut.year(), r.date_debut.month());
    if (candidat < r.date_debut) {
        const QDate prochain_mois = QDate(r.date_debut.year(), r.date_debut.month(), 1).addMonths(1);
        candidat = echeance_mensuelle(r, prochain_mois.year(), prochain_mois.month());
    }
    return candidat;
}

QDate CalculRecurrence::echeance_suivante(const Recurrence &r, const QDate &courante)
{
    if (!courante.isValid()) return premiere_echeance(r);
    if (r.periode == PeriodeRecurrence::Hebdomadaire) {
        return courante.addDays(7);
    }
    const QDate prochain_mois = QDate(courante.year(), courante.month(), 1).addMonths(1);
    return echeance_mensuelle(r, prochain_mois.year(), prochain_mois.month());
}

QList<QDate> CalculRecurrence::echeances_jusqua(const Recurrence &r, const QDate &borne,
                                                const QDate &strictement_apres)
{
    QList<QDate> dates;
    if (!borne.isValid() || !r.date_debut.isValid()) return dates;
    QDate date = premiere_echeance(r);
    if (!date.isValid()) return dates;
    // Le curseur borne la lecture; commencer près de lui évite de parcourir toute l'histoire.
    if (strictement_apres.isValid() && date <= strictement_apres) {
        if (r.periode == PeriodeRecurrence::Hebdomadaire) {
            const qint64 sauts = qMax<qint64>(0, date.daysTo(strictement_apres) / 7) + 1;
            date = date.addDays(sauts * 7);
            while (date <= strictement_apres) date = date.addDays(7);
        } else {
            const QDate mois_curseur(strictement_apres.year(), strictement_apres.month(), 1);
            date = echeance_mensuelle(r, mois_curseur.year(), mois_curseur.month());
            if (date <= strictement_apres) {
                const QDate suivant = mois_curseur.addMonths(1);
                date = echeance_mensuelle(r, suivant.year(), suivant.month());
            }
        }
    }
    while (date.isValid() && date <= borne && (!r.date_fin.isValid() || date <= r.date_fin)) {
        if (!strictement_apres.isValid() || date > strictement_apres) dates.append(date);
        const QDate suivante = echeance_suivante(r, date);
        if (!suivante.isValid() || suivante <= date) break;
        date = suivante;
    }
    return dates;
}

QDate CalculRecurrence::prochaine_echeance(const Recurrence &r, const QDate &a_partir_du)
{
    if (!a_partir_du.isValid()) return QDate();
    QDate date = premiere_echeance(r);
    if (!date.isValid()) return QDate();
    if (date < a_partir_du) {
        if (r.periode == PeriodeRecurrence::Mensuelle) {
            const QDate mois(a_partir_du.year(), a_partir_du.month(), 1);
            date = echeance_mensuelle(r, mois.year(), mois.month());
            if (date < a_partir_du) {
                const QDate suivant = mois.addMonths(1);
                date = echeance_mensuelle(r, suivant.year(), suivant.month());
            }
        } else {
            const int decalage = (r.jour_de_semaine - a_partir_du.dayOfWeek() + 7) % 7;
            date = a_partir_du.addDays(decalage);
        }
    }
    if (r.date_fin.isValid() && date > r.date_fin) return QDate();
    return date;
}

int CalculRecurrence::compter_echeances(const Recurrence &r, const QDate &borne,
                                        const QDate &strictement_apres)
{
    return echeances_jusqua(r, borne, strictement_apres).size();
}
